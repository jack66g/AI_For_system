"""VNC console control for the reinstall chain (pure standard-library RFB client).

用途
    重装链的盲打与截图封装。reinstall_candidate.py 的 Runner.vnc() 从本文件
    import VNC，对候选机的 VMware Workstation 内置 VNC 服务（只连调用方给的
    回环地址）做整帧截图与键盘/鼠标注入。这是一个库：不打印任何东西到标准
    输出，不写任何日志文件。

协议版本
    以 RFB 3.8（RFB 003.008）为主；服务端只给 003.003 / 003.007 时按对应
    版本的握手处理（3.3 服务端直接发一个 u32 安全类型、无列表可选；3.3/3.7
    没有 SecurityResult，认证失败表现为服务端紧接着断开连接）。其余版本
    一律 VNCProtocolError。

支持的安全类型
    1 = None（无认证；候选机 vmx 未设 vnc.password 时服务端的形态）；
    2 = VNC 认证（服务端 16 字节挑战分两个 8 字节块，用 DES 加密后回送；
        DES 密钥取口令前 8 字节、每字节按位反转、不足补零——VNC 的口令
        规则）。其余安全类型一律 VNCProtocolError。DES 的正确性由
        test_vnc_ctl.py 的标准已知答案测试钉住（密钥 133457799BBCDFF1、
        明文 0123456789ABCDEF、密文 85E813540F0AB405）。

像素、编码与更新策略
    握手时从 ServerInit 记下服务端的像素格式；与目标格式（bpp 32、小端、
    true colour、max 255/255/255、shift 16/8/0）不符时才发 SetPixelFormat
    请求切换到目标格式。**从不发送 SetEncodings**：RFB 里 raw 无需声明即可
    用、其他编码须由客户端声明后服务端才可发；而真机探针（主会话实测）表明
    候选机的内置 VNC 服务一旦收到 SetEncodings，对后续整屏更新请求就不再
    回应（连 raw 也不回），所以一条编码都不声明是合规且最稳的做法。
    更新策略（真机实测钉死）：**整屏只在一条连接的首次请求时发送**，之后
    的请求只得到部分变化区域——安装器同屏的增量拼接截图实测漏掉整块画面
    与报错文字，而新开连接的首次整屏请求 1 秒内就能反映按键后的新输出——
    所以 **frame() 每次都关闭旧连接、新开一条连接**，用新连接的首个非增量
    整屏请求取整帧，增量路径不再使用；画面没变时非增量请求可能完全得不到
    回应，此时按读超时的节奏补发请求，总体时限=构造 timeout，超时抛
    VNCTimeoutError。显示模式切换会让服务端直接断开连接，公开方法遇连接级
    失败（对端关闭、管道断开、被重置）自动重连一次并重做一次该操作；输入
    事件只在发送动作本身失败时才随重连重发。
    打字（type_text）的真机事实：大写字母不带 Shift 会到达成小写，必须显式
    「Shift 按下 → 字母按下 → 抬起 → Shift 抬起」才逐字正确（每个键按住约
    0.02 秒）；需要 Shift 的符号（~!@#$%^&*()_`{}|:"<>?）即使显式按住 Shift
    也错位无规律，**不可靠，type_text 直接拒绝**；加号只有发小键盘加号键
    （0xFFAB）才稳定——普通 0x2B 紧跟 Shift 序列后会落成等号；小写、数字与
    + / = - . 等无需 Shift 的字符实测逐字正确。
    SetColourMapEntries / Bell / ServerCutText 跳过。PNG 为 8 位 RGB、无
    隔行、每行 filter 0、zlib 压缩。

限制
    只解码 raw（raw 无需编码声明）；不处理画面尺寸变化（握手后尺寸固定，
    服务端中途改尺寸属未定义行为）；不处理伪编码与剪贴板回写；type_text
    只接受可打印 ASCII、Latin-1 的 0xA0-0xFF 段与 \n、\t，其中大写字母
    显式按 Shift、需要 Shift 的符号直接 ValueError（绝不部分输入）。
    异常层次见 VNCError 及其四个子类，消息里不含任何地址。
"""
import socket
import struct
import time
import zlib

__all__ = [
    "VNC", "VNCError", "VNCConnectError", "VNCAuthError",
    "VNCProtocolError", "VNCTimeoutError",
    "des_encrypt_block", "vnc_reverse_bits_per_byte", "vnc_auth_response",
]

KEY_BACKSPACE = 0xFF08
KEY_TAB = 0xFF09
KEY_ENTER = 0xFF0D


class VNCError(Exception):
    """Base class of every error this module raises."""


class VNCConnectError(VNCError):
    """The server could not be reached (refused, unreachable or timed out)."""


class VNCAuthError(VNCError):
    """The server rejected the authentication."""


class VNCProtocolError(VNCError):
    """The server spoke bytes this client does not accept as RFB."""


class VNCTimeoutError(VNCError):
    """The server did not answer within the configured timeout."""


class _ServerClosed(VNCError):
    """Internal: the server closed the connection (mapped by the caller)."""


class _ConnectionBroken(VNCError):
    """Internal: a transport-level send/recv failure (reset, broken pipe,
    local close). The public methods translate or retry these; one of them
    never escapes to the caller."""


# ---------------------------------------------------------------------------
# DES (block cipher for the VNC authentication challenge-response only)
# ---------------------------------------------------------------------------

_DES_IP = [58, 50, 42, 34, 26, 18, 10, 2,
           60, 52, 44, 36, 28, 20, 12, 4,
           62, 54, 46, 38, 30, 22, 14, 6,
           64, 56, 48, 40, 32, 24, 16, 8,
           57, 49, 41, 33, 25, 17, 9, 1,
           59, 51, 43, 35, 27, 19, 11, 3,
           61, 53, 45, 37, 29, 21, 13, 5,
           63, 55, 47, 39, 31, 23, 15, 7]

_DES_FP = [40, 8, 48, 16, 56, 24, 64, 32,
           39, 7, 47, 15, 55, 23, 63, 31,
           38, 6, 46, 14, 54, 22, 62, 30,
           37, 5, 45, 13, 53, 21, 61, 29,
           36, 4, 44, 12, 52, 20, 60, 28,
           35, 3, 43, 11, 51, 19, 59, 27,
           34, 2, 42, 10, 50, 18, 58, 26,
           33, 1, 41, 9, 49, 17, 57, 25]

_DES_E = [32, 1, 2, 3, 4, 5,
          4, 5, 6, 7, 8, 9,
          8, 9, 10, 11, 12, 13,
          12, 13, 14, 15, 16, 17,
          16, 17, 18, 19, 20, 21,
          20, 21, 22, 23, 24, 25,
          24, 25, 26, 27, 28, 29,
          28, 29, 30, 31, 32, 1]

_DES_P = [16, 7, 20, 21, 29, 12, 28, 17,
          1, 15, 23, 26, 5, 18, 31, 10,
          2, 8, 24, 14, 32, 27, 3, 9,
          19, 13, 30, 6, 22, 11, 4, 25]

_DES_PC1 = [57, 49, 41, 33, 25, 17, 9,
            1, 58, 50, 42, 34, 26, 18,
            10, 2, 59, 51, 43, 35, 27,
            19, 11, 3, 60, 52, 44, 36,
            63, 55, 47, 39, 31, 23, 15,
            7, 62, 54, 46, 38, 30, 22,
            14, 6, 61, 53, 45, 37, 29,
            21, 13, 5, 28, 20, 12, 4]

_DES_PC2 = [14, 17, 11, 24, 1, 5,
            3, 28, 15, 6, 21, 10,
            23, 19, 12, 4, 26, 8,
            16, 7, 27, 20, 13, 2,
            41, 52, 31, 37, 47, 55,
            30, 40, 51, 45, 33, 48,
            44, 49, 39, 56, 34, 53,
            46, 42, 50, 36, 29, 32]

_DES_SHIFTS = [1, 1, 2, 2, 2, 2, 2, 2, 1, 2, 2, 2, 2, 2, 2, 1]

_DES_SBOX = (
    (14, 4, 13, 1, 2, 15, 11, 8, 3, 10, 6, 12, 5, 9, 0, 7,
     0, 15, 7, 4, 14, 2, 13, 1, 10, 6, 12, 11, 9, 5, 3, 8,
     4, 1, 14, 8, 13, 6, 2, 11, 15, 12, 9, 7, 3, 10, 5, 0,
     15, 12, 8, 2, 4, 9, 1, 7, 5, 11, 3, 14, 10, 0, 6, 13),
    (15, 1, 8, 14, 6, 11, 3, 4, 9, 7, 2, 13, 12, 0, 5, 10,
     3, 13, 4, 7, 15, 2, 8, 14, 12, 0, 1, 10, 6, 9, 11, 5,
     0, 14, 7, 11, 10, 4, 13, 1, 5, 8, 12, 6, 9, 3, 2, 15,
     13, 8, 10, 1, 3, 15, 4, 2, 11, 6, 7, 12, 0, 5, 14, 9),
    (10, 0, 9, 14, 6, 3, 15, 5, 1, 13, 12, 7, 11, 4, 2, 8,
     13, 7, 0, 9, 3, 4, 6, 10, 2, 8, 5, 14, 12, 11, 15, 1,
     13, 6, 4, 9, 8, 15, 3, 0, 11, 1, 2, 12, 5, 10, 14, 7,
     1, 10, 13, 0, 6, 9, 8, 7, 4, 15, 14, 3, 11, 5, 2, 12),
    (7, 13, 14, 3, 0, 6, 9, 10, 1, 2, 8, 5, 11, 12, 4, 15,
     13, 8, 11, 5, 6, 15, 0, 3, 4, 7, 2, 12, 1, 10, 14, 9,
     10, 6, 9, 0, 12, 11, 7, 13, 15, 1, 3, 14, 5, 2, 8, 4,
     3, 15, 0, 6, 10, 1, 13, 8, 9, 4, 5, 11, 12, 7, 2, 14),
    (2, 12, 4, 1, 7, 10, 11, 6, 8, 5, 3, 15, 13, 0, 14, 9,
     14, 11, 2, 12, 4, 7, 13, 1, 5, 0, 15, 10, 3, 9, 8, 6,
     4, 2, 1, 11, 10, 13, 7, 8, 15, 9, 12, 5, 6, 3, 0, 14,
     11, 8, 12, 7, 1, 14, 2, 13, 6, 15, 0, 9, 10, 4, 5, 3),
    (12, 1, 10, 15, 9, 2, 6, 8, 0, 13, 3, 4, 14, 7, 5, 11,
     10, 15, 4, 2, 7, 12, 9, 5, 6, 1, 13, 14, 0, 11, 3, 8,
     9, 14, 15, 5, 2, 8, 12, 3, 7, 0, 4, 10, 1, 13, 11, 6,
     4, 3, 2, 12, 9, 5, 15, 10, 11, 14, 1, 7, 6, 0, 8, 13),
    (4, 11, 2, 14, 15, 0, 8, 13, 3, 12, 9, 7, 5, 10, 6, 1,
     13, 0, 11, 7, 4, 9, 1, 10, 14, 3, 5, 12, 2, 15, 8, 6,
     1, 4, 11, 13, 12, 3, 7, 14, 10, 15, 6, 8, 0, 5, 9, 2,
     6, 11, 13, 8, 1, 4, 10, 7, 9, 5, 0, 15, 14, 2, 3, 12),
    (13, 2, 8, 4, 6, 15, 11, 1, 10, 9, 3, 14, 5, 0, 12, 7,
     1, 15, 13, 8, 10, 3, 7, 4, 12, 5, 6, 11, 0, 14, 9, 2,
     7, 11, 4, 1, 9, 12, 14, 2, 0, 6, 10, 13, 15, 3, 5, 8,
     2, 1, 14, 7, 4, 10, 8, 13, 15, 12, 9, 0, 3, 5, 6, 11),
)


def _to_bits(data):
    """Bytes to a list of bits, most significant bit first."""
    bits = []
    for byte in data:
        for shift in range(7, -1, -1):
            bits.append((byte >> shift) & 1)
    return bits


def _from_bits(bits):
    """A list of bits (MSB first) back to bytes."""
    out = bytearray()
    for index in range(0, len(bits), 8):
        value = 0
        for bit in bits[index:index + 8]:
            value = (value << 1) | bit
        out.append(value)
    return bytes(out)


def _permute(bits, table):
    """Apply a DES permutation table (1-based bit numbering)."""
    return [bits[position - 1] for position in table]


def _des_subkeys(key8):
    """The sixteen 48-bit round subkeys of an 8-byte DES key."""
    merged = _permute(_to_bits(key8), _DES_PC1)
    left, right = merged[:28], merged[28:]
    keys = []
    for shift in _DES_SHIFTS:
        left = left[shift:] + left[:shift]
        right = right[shift:] + right[:shift]
        keys.append(_permute(left + right, _DES_PC2))
    return keys


def _des_round(right, subkey):
    """The DES round function f(r, k): expand, mix, S-boxes, permute."""
    expanded = [a ^ b for a, b in zip(_permute(right, _DES_E), subkey)]
    sbox_out = []
    for box in range(8):
        chunk = expanded[box * 6:(box + 1) * 6]
        row = (chunk[0] << 1) | chunk[5]
        column = ((chunk[1] << 3) | (chunk[2] << 2)
                  | (chunk[3] << 1) | chunk[4])
        value = _DES_SBOX[box][row * 16 + column]
        sbox_out.extend(((value >> 3) & 1, (value >> 2) & 1,
                         (value >> 1) & 1, value & 1))
    return _permute(sbox_out, _DES_P)


def des_encrypt_block(block, key8):
    """Encrypt one 8-byte DES block in ECB mode, return the 8-byte ciphertext.

    Only ever used for the VNC authentication challenge blocks; correctness is
    pinned by the standard known-answer test in test_vnc_ctl.py."""
    if len(block) != 8 or len(key8) != 8:
        raise ValueError("DES needs an 8-byte block and an 8-byte key")
    bits = _permute(_to_bits(block), _DES_IP)
    left, right = bits[:32], bits[32:]
    for subkey in _des_subkeys(key8):
        f_out = _des_round(right, subkey)
        left, right = right, [a ^ b for a, b in zip(left, f_out)]
    return _from_bits(_permute(right + left, _DES_FP))


def vnc_reverse_bits_per_byte(data):
    """Reverse the bits of every byte (the VNC password-key transformation)."""
    return bytes(int(format(byte, "08b")[::-1], 2) for byte in data)


def vnc_derive_key(password):
    """The 8-byte DES key of a VNC password: first 8 bytes, zero padded,
    every byte bit-reversed."""
    raw = password.encode("utf-8")[:8]
    raw = raw + b"\x00" * (8 - len(raw))
    return vnc_reverse_bits_per_byte(raw)


def vnc_auth_response(challenge, password):
    """Answer a VNC authentication challenge: both 8-byte halves encrypted
    with the bit-reversed password key."""
    if len(challenge) != 16:
        raise ValueError("the VNC challenge must be exactly 16 bytes")
    key = vnc_derive_key(password)
    return (des_encrypt_block(challenge[:8], key)
            + des_encrypt_block(challenge[8:], key))


# ---------------------------------------------------------------------------
# RFB client
# ---------------------------------------------------------------------------

# Server message types (the ones this client must recognise).
_MSG_FRAMEBUFFER_UPDATE = 0
_MSG_SET_COLOUR_MAP_ENTRIES = 1
_MSG_BELL = 2
_MSG_SERVER_CUT_TEXT = 6

# One blocking read inside frame() waits at most this many seconds before a
# further request may be sent to a quiet server; the overall frame() deadline
# (the `timeout` given to the constructor) caps everything regardless.
_FRAME_READ_SLICE = 2.0

# Each typed key is held down for this long before its release goes out; a
# shorter hold was measured to drop keys on the built-in VNC console.
_KEY_HOLD = 0.02

# The left Shift keysym: uppercase letters are typed as an explicit Shift
# hold around the letter (see type_text for the measured behaviour).
_KEY_SHIFT = 0xFFE1

# The plus sign is only stable as the keypad-plus key: the plain 0x2B keysym
# was measured to land as "=" when typed right after a Shift sequence.
_KEY_KP_ADD = 0xFFAB

# These printable symbols need Shift on a US keyboard AND were measured to
# arrive corrupted through the built-in VNC console even with Shift held
# (no usable mapping at all), so type_text refuses them instead of typing
# garbage. The plus sign is not in this set: it goes out as _KEY_KP_ADD.
_SHIFT_SYMBOLS = frozenset('~!@#$%^&*()_`{}|:"<>?')

# The pixel layout this client may request (only when the server's own
# ServerInit format is not already it): 32bpp little-endian true colour,
# max 255 per channel, shifts 16/8/0 (red in byte 2, green 1, blue 0).
_PIXEL_FORMAT = struct.pack(">BBBBHHHBBB3x",
                            32, 24, 0, 1, 255, 255, 255, 16, 8, 0)

_VERSIONS = {(3, 3): b"RFB 003.003\n",
             (3, 7): b"RFB 003.007\n",
             (3, 8): b"RFB 003.008\n"}

_SEC_NONE = 1
_SEC_VNC_AUTH = 2


def _typing_plan(text):
    """Validate a whole text and map it to (keysym, with_shift) pairs.

    Raises ValueError before a single key event exists: every character must
    be \n, \t, printable ASCII that needs no Shift, or Latin-1 A0-FF.
    Measured on the real built-in VNC console: uppercase letters only arrive
    correctly with an explicit Shift hold, the Shift symbols arrive corrupted
    even with Shift held (so they are refused instead of mistyped), and the
    plus sign is only stable as the keypad-plus keysym 0xFFAB."""
    plan = []
    for character in text:
        if character == "\n":
            plan.append((KEY_ENTER, False))
        elif character == "\t":
            plan.append((KEY_TAB, False))
        elif character == "+":
            plan.append((_KEY_KP_ADD, False))
        else:
            code = ord(character)
            if 0x20 <= code <= 0x7E:
                if "A" <= character <= "Z":
                    plan.append((code, True))
                elif character in _SHIFT_SYMBOLS:
                    raise ValueError(
                        "type_text: %r needs Shift and was measured to arrive "
                        "corrupted through the built-in VNC console even with "
                        "Shift held; typeable characters are lowercase letters, "
                        "digits, uppercase letters (shifted explicitly) and "
                        "+ / = - . (the plus as the keypad-plus key)" % character)
                else:
                    plan.append((code, False))
            elif 0xA0 <= code <= 0xFF:
                plan.append((code, False))
            else:
                raise ValueError("type_text: no keysym for character %r "
                                 "(printable ASCII, \\n and \\t only)" % character)
    return plan


def _png_bytes(width, height, rgb):
    """Encode an RGB byte string as a PNG: 8 bits, colour type 2, no
    interlace, every scanline prefixed with filter byte 0, zlib-compressed."""
    def chunk(tag, payload):
        return (struct.pack(">I", len(payload)) + tag + payload
                + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))

    stride = width * 3
    scanlines = bytearray()
    for row in range(height):
        scanlines.append(0)  # filter type None for every row
        scanlines += rgb[row * stride:(row + 1) * stride]
    header = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", header)
            + chunk(b"IDAT", zlib.compress(bytes(scanlines), 6))
            + chunk(b"IEND", b""))


class VNC:
    """RFB client against the VMware Workstation built-in VNC service.

    The constructor connects and finishes the whole handshake, so the object
    is usable at once (the reinstall chain does exactly that). SetPixelFormat
    goes out only when the server's own format differs from the layout this
    client decodes; SetEncodings is never sent (raw needs no declaration, and
    declaring encodings was observed to silence the update answers of the
    candidate's built-in VNC service).

    Update behaviour (pinned by probes on the real service): the WHOLE screen
    is only sent for the first request of a connection (which must be
    non-incremental); every later request — incremental or not — is answered
    with just part of the regions changed since the last update (incremental
    screenshots missed whole blocks of the installer display), with nothing
    changed a request may go completely unanswered; without a request nothing
    is ever sent; a display-mode switch makes the server drop the connection.
    So frame() always opens a FRESH connection and takes the whole screen
    with its first-request query; the incremental path is never used. Typing
    (measured): uppercase letters need an explicit Shift hold, the Shift
    symbols arrive corrupted even with Shift held and are refused, and the
    plus sign goes out as the keypad-plus keysym. Public methods reconnect
    once on a transport-level failure and redo the operation once; input
    events are only resent when the send itself failed (a send that succeeded
    is never repeated just because a later read found the connection gone).
    All reads are buffered and length-exact under the socket timeout; no
    method prints or logs."""

    def __init__(self, host, port, timeout=15, password=None):
        """Connect to host:port and complete the RFB handshake.

        password=None expects (or falls back to) the no-authentication
        security type; a password selects VNC authentication when the server
        offers it. Connection failures raise VNCConnectError, a rejected
        authentication VNCAuthError."""
        self._host = host
        self._port = port
        self._timeout = timeout
        self._password = password
        self._width = 0
        self._height = 0
        self._server_format = None
        self._name = b""
        self._last_frame = None
        self._buffer = None      # persistent framebuffer pixels (BGRX wire order)
        self._recvbuf = bytearray()  # bytes read but not yet parsed into messages
        self._sock = None
        self._connect()

    # -- lifecycle ---------------------------------------------------------

    def _connect(self):
        """Open the socket and complete the RFB handshake; reset everything
        that belongs to a connection (sync flag, buffers)."""
        try:
            self._sock = socket.create_connection((self._host, self._port),
                                                  timeout=self._timeout)
        except socket.timeout:
            raise VNCConnectError("connecting to the VNC server timed out")
        except OSError:
            raise VNCConnectError("cannot connect to the VNC server "
                                  "(refused or unreachable)")
        self._sock.settimeout(self._timeout)
        try:
            self._handshake(self._password)
            # SetPixelFormat only when the server's own format is not the layout
            # this client decodes (also the way a non-32bpp server is switched to
            # 32bpp); SetEncodings is deliberately never sent — raw needs no
            # declaration, and the candidate's built-in VNC service was observed
            # to stop answering whole-screen update requests once it had seen any
            # SetEncodings message.
            if not self._format_is_target():
                self._send(struct.pack(">B3x", 0) + _PIXEL_FORMAT)
        except (_ServerClosed, _ConnectionBroken):
            self.close()
            raise VNCProtocolError("server closed the connection "
                                   "during the handshake")
        except BaseException:
            self.close()
            raise
        self._buffer = None
        self._recvbuf = bytearray()
        self._last_frame = None

    def _reconnect(self):
        """Drop the current connection and build a new one from scratch; the
        screen content is unknown after a display-mode switch, so a fresh
        connection always starts with an empty buffer."""
        self.close()
        self._connect()

    def _with_reconnect(self, operation):
        """Run `operation`; on a transport-level failure reconnect once and
        run it again. The second failure surfaces as a public error, and no
        private exception ever escapes. Note for typing: a failure in the
        middle of a text means the retry retypes the whole text on the fresh
        connection."""
        try:
            return operation()
        except (_ServerClosed, _ConnectionBroken):
            pass
        self._reconnect()
        try:
            return operation()
        except (_ServerClosed, _ConnectionBroken) as error:
            raise VNCProtocolError("the connection broke again right after "
                                   "a reconnect") from error

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.close()
        return False

    def close(self):
        """Close the connection; safe to call twice."""
        sock = self._sock
        self._sock = None
        if sock is not None:
            try:
                sock.close()
            except OSError:
                pass

    # -- low-level socket helpers ------------------------------------------

    def _send(self, data):
        """Send everything; a closed connection is a protocol error, a broken
        one a transport failure the public methods may retry on."""
        if self._sock is None:
            raise VNCProtocolError("the connection is closed")
        try:
            self._sock.sendall(data)
        except socket.timeout:
            raise VNCTimeoutError("timed out sending to the server")
        except OSError as error:
            raise _ConnectionBroken("the connection broke while sending "
                                    "(%s)" % error.__class__.__name__)

    def _recv_exact(self, count):
        """Read exactly count bytes out of the buffered stream; a short read
        (server closed) raises _ServerClosed for the caller to map."""
        if self._sock is None:
            raise VNCProtocolError("the connection is closed")
        while len(self._recvbuf) < count:
            try:
                chunk = self._sock.recv(count - len(self._recvbuf))
            except socket.timeout:
                raise VNCTimeoutError(
                    "timed out reading %d byte(s) from the server" % count)
            except OSError as error:
                raise _ConnectionBroken("the connection broke while reading "
                                        "(%s)" % error.__class__.__name__)
            if not chunk:
                raise _ServerClosed("server closed the connection with %d "
                                    "byte(s) still expected"
                                    % (count - len(self._recvbuf)))
            self._recvbuf.extend(chunk)
        data = bytes(self._recvbuf[:count])
        del self._recvbuf[:count]
        return data

    # -- handshake ---------------------------------------------------------

    def _handshake(self, password):
        """Protocol and security negotiation, then ServerInit.

        Supports RFB 3.3 / 3.7 / 3.8. In 3.8 the server answers the chosen
        security type with a SecurityResult; in 3.3/3.7 a rejected VNC
        authentication shows up as the server closing the connection, which
        is mapped to VNCAuthError here. Every transport-level break in this
        window is mapped to a public exception — nothing private escapes the
        constructor."""
        server_version = self._recv_exact(12)
        if (not server_version.startswith(b"RFB ")
                or len(server_version) != 12 or server_version[11:] != b"\n"):
            raise VNCProtocolError("not an RFB handshake banner")
        try:
            version = (int(server_version[4:7]), int(server_version[8:11]))
        except ValueError:
            raise VNCProtocolError("unreadable RFB version banner")
        if version not in _VERSIONS:
            raise VNCProtocolError("server speaks RFB %d.%d; this client "
                                   "supports 3.3, 3.7 and 3.8 only"
                                   % version)
        self._send(_VERSIONS[version])

        chosen = None
        try:
            offered = self._read_security_types(version)
            if password is not None and _SEC_VNC_AUTH in offered:
                chosen = _SEC_VNC_AUTH
            elif _SEC_NONE in offered:
                chosen = _SEC_NONE
            elif _SEC_VNC_AUTH in offered:
                chosen = _SEC_VNC_AUTH  # no password given: empty-password key
            else:
                raise VNCProtocolError("server offers none of the supported "
                                       "security types (needs 1 or 2)")
            if version != (3, 3):
                # RFB 3.3 has no client choice: the server dictates the type
                # and the client goes straight to the challenge/ClientInit.
                self._send(struct.pack(">B", chosen))

            if chosen == _SEC_VNC_AUTH:
                challenge = self._recv_exact(16)
                self._send(vnc_auth_response(challenge, password or ""))
            if version == (3, 8):
                (result,) = struct.unpack(">I", self._recv_exact(4))
                if result != 0:
                    raise VNCAuthError("server rejected the authentication "
                                       "(security result %d)" % result)

            # ClientInit (shared), then ServerInit.
            self._send(struct.pack(">B", 1))
            header = self._recv_exact(24)
            (self._width, self._height, bpp, depth, big_endian, true_colour,
             rmax, gmax, bmax, rshift, gshift, bshift,
             name_length) = struct.unpack(">HHBBBBHHHBBB3xI", header)
            self._server_format = (bpp, depth, big_endian, true_colour,
                                   rmax, gmax, bmax, rshift, gshift, bshift)
            self._name = self._recv_exact(name_length)
        except (_ServerClosed, _ConnectionBroken) as closed:
            # In 3.3/3.7 there is no SecurityResult: a server that refuses the
            # VNC authentication just drops the connection right here, so any
            # break in this window after a VNC authentication is a rejection.
            if chosen == _SEC_VNC_AUTH and version != (3, 8):
                raise VNCAuthError("server closed the connection right "
                                   "after the authentication") from closed
            raise VNCProtocolError("server closed the connection during "
                                   "the handshake") from closed
        if self._width <= 0 or self._height <= 0:
            raise VNCProtocolError("unusable ServerInit geometry")
        # A server that is not 32bpp is not refused here: requesting our 32bpp
        # target layout via SetPixelFormat is exactly what that message is for.

    def _format_is_target(self):
        """True when the server's ServerInit format already is the one this
        client decodes: bpp 32, little-endian, true colour, max 255/255/255,
        shifts 16/8/0. Depth is not compared — it does not change how the
        fixed wire layout decodes — so a matching server is left untouched."""
        (bpp, _depth, big_endian, true_colour,
         rmax, gmax, bmax, rshift, gshift, bshift) = self._server_format
        return (bpp == 32 and big_endian == 0 and true_colour == 1
                and rmax == 255 and gmax == 255 and bmax == 255
                and rshift == 16 and gshift == 8 and bshift == 0)

    def _read_security_types(self, version):
        """Read the offered security types; an empty list or an immediate
        close at this stage is treated as an authentication refusal."""
        if version == (3, 3):
            (only,) = struct.unpack(">I", self._recv_exact(4))
            if only == 0:
                raise VNCAuthError("server refused the session at the "
                                   "security stage")
            return [only]
        (count,) = struct.unpack(">B", self._recv_exact(1))
        if count == 0:
            raise VNCAuthError("server offered no security type "
                               "(refused at the security stage)")
        try:
            return list(self._recv_exact(count))
        except _ServerClosed:
            raise VNCAuthError("server closed the connection at the "
                               "security stage")

    # -- framebuffer -------------------------------------------------------

    def _request_full_update(self):
        """One non-incremental update request covering the whole screen.

        Always the FIRST request of a connection: only then does the real
        built-in VNC console answer with the whole screen."""
        self._send(struct.pack(">BBHHHH", 3, 0, 0, 0,
                               self._width, self._height))

    def _fill_buffer(self, timeout):
        """Pull more bytes from the socket into the receive buffer, waiting up
        to `timeout` seconds; False when nothing arrived in time."""
        if self._sock is None:
            raise VNCProtocolError("the connection is closed")
        self._sock.settimeout(timeout)
        try:
            chunk = self._sock.recv(65536)
        except socket.timeout:
            return False
        except OSError as error:
            raise _ConnectionBroken("the connection broke while reading "
                                    "(%s)" % error.__class__.__name__)
        if not chunk:
            raise _ServerClosed("server closed the connection")
        self._recvbuf.extend(chunk)
        return True

    def _parse_buffered_message(self):
        """Parse one complete server message out of the receive buffer.

        Returns ("rects", [(x, y, w, h, raw_pixels), ...]) for a
        FramebufferUpdate (possibly empty), ("skip",) for messages without
        framebuffer data (Bell, ServerCutText, colour-map entries), or None
        when the buffer does not yet hold a complete message. Incomplete
        bytes stay in the buffer; nothing is ever read past a message."""
        buf = self._recvbuf
        if len(buf) < 1:
            return None
        message_type = buf[0]
        if message_type == _MSG_FRAMEBUFFER_UPDATE:
            if len(buf) < 4:
                return None
            (rectangles,) = struct.unpack_from(">H", buf, 2)
            position = 4
            rects = []
            for _ in range(rectangles):
                if len(buf) < position + 12:
                    return None
                x, y, w, h, encoding = struct.unpack_from(">HHHHi", buf, position)
                if encoding != 0:
                    raise VNCProtocolError(
                        "server sent framebuffer encoding %d; only raw (0) "
                        "is implemented" % encoding)
                end = position + 12 + w * h * 4
                if len(buf) < end:
                    return None
                rects.append((x, y, w, h, bytes(buf[position + 12:end])))
                position = end
            del buf[:position]
            return ("rects", rects)
        if message_type == _MSG_SET_COLOUR_MAP_ENTRIES:
            if len(buf) < 6:
                return None
            _first, count = struct.unpack_from(">HH", buf, 2)
            end = 6 + count * 6
            if len(buf) < end:
                return None
            del buf[:end]  # colour values, ignored
            return ("skip",)
        if message_type == _MSG_BELL:
            del buf[:1]
            return ("skip",)
        if message_type == _MSG_SERVER_CUT_TEXT:
            if len(buf) < 8:
                return None
            (length,) = struct.unpack_from(">I", buf, 4)
            end = 8 + length
            if len(buf) < end:
                return None
            del buf[:end]  # clipboard text, ignored
            return ("skip",)
        raise VNCProtocolError("unknown server message type %d" % message_type)

    def _next_message(self, timeout):
        """The next complete server message, blocking up to `timeout` seconds
        for whatever bytes are still missing; VNCTimeoutError on a quiet
        server."""
        while True:
            kind = self._parse_buffered_message()
            if kind is not None:
                return kind
            if not self._fill_buffer(timeout):
                raise VNCTimeoutError("timed out reading the next server "
                                      "message")

    def _drain_pending(self):
        """Move everything the server has already pushed (and anything that
        arrives without blocking) into the receive buffer, then merge every
        complete message into the persistent frame buffer. These rectangles
        are merged but NOT counted toward the current request's coverage."""
        if self._sock is None:
            raise VNCProtocolError("the connection is closed")
        try:
            self._sock.settimeout(0)  # non-blocking: drain only what is ready
            while True:
                try:
                    chunk = self._sock.recv(65536)
                except (BlockingIOError, InterruptedError):
                    break
                if not chunk:
                    raise _ServerClosed("server closed the connection")
                self._recvbuf.extend(chunk)
        except OSError as error:
            raise _ConnectionBroken("the connection broke while reading "
                                    "(%s)" % error.__class__.__name__)
        finally:
            self._sock.settimeout(self._timeout)
        while True:
            kind = self._parse_buffered_message()
            if kind is None:
                break
            if kind[0] == "rects":
                self._absorb(kind[1], None)

    def _absorb(self, rects, covered):
        """Merge raw rectangles into the persistent frame buffer; when
        `covered` is given, also count newly covered pixels (this round's
        coverage) and return the count."""
        newly = 0
        for x, y, w, h, raw in rects:
            if x + w > self._width or y + h > self._height:
                raise VNCProtocolError("framebuffer rectangle (%d,%d %dx%d) "
                                       "falls outside the screen" % (x, y, w, h))
            for row in range(h):
                target = (y + row) * self._width + x
                start = target * 4
                self._buffer[start:start + w * 4] = raw[row * w * 4:(row + 1) * w * 4]
                if covered is not None:
                    fresh = covered[target:target + w].count(0)
                    covered[target:target + w] = b"\x01" * w
                    newly += fresh
        return newly

    def frame(self):
        """Fetch the whole screen as (rgb_bytes, width, height).

        EVERY call opens a fresh connection first (the old one is closed):
        on the real built-in VNC console only the first request of a
        connection returns the whole screen, and screenshots assembled from
        later incremental answers were measured to miss whole blocks of the
        display — so the incremental path is never used. The fresh
        connection's one non-incremental full-screen request is read until
        rectangles received after it cover every pixel (queued rectangles
        merge into the buffer without counting; a quiet server may be poked
        once per read slice; the overall limit is the constructor
        `timeout`)."""
        def once():
            self._reconnect()          # fresh connection: whole screen again
            self._sync_full_screen()   # one non-incremental full-screen query
            return self._current_rgb()
        return self._with_reconnect(once)

    def _sync_full_screen(self):
        """Request and read the whole screen on a freshly opened connection."""
        deadline = time.monotonic() + self._timeout
        total = self._width * self._height
        if self._buffer is None:
            self._buffer = bytearray(total * 4)
        covered = bytearray(total)  # this round's coverage, fresh per call
        covered_count = 0
        self._drain_pending()
        self._request_full_update()
        while covered_count < total:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise VNCTimeoutError("the frame did not cover the whole "
                                      "screen within the timeout")
            try:
                kind = self._next_message(min(remaining, _FRAME_READ_SLICE))
            except VNCTimeoutError:
                if time.monotonic() >= deadline:
                    raise VNCTimeoutError("the frame did not cover the whole "
                                          "screen within the timeout")
                # Quiet server while still short of coverage: poke it once.
                self._request_full_update()
                continue
            if kind[0] == "skip":
                continue  # Bell / cut text / colour map: keep reading
            covered_count += self._absorb(kind[1], covered)

    def _current_rgb(self):
        """The persistent buffer reordered from BGRX wire bytes to RGB."""
        total = self._width * self._height
        rgb = bytearray(total * 3)
        rgb[0::3] = self._buffer[2::4]
        rgb[1::3] = self._buffer[1::4]
        rgb[2::3] = self._buffer[0::4]
        self._last_frame = bytes(rgb)
        return (self._last_frame, self._width, self._height)

    def capture_png(self, path):
        """Write the current screen to path as PNG; returns (width, height)."""
        def once():
            rgb, width, height = self.frame()
            with open(path, "wb") as handle:
                handle.write(_png_bytes(width, height, rgb))
            return (width, height)
        return self._with_reconnect(once)

    def wait_change(self, timeout, poll=0.2):
        """Poll full frames (each from its own fresh connection) until the
        picture differs from the previous one or the deadline passes; True
        when something changed, else False."""
        deadline = time.monotonic() + timeout
        reference = self._last_frame
        if reference is None:
            reference = self.frame()[0]
        while time.monotonic() < deadline:
            time.sleep(poll)
            rgb = self.frame()[0]
            if rgb != reference:
                return True
        return False

    # -- input -------------------------------------------------------------

    def key(self, ks, delay=0.05):
        """Press and release one key: KeyEvent down, sleep(delay), up.

        The event is only resent after a reconnect when the send itself
        failed (it then never reached the server); a send that succeeded is
        never repeated."""
        def once():
            self._send(struct.pack(">BB2xI", 4, 1, ks))
            if delay:
                time.sleep(delay)
            self._send(struct.pack(">BB2xI", 4, 0, ks))
        self._with_reconnect(once)

    def type_text(self, text, delay=0.04):
        """Type a string key by key (press+release per character).

        The WHOLE text is validated before the first key event exists, so an
        unsupported character can never leave a partial input behind.
        Measured on the real built-in VNC console: uppercase A-Z only arrives
        correctly as an explicit Shift hold (Shift down, letter down, letter
        up, Shift up), the Shift symbols ~!@#$%^&*()_`{}|:"<>? arrive
        corrupted even with Shift held and are refused, the plus sign goes
        out as the keypad-plus keysym (the plain 0x2B keysym lands as "="
        right after a Shift sequence), \n is Enter and \t is Tab, and other
        printable ASCII plus Latin-1 A0-FF go out as their code points.
        Shift is released on every path (try/finally here, and the retry
        after a reconnect lifts Shift first), so it can never stay pressed.
        A failure in the middle retypes the whole text on the fresh
        connection."""
        plan = _typing_plan(text)  # ValueError before any key event exists
        shift_up = struct.pack(">BB2xI", 4, 0, _KEY_SHIFT)
        state = {"retry": False}

        def once():
            retry = state["retry"]
            state["retry"] = True
            if retry:
                # A previous attempt died mid-text: lift Shift on the fresh
                # connection first so no modifier can stay stuck on the guest.
                self._send(shift_up)
            shift_down = False
            try:
                for keysym, with_shift in plan:
                    if with_shift:
                        self._send(struct.pack(">BB2xI", 4, 1, _KEY_SHIFT))
                        shift_down = True
                    self._send(struct.pack(">BB2xI", 4, 1, keysym))
                    time.sleep(_KEY_HOLD)
                    self._send(struct.pack(">BB2xI", 4, 0, keysym))
                    if with_shift:
                        self._send(shift_up)
                        shift_down = False
                    if delay:
                        time.sleep(delay)
            finally:
                if shift_down:
                    try:
                        self._send(shift_up)
                    except (_ConnectionBroken, _ServerClosed):
                        pass  # dying connection; the retry lifts Shift first
        self._with_reconnect(once)

    def _pointer(self, x, y, mask):
        if not 0 <= x <= 0xFFFF or not 0 <= y <= 0xFFFF:
            raise ValueError("pointer coordinates must fit in 16 bits")
        self._send(struct.pack(">BBHH", 5, mask, x, y))

    def move(self, x, y):
        """Move the pointer without buttons pressed (one PointerEvent)."""
        self._with_reconnect(lambda: self._pointer(x, y, 0))

    def click(self, x, y, button=1):
        """Click button 1..3 at (x, y): move, press, release (three events)."""
        if not isinstance(button, int) or isinstance(button, bool) or not 1 <= button <= 3:
            raise ValueError("click: button must be 1, 2 or 3")
        mask = 1 << (button - 1)
        def once():
            self._pointer(x, y, 0)
            self._pointer(x, y, mask)
            self._pointer(x, y, 0)
        self._with_reconnect(once)
