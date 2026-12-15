#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""vnc_ctl.py 自测（重装链 VNC 封装重建；2026-12-15）。

覆盖（工单判据，逐项字节级对照）：
  1  无认证握手 + capture_png：服务端初始宣告大端 32bpp（客户端必须发
     SetPixelFormat，之后像素按小端解释才正确）、先回一个空更新再回
     Bell+ServerCutText+色表+两个 raw 矩形拼出的 8x4 整帧；解析生成的 PNG
     （核 CRC、IHDR、解 IDAT、每行 filter 0、逐像素 RGB）等于已知像素。
  2  VNC 认证（RFB 3.8）：固定 16 字节挑战、核对响应；口令对 → SecurityResult=0
     通过；口令错 → SecurityResult=1 → VNCAuthError（消息里无地址）。
  3  3.7 下 VNC 认证被拒即断线 → VNCAuthError；另附 3.7/3.3 无认证握手两格。
  4  DES 已知答案：密钥 133457799BBCDFF1、明文 0123456789ABCDEF → 密文
     85E813540F0AB405；另核 VNC 密钥=口令逐字节按位反转（独立实现对照）。
  5  key(0xFF0D)：恰两包，按下/抬起，keysym 与 down 标志正确。
  6  type_text("yes\\n")：keysym 序列 y,e,s,Enter，逐字符按下+抬起。
  7  click(3,2)：恰三包（掩码 0,1,0，坐标不变）；move(5,7)：恰一包掩码 0。
  8  连接无人监听的回环端口 → VNCConnectError。
  9  wait_change：画面变了返回 True、没变到超时返回 False；frame() 形状同核。
  10 上下文管理器与 close() 幂等。
  11 接口覆盖：从 reinstall_candidate.py 源码正则抽出全部 v.<方法>( 调用，
     断言都在 VNC 上存在；签名（名字、顺序、默认值）与脚本调用一字不差；
     库不 print。
  12 从不发 SetEncodings：假服务端收到 type=2 即判失败（真机探针表明内置
     VNC 服务收到编码声明后对整屏更新请求不再回应），并在 case1/13/14 显式
     断言事件列表里没有 encodings。
  13 服务端初始格式已是目标格式（bpp32/小端/true colour/255/16,8,0）→ 客户端
     不发 SetPixelFormat，截图仍逐像素正确。
  14 服务端初始 bpp=16 → 不拒绝，恰发一个 SetPixelFormat 切到 32bpp 目标
     格式，之后截图逐像素正确。
  15 VMware 更新策略（真机形态，假服务端同规则）：每条连接只有首个非增量
     请求回整屏、之后只回变化区域、无变化不回应。用例 A：首帧逐像素正确；
     服务端改一块区域后下一次 capture_png 在 1 s 内返回且恰反映该变化；
     再取一帧（无变化）同样 1 s 内返回。
  16 用例 B：服务端中途断线（模拟显示模式切换）→ 下一次 capture_png 自动
     重连恰好一次、重新整屏同步、逐像素正确（新连接内容为变化后版本）。
  17 用例 C：按键发送遇到已断连接 → 重连并重发恰好一对；按键已成功送达、
  　　之后的读才发现断线 → 捕获重连但按键不重发。
  18 用例 D：首个请求也只回小区域、永不整屏 → timeout=1 s 内抛
     VNCTimeoutError，不挂死。
  19 连接已 close() 之后：输入方法（key/type_text/move/click）→ 抛公开
     VNCProtocolError（不是套接字为空导致的属性错误，也不是私有异常）；
     v5 起 frame()/capture_png() 的契约就是新开连接，close 后调用会重连
     成功并返回整帧（本格同时断言）。
  20 握手刚完成、客户端发 SetPixelFormat 的瞬间连接被重置 → 构造器抛公开
     VNCProtocolError（脚本化假套接字精确注入，不依赖真 RST 的时序）。
  21 用例 E：断线后重连，重连那次握手被服务端切断 → 公开方法抛公开异常，
     恰好只尝试一次重连。
  22 打字（真机实测规则）：大写字母=显式 Shift 按下→字母→抬起→Shift 抬起
     （`Az09+/=Qq` 逐键核对）；`+` 一律发小键盘加号 keysym 0xFFAB、不带
     Shift（普通 0x2B 紧跟 Shift 序列后会落成等号，实测）；需要 Shift 的
     符号（~!@#$%^&*()_`{}|:"<>?）→ 在第一个键事件之前抛 ValueError
     （绝不部分输入）；108 字符混合长串逐键正确、Shift 按下/抬起配对。
  23 取帧走新连接：服务端提供 hide_until_fresh 钩子——某块变化只在「新连接
     的首次整屏」出现、增量请求一律不回（缺陷 B 的形态）→ capture_png 必须
     反映它，且恰好多接受一条连接。
  （v3 的「多话服务端」用例已删：真机探针证明服务端是一问一答的，之前看到
  的不请自发小更新流是 v2 客户端请求风暴自己造成的——见 lane NOTES。）

假 RFB 服务端是本文件里的一个线程，监听 127.0.0.1 临时端口，用完即关
（settle() 先 join 再断言事件，消除与服务端线程的时序竞争）；夹具只建在
tempfile 里，退出前清理；一律 -B，不留 __pycache__。夹具里的口令是不像
密钥的假值。结尾打印 SUMMARY: pass=N fail=M，全绿退出码 0。
"""
import importlib.util
import inspect
import os
import re
import shutil
import socket
import struct
import sys
import tempfile
import threading
import time
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
VNC_CTL = os.path.join(HERE, "vnc_ctl.py")
REINSTALL = os.path.join(HERE, "reinstall_candidate.py")

PASSWORD = "fixture-not-a-key"      # shape-only fixture value, not a credential
WRONG_PASSWORD = "wrong-fixture-value"
CHALLENGE = bytes(range(16))
WIDTH, HEIGHT = 8, 4
SERVER_NAME = b"fixture-cand"

# The formats the fake server may *declare* in ServerInit. Pixels on the wire
# are always little-endian 32bpp: in the big-endian and bpp-16 variants the
# client must first switch the server with SetPixelFormat (after which the
# effective format is the requested little-endian one), in the target variant
# the declaration already matches and the pixels are little-endian as-is.
INIT_FORMAT_BIG_ENDIAN = struct.pack(">BBBBHHHBBB3x",
                                     32, 24, 1, 1, 255, 255, 255, 16, 8, 0)
INIT_FORMAT_TARGET = struct.pack(">BBBBHHHBBB3x",
                                 32, 24, 0, 1, 255, 255, 255, 16, 8, 0)
INIT_FORMAT_BPP16 = struct.pack(">BBBBHHHBBB3x",
                                16, 24, 0, 1, 255, 255, 255, 16, 8, 0)


def load_module():
    """Load vnc_ctl.py from this directory (the -I run keeps sys.path clean)."""
    spec = importlib.util.spec_from_file_location("vnc_ctl_selftest", VNC_CTL)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


VNC_CTL_MOD = load_module()


def pixel(x, y, lift=0):
    """The known RGB of frame pixel (x, y) (all channels pairwise distinct)."""
    r = ((10 + x * 25 + y) + lift) & 0xFF
    g = (200 - y * 30 - x) & 0xFF
    b = (5 + x * 7 + y * 11) & 0xFF
    return (r, g, b)


def raw_region(rx, ry, rw, rh, lift=0):
    """Raw little-endian 32bpp pixels of an arbitrary screen rectangle."""
    data = bytearray()
    for y in range(ry, ry + rh):
        for x in range(rx, rx + rw):
            r, g, b = pixel(x, y, lift)
            data += struct.pack("<I", (r << 16) | (g << 8) | b)
    return bytes(data)


def raw_rect(rx, rw, lift=0):
    """Raw little-endian 32bpp pixels of a rect of width rw covering all rows."""
    return raw_region(rx, 0, rw, HEIGHT, lift)


def fb_update(*rects):
    """One FramebufferUpdate message carrying the given raw rects."""
    payload = struct.pack(">BBH", 0, 0, len(rects))
    for x, y, w, h, raw in rects:
        payload += struct.pack(">HHHHi", x, y, w, h, 0) + raw
    return payload


EMPTY_UPDATE = struct.pack(">BBH", 0, 0, 0)
BELL_MESSAGE = b"\x02"
CUT_MESSAGE = struct.pack(">B3xI", 6, 5) + b"hello"
COLOUR_MAP_MESSAGE = struct.pack(">BBHH", 1, 0, 0, 2) + b"\x00" * 12
FRAME_A = fb_update((0, 0, 4, 4, raw_rect(0, 4)), (4, 0, 4, 4, raw_rect(4, 4)))
FRAME_B = fb_update((0, 0, 4, 4, raw_rect(0, 4, 1)), (4, 0, 4, 4, raw_rect(4, 4, 1)))


def recv_exact(conn, count):
    """Length-exact read for the fake server side."""
    data = bytearray()
    while len(data) < count:
        chunk = conn.recv(count - len(data))
        if not chunk:
            raise ConnectionError("client closed with %d byte(s) pending"
                                  % (count - len(data)))
        data.extend(chunk)
    return bytes(data)


def _reset_close(conn):
    """Close with a TCP reset, so the peer's next send fails outright instead
    of first succeeding into a half-closed socket."""
    conn.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("hh", 1, 0))
    try:
        conn.close()
    except OSError:
        pass


def read_client_message(conn):
    """Parse one client-to-server RFB message; None on a clean EOF boundary."""
    head = conn.recv(1)
    if not head:
        return None
    kind = head[0]
    if kind == 0:  # SetPixelFormat
        return ("pixelformat", recv_exact(conn, 19))
    if kind == 2:  # SetEncodings
        recv_exact(conn, 3)
        (count,) = struct.unpack(">H", recv_exact(conn, 2))
        return ("encodings", struct.unpack(">%di" % count, recv_exact(conn, 4 * count)))
    if kind == 3:  # FramebufferUpdateRequest
        values = struct.unpack(">BBHHHH", head + recv_exact(conn, 9))
        return ("fbreq", values[1], values[2], values[3], values[4], values[5])
    if kind == 4:  # KeyEvent
        values = struct.unpack(">B2xI", recv_exact(conn, 7))
        return ("key", bool(values[0]), values[1])
    if kind == 5:  # PointerEvent
        values = struct.unpack(">BBHH", head + recv_exact(conn, 5))
        return ("pointer", values[1], values[2], values[3])
    raise AssertionError("fake server: unexpected client message type %d" % kind)


class FakeRFBServer(threading.Thread):
    """Fake RFB server accepting any number of consecutive connections;
    logs client messages.

    Serves the configured protocol version and security types, then answers
    update requests either from the scripted `updates` list (legacy mode,
    repeating the last entry; used by the wire-format cases) or, in vmware
    mode, exactly like the real built-in VNC service was probed to behave:
    the whole screen only for the first non-incremental request of a
    connection, afterwards just the regions changed since the last update
    (any request type), and no answer at all when nothing changed.
    `auth_close` drops the connection right after the VNC authentication
    response (the 3.3/3.7 rejection shape). Accepts any number of
    consecutive connections; `shutdown()` stops the listener."""

    def __init__(self, version=b"RFB 003.008\n", sec_types=(1,),
                 password=None, updates=(), auth_close=False,
                 init_format=INIT_FORMAT_BIG_ENDIAN,
                 width=WIDTH, height=HEIGHT,
                 vmware=False, never_full=False, reset_before_banner=0):
        super().__init__(daemon=True)
        self.version = version
        self.sec_types = sec_types
        self.password = password
        self.updates = list(updates)
        self.auth_close = auth_close
        self.init_format = init_format
        self.width = width
        self.height = height
        self.vmware = vmware
        self.never_full = never_full
        self.events = []
        self.error = None
        self._conn = None
        self._conn_lock = threading.Lock()
        self._update_index = 0  # scripted list advances across connections
        # vmware-mode screen state: the content revision (pixel lift) and the
        # regions changed since the last update that was sent.
        self._lift = 0
        self._dirty = []
        self._full_sent = False  # per connection
        self.connections_accepted = 0
        # A change that only the first whole-screen request of a NEW connection
        # ever carries (the measured unreliability of the increment path).
        self._fresh = None  # (x, y, w, h, lift) or None
        # fault injection for the public-error cases (see case21): how many
        # upcoming connections to reset before the banner is sent
        self.reset_before_banner = reset_before_banner
        if vmware and never_full:
            # even the very first request only ever gets a small region
            self._dirty = [(0, 0, 16, 16)]
        listener = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        self._listener = listener
        self.port = listener.getsockname()[1]

    def shutdown(self):
        """Close the listener so the accept loop (and the thread) ends."""
        try:
            self._listener.close()
        except OSError:
            pass

    def change_region(self, x, y, w, h, lift=1):
        """Change one screen region (the client only learns about it on its
        next request, as the change region)."""
        self._lift = lift
        self._dirty.append((x, y, w, h))

    def hide_until_fresh(self, x, y, w, h, lift=1):
        """A change that only the first whole-screen request of a NEW
        connection ever carries; incremental requests never show it (the
        measured unreliability of the increment path, defect B)."""
        self._fresh = (x, y, w, h, lift)

    def _render(self, rx, ry, rw, rh):
        """Raw pixels of a region: the fresh-only region renders with its own
        lift, everything else with the global content revision."""
        data = bytearray()
        for yy in range(ry, ry + rh):
            for xx in range(rx, rx + rw):
                lift = self._lift
                if self._fresh is not None:
                    fx, fy, fw, fh, fresh_lift = self._fresh
                    if fx <= xx < fx + fw and fy <= yy < fy + fh:
                        lift = fresh_lift
                r, g, b = pixel(xx, yy, lift)
                data += struct.pack("<I", (r << 16) | (g << 8) | b)
        return bytes(data)

    def drop_connection(self, reset=False):
        """Simulate a display-mode switch: the server drops the connection.
        With reset=True the close sends a TCP reset, so the client's next
        send fails outright instead of first succeeding into a half-closed
        socket."""
        conn = self._conn
        if conn is not None:
            if reset:
                conn.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER,
                                struct.pack("hh", 1, 0))
            try:
                conn.close()
            except OSError:
                pass

    def run(self):
        try:
            while True:
                conn, _addr = self._listener.accept()
                conn.settimeout(10)
                self._conn = conn
                self._full_sent = False  # whole screen again per connection
                self.connections_accepted += 1
                if self.reset_before_banner > 0:
                    self.reset_before_banner -= 1
                    _reset_close(conn)
                    continue
                try:
                    self._serve(conn)
                except (ConnectionResetError, ConnectionAbortedError):
                    pass  # the client hung up mid-stream: normal teardown
                except OSError:
                    pass  # e.g. the socket closed underneath us (drop test)
                except Exception as error:  # recorded for the main thread
                    self.error = error
                finally:
                    try:
                        conn.close()  # the client may wait for this EOF
                    except OSError:
                        pass
        except OSError:
            pass  # the listener was shut down: time to stop
        finally:
            self._listener.close()

    def _serve(self, conn):
        conn.sendall(self.version)
        client_version = recv_exact(conn, 12)
        self.events.append(("version", client_version))
        version38 = self.version == b"RFB 003.008\n"
        if self.version == b"RFB 003.003\n":
            # RFB 3.3: the server dictates one type, there is no client choice.
            conn.sendall(struct.pack(">I", self.sec_types[0]))
            chosen = self.sec_types[0]
        else:
            conn.sendall(bytes([len(self.sec_types)]) + bytes(self.sec_types))
            chosen = recv_exact(conn, 1)[0]
        self.events.append(("security", chosen))
        if chosen == 2:
            conn.sendall(CHALLENGE)
            response = recv_exact(conn, 16)
            self.events.append(("authresp", response))
            expected = VNC_CTL_MOD.vnc_auth_response(CHALLENGE, self.password or "")
            if response != expected:
                if version38:
                    conn.sendall(struct.pack(">I", 1))
                return  # 3.3/3.7: rejection is the close itself
            if version38:
                conn.sendall(struct.pack(">I", 0))  # SecurityResult: accepted
        elif version38:
            conn.sendall(struct.pack(">I", 0))  # SecurityResult: no auth needed
        if self.auth_close:
            return  # the 3.3/3.7 rejection shape: drop right after the response
        self.events.append(("clientinit", recv_exact(conn, 1)[0]))
        conn.sendall(struct.pack(">HH", self.width, self.height) + self.init_format
                     + struct.pack(">I", len(SERVER_NAME)) + SERVER_NAME)
        while True:
            message = read_client_message(conn)
            if message is None:
                return
            self.events.append(message)
            if message[0] == "encodings":
                # The real built-in VNC service goes silent on update requests
                # once it has seen SetEncodings; mirror that and fail loudly.
                self.error = AssertionError(
                    "client sent SetEncodings; this client must never "
                    "declare encodings")
                return
            if message[0] == "fbreq":
                if self.vmware:
                    self._answer_vmware(conn, incremental=message[1])
                elif self.updates:
                    index = min(self._update_index, len(self.updates) - 1)
                    self._update_index += 1
                    conn.sendall(self.updates[index])

    def _answer_vmware(self, conn, incremental):
        """The probed update policy of the real built-in VNC service."""
        with self._conn_lock:
            if not self._full_sent and not incremental and not self.never_full:
                # whole screen, once per connection, non-incremental only
                conn.sendall(fb_update((0, 0, self.width, self.height,
                                        self._render(0, 0, self.width,
                                                     self.height))))
                self._full_sent = True
                self._dirty = []
                return
            if not self._dirty:
                return  # nothing changed since the last update: no answer
            rects = [(x, y, w, h, self._render(x, y, w, h))
                     for x, y, w, h in self._dirty]
            conn.sendall(fb_update(*rects))
            self._dirty = []

    def of_kind(self, kind):
        """All logged events of one message kind, in order."""
        return [event for event in self.events if event[0] == kind]


def parse_png(data):
    """Verify the PNG envelope and return (ihdr_fields, decompressed_scanlines)."""
    assert data[:8] == b"\x89PNG\r\n\x1a\n", "PNG signature mismatch"
    chunks = []
    pos = 8
    while pos < len(data):
        (length,) = struct.unpack(">I", data[pos:pos + 4])
        tag = data[pos + 4:pos + 8]
        payload = data[pos + 8:pos + 8 + length]
        (crc,) = struct.unpack(">I", data[pos + 8 + length:pos + 12 + length])
        assert crc == zlib.crc32(tag + payload) & 0xFFFFFFFF, \
            "PNG CRC mismatch for %r" % tag
        chunks.append((tag, payload))
        pos += 12 + length
    assert pos == len(data), "trailing bytes after IEND"
    tags = [tag for tag, _payload in chunks]
    assert tags[0] == b"IHDR" and tags[-1] == b"IEND", "IHDR/IEND placement"
    assert tags.count(b"IDAT") == 1, "expected exactly one IDAT chunk"
    idat = b"".join(payload for tag, payload in chunks if tag == b"IDAT")
    ihdr = struct.unpack(">IIBBBBB", chunks[0][1])
    return ihdr, zlib.decompress(idat)


class Case:
    """One self-test case: a fresh fake server plus a self-cleaning temp dir.

    settle() joins the server thread and re-raises its error, so event
    assertions never race the server; __exit__ re-checks after the body."""

    def __init__(self, **server_options):
        self.server = FakeRFBServer(**server_options)
        self.temp = None

    def __enter__(self):
        self.server.start()
        self.temp = tempfile.mkdtemp(prefix="vncctl-selftest-")
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        try:
            shutil.rmtree(self.temp, ignore_errors=True)
        finally:
            self.server.shutdown()  # break the accept loop, then join
            self.server.join(timeout=10)
            alive = self.server.is_alive()
            error = self.server.error
        if exc_type is None:  # a body failure is reported as-is, not masked
            if alive:
                raise AssertionError("fake server thread did not finish")
            if error is not None:
                raise AssertionError("fake server error: %r" % (error,))
        return False

    def settle(self, timeout=10):
        """Stop the listener, join the server thread, surface its error."""
        self.server.shutdown()
        self.server.join(timeout=timeout)
        if self.server.is_alive():
            raise AssertionError("fake server thread did not finish in time")
        if self.server.error is not None:
            raise AssertionError("fake server error: %r" % (self.server.error,))

    def shot_path(self, name):
        return os.path.join(self.temp, name)


PASS = []
FAIL = []


def check(index, name, function):
    """Run one case; record PASS/FAIL, never let one red case stop the rest."""
    try:
        function()
    except Exception as error:  # noqa: BLE001 - the point of a self-test
        FAIL.append("case%d %s: %s: %s" % (index, name,
                                           error.__class__.__name__, error))
        sys.stdout.write("FAIL case%d %s (%s: %s)\n"
                         % (index, name, error.__class__.__name__, error))
    else:
        PASS.append(index)
        sys.stdout.write("PASS case%d %s\n" % (index, name))


def assert_pixel_format_logged(lane, count=1):
    """Every SetPixelFormat the client sent (one per non-target-format
    connection), field by field."""
    pix = lane.server.of_kind("pixelformat")
    assert len(pix) == count, \
        "exactly %d SetPixelFormat expected, got %d" % (count, len(pix))
    for _event, payload in pix:
        (bpp, depth, big_endian, true_colour, rmax, gmax, bmax,
         rshift, gshift, bshift) = struct.unpack(">3xBBBBHHHBBB3x", payload)
        assert (bpp, depth, big_endian, true_colour) == (32, 24, 0, 1), \
            "pixel format must be 32bpp/24/LE/true-colour"
        assert (rmax, gmax, bmax) == (255, 255, 255), "channel maxima 255"
        assert (rshift, gshift, bshift) == (16, 8, 0), "channel shifts 16/8/0"


def assert_no_encodings_logged(lane):
    """The client must never send SetEncodings: raw needs no declaration, and
    a real built-in VNC service was observed to stop answering whole-screen
    update requests once it had seen any SetEncodings message."""
    assert lane.server.of_kind("encodings") == [], \
        "the client must never send SetEncodings"


def _expected_key_events(text):
    """The exact KeyEvent log of typing `text` under the v5 rules: uppercase
    letters wrapped in an explicit Shift hold, "+" as the keypad-plus keysym
    0xFFAB without Shift, everything else as its code-point keysym."""
    events = []
    for character in text:
        if character == "\n":
            keysym, with_shift = 0xFF0D, False
        elif character == "\t":
            keysym, with_shift = 0xFF09, False
        elif character == "+":
            keysym, with_shift = 0xFFAB, False
        else:
            keysym = ord(character)
            with_shift = "A" <= character <= "Z"
        if with_shift:
            events.append(("key", True, 0xFFE1))
        events.append(("key", True, keysym))
        events.append(("key", False, keysym))
        if with_shift:
            events.append(("key", False, 0xFFE1))
    return events


def assert_png_pixels(path, width=WIDTH, height=HEIGHT, lift=0):
    """The PNG at path must decode to the known pixel grid byte for byte."""
    with open(path, "rb") as handle:
        ihdr, raw = parse_png(handle.read())
    assert ihdr == (width, height, 8, 2, 0, 0, 0), \
        "IHDR must be 8-bit RGB, no interlace: %r" % (ihdr,)
    stride = 1 + width * 3
    assert len(raw) == height * stride, "scanline bytes length"
    for y in range(height):
        assert raw[y * stride] == 0, "every row uses filter type 0"
        for x in range(width):
            base = y * stride + 1 + x * 3
            assert (raw[base], raw[base + 1], raw[base + 2]) == pixel(x, y, lift), \
                "pixel (%d,%d) differs" % (x, y)


def case1_capture_png():
    """No-auth handshake, empty update first, two raw rects, byte-checked PNG.

    The server declares a big-endian 32bpp format, so the client must switch
    it with SetPixelFormat and then decode the little-endian wire bytes.
    v5: capture_png takes a FRESH connection, so the case sees two full
    handshakes (constructor + frame) and still exactly two whole-screen
    requests on the frame's connection."""
    with Case(updates=[EMPTY_UPDATE,
                       BELL_MESSAGE + CUT_MESSAGE + COLOUR_MAP_MESSAGE
                       + FRAME_A]) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            path = lane.shot_path("shot.png")
            got = client.capture_png(path)
            assert got == (WIDTH, HEIGHT), "capture_png returns (width, height)"
            assert_png_pixels(path)
        finally:
            client.close()
        lane.settle()
        # Event assertions only after settle(): no race with the server thread.
        # Two connections (constructor + the frame's fresh connection), so the
        # handshake events appear twice.
        assert lane.server.of_kind("version") == [("version", b"RFB 003.008\n")] * 2, \
            "client must answer RFB 003.008 on every connection"
        assert lane.server.of_kind("security") == [("security", 1)] * 2, \
            "client must pick security type 1 on every connection"
        assert lane.server.of_kind("clientinit") == [("clientinit", 1)] * 2, \
            "client must send ClientInit shared=1 on every connection"
        assert_pixel_format_logged(lane, count=2)
        assert_no_encodings_logged(lane)
        requests = lane.server.of_kind("fbreq")
        assert requests and all(r == ("fbreq", 0, 0, 0, WIDTH, HEIGHT)
                                for r in requests), \
            "every update request must be non-incremental full-screen"
        assert len(requests) == 2, \
            "capture_png issues two requests (one after the empty update): %d" \
            % len(requests)


def case2_auth_ok():
    """VNC authentication (RFB 3.8) with the right password passes."""
    with Case(sec_types=(2,), password=PASSWORD, updates=[FRAME_A]) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5,
                                 password=PASSWORD)
        try:
            client.capture_png(lane.shot_path("auth-ok.png"))
        finally:
            client.close()
        lane.settle()
        responses = lane.server.of_kind("authresp")
        # v5: two connections (constructor + the frame's fresh connection),
        # each answered the challenge with 16 bytes
        assert len(responses) == 2 and all(len(r[1]) == 16 for r in responses), \
            "the client must answer the 16-byte challenge with 16 bytes"


def case3_auth_wrong_password():
    """VNC authentication with a wrong password raises VNCAuthError."""
    with Case(sec_types=(2,), password=PASSWORD) as lane:
        try:
            VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5,
                            password=WRONG_PASSWORD)
        except VNC_CTL_MOD.VNCAuthError as error:
            assert "127.0.0.1" not in str(error), "no address in error messages"
        else:
            raise AssertionError("a wrong password must raise VNCAuthError")
        lane.settle()
        assert lane.server.of_kind("security") == [("security", 2)], \
            "the client must have picked VNC authentication"


def case4_auth_close_37():
    """RFB 3.7 VNC authentication with the right password, but the server
    drops the connection instead of continuing: VNCAuthError."""
    with Case(version=b"RFB 003.007\n", sec_types=(2,), password=PASSWORD,
              auth_close=True) as lane:
        try:
            VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5,
                            password=PASSWORD)
        except VNC_CTL_MOD.VNCAuthError:
            pass
        else:
            raise AssertionError("a 3.7 close after VNC auth is a rejection")


def case5_des_known_answer():
    """DES known-answer vector plus the VNC bit-reversal cross-check."""
    ct = VNC_CTL_MOD.des_encrypt_block(bytes.fromhex("0123456789ABCDEF"),
                                       bytes.fromhex("133457799BBCDFF1"))
    assert ct == bytes.fromhex("85E813540F0AB405"), \
        "DES KAT: got %s" % ct.hex()

    def reverse(byte):
        return int(format(byte, "08b")[::-1], 2)

    fixture = "fr-pwd-01"  # nine characters: also proves the 8-byte truncation
    derived = VNC_CTL_MOD.vnc_derive_key(fixture)
    raw = fixture.encode("utf-8")[:8].ljust(8, b"\x00")
    assert derived == bytes(reverse(b) for b in raw), \
        "the VNC key must be the zero-padded password, bit-reversed per byte"
    challenge = CHALLENGE
    response = VNC_CTL_MOD.vnc_auth_response(challenge, fixture)
    assert response == (VNC_CTL_MOD.des_encrypt_block(challenge[:8], derived)
                        + VNC_CTL_MOD.des_encrypt_block(challenge[8:], derived)), \
        "the response is both 8-byte halves encrypted with the derived key"


def case6_key_event():
    """key(0xFF0D) sends exactly press and release with the right keysym."""
    with Case() as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.key(0xFF0D)
        finally:
            client.close()
        lane.settle()
        assert lane.server.of_kind("key") == [("key", True, 0xFF0D),
                                              ("key", False, 0xFF0D)], \
            "KeyEvent press then release: %r" % (lane.server.of_kind("key"),)


def case7_type_text():
    """type_text("yes\\n") sends y, e, s, Enter as press/release pairs."""
    with Case() as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.type_text("yes\n")
        finally:
            client.close()
        lane.settle()
        expected = []
        for character in "yes\n":
            keysym = 0xFF0D if character == "\n" else ord(character)
            expected.append(("key", True, keysym))
            expected.append(("key", False, keysym))
        assert lane.server.of_kind("key") == expected, \
            "keysym sequence wrong: %r" % (lane.server.of_kind("key"),)


def case8_pointer_events():
    """click(3, 2) is three PointerEvents (masks 0,1,0); move(5,7) is one."""
    with Case() as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.click(3, 2)
            client.move(5, 7)
        finally:
            client.close()
        lane.settle()
        assert lane.server.of_kind("pointer") == [
            ("pointer", 0, 3, 2), ("pointer", 1, 3, 2), ("pointer", 0, 3, 2),
            ("pointer", 0, 5, 7)], \
            "pointer events wrong: %r" % (lane.server.of_kind("pointer"),)


def case9_connect_refused():
    """A port nobody listens on yields VNCConnectError."""
    probe = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    probe.bind(("127.0.0.1", 0))
    dead_port = probe.getsockname()[1]
    probe.close()
    try:
        VNC_CTL_MOD.VNC("127.0.0.1", dead_port, timeout=3)
    except VNC_CTL_MOD.VNCConnectError:
        pass
    else:
        raise AssertionError("a dead port must raise VNCConnectError")


def case10_wait_change():
    """wait_change: True when the picture changes, False when it does not;
    frame() returns (rgb_bytes, width, height)."""
    with Case(updates=[FRAME_A, FRAME_B]) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            baseline, width, height = client.frame()
            assert (width, height) == (WIDTH, HEIGHT), \
                "frame() returns the frame size"
            assert len(baseline) == WIDTH * HEIGHT * 3, \
                "frame() returns three bytes per pixel"
            changed = client.wait_change(timeout=2, poll=0.15)
            assert changed is True, "a changed frame must return True"
            assert client.frame()[0] != baseline, "the frame really changed"
        finally:
            client.close()
    with Case(updates=[FRAME_A]) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            assert client.wait_change(timeout=0.6, poll=0.2) is False, \
                "an unchanged screen must return False on timeout"
        finally:
            client.close()


def case11_context_manager():
    """`with` closes on exit and close() is idempotent."""
    with Case(updates=[FRAME_A]) as lane:
        with VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5) as client:
            client.frame()
        client.close()  # second close: must be a no-op, not an error
        lane.settle()
        assert lane.server.of_kind("fbreq"), "the frame request was seen"


def case12_protocol_versions_and_interface():
    """3.7/3.3 no-auth handshakes work; the reinstall script's every v.<method>(
    call exists on VNC with the exact signatures; the library never prints."""
    for version in (b"RFB 003.007\n", b"RFB 003.003\n"):
        with Case(version=version, updates=[FRAME_A]) as lane:
            client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
            try:
                client.frame()
            finally:
                client.close()
            lane.settle()
            # v5: two connections (constructor + the frame's fresh connection)
            versions = lane.server.of_kind("version")
            assert len(versions) == 2 and all(v == ("version", version)
                                              for v in versions), \
                "client must answer the server's exact version on every connection"

    with open(REINSTALL, encoding="utf-8") as handle:
        source = handle.read()
    called = sorted(set(re.findall(r"(?<![A-Za-z0-9_])v\.(\w+)\s*\(", source)))
    assert set(called) >= {"capture_png", "key", "type_text", "close"}, \
        "the call-site regex found only %r; expected the four core calls" % called
    for name in called:
        if not callable(getattr(VNC_CTL_MOD.VNC, name, None)):
            raise AssertionError("reinstall calls v.%s() but VNC lacks it" % name)

    def params_of(function):
        signature = inspect.signature(function)
        names = list(signature.parameters)[1:]  # drop self
        defaults = {name: parameter.default
                    for name, parameter in signature.parameters.items()
                    if name != "self"}
        return names, defaults

    names, defaults = params_of(VNC_CTL_MOD.VNC.__init__)
    assert names == ["host", "port", "timeout", "password"], \
        "constructor parameter order: %r" % names
    assert defaults["timeout"] == 15 and defaults["password"] is None, \
        "constructor defaults must be timeout=15, password=None"
    names, defaults = params_of(VNC_CTL_MOD.VNC.key)
    assert names == ["ks", "delay"] and defaults["delay"] == 0.05, "key signature"
    names, defaults = params_of(VNC_CTL_MOD.VNC.type_text)
    assert names == ["text", "delay"] and defaults["delay"] == 0.04, \
        "type_text signature"
    names, _ = params_of(VNC_CTL_MOD.VNC.capture_png)
    assert names == ["path"], "capture_png signature"
    names, _ = params_of(VNC_CTL_MOD.VNC.close)
    assert names == [], "close takes no parameters"
    names, defaults = params_of(VNC_CTL_MOD.VNC.click)
    assert names == ["x", "y", "button"] and defaults["button"] == 1, "click signature"
    names, _ = params_of(VNC_CTL_MOD.VNC.move)
    assert names == ["x", "y"], "move signature"
    names, _ = params_of(VNC_CTL_MOD.VNC.frame)
    assert names == [], "frame takes no parameters"
    names, defaults = params_of(VNC_CTL_MOD.VNC.wait_change)
    assert names == ["timeout", "poll"] and defaults["poll"] == 0.2, \
        "wait_change signature"

    with open(VNC_CTL, encoding="utf-8") as handle:
        vnc_source = handle.read()
    assert not re.search(r"\bprint\s*\(", vnc_source), \
        "the library must not print to stdout"


def case13_pixelformat_skipped_when_target():
    """A server that already reports the target little-endian format gets no
    SetPixelFormat at all; the raw frame still decodes correctly."""
    with Case(init_format=INIT_FORMAT_TARGET, updates=[FRAME_A]) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            got = client.capture_png(lane.shot_path("shot.png"))
            assert got == (WIDTH, HEIGHT), "capture_png returns (width, height)"
            assert_png_pixels(lane.shot_path("shot.png"))
        finally:
            client.close()
        lane.settle()
        assert lane.server.of_kind("pixelformat") == [], \
            "a server already in the target format must not be sent SetPixelFormat"
        assert_no_encodings_logged(lane)


def case14_pixelformat_switches_non32bpp():
    """A server reporting a non-32bpp initial format is not refused: the
    client requests the 32bpp target layout with one SetPixelFormat per
    connection and then decodes the raw frame. v5: two connections
    (constructor + the frame's fresh connection), so two SetPixelFormats."""
    with Case(init_format=INIT_FORMAT_BPP16, updates=[FRAME_A]) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            got = client.capture_png(lane.shot_path("shot.png"))
            assert got == (WIDTH, HEIGHT), "capture_png returns (width, height)"
            assert_png_pixels(lane.shot_path("shot.png"))
        finally:
            client.close()
        lane.settle()
        assert_pixel_format_logged(lane, count=2)
        assert_no_encodings_logged(lane)


def case15_vmware_update_policy():
    """VMware shape, case A: the first frame is pixel-correct; after the
    server changes one region the next capture_png reflects the change
    within 1 s (v5: every frame takes a fresh connection and its whole
    screen, so the refreshed frame shows the current content everywhere);
    a further frame with no change also returns within 1 s."""
    size = 32
    with Case(init_format=INIT_FORMAT_TARGET, width=size, height=size,
              vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            path = lane.shot_path("a-first.png")
            got = client.capture_png(path)
            assert got == (size, size), "capture_png returns (width, height)"
            assert_png_pixels(path, size, size)
            lane.server.change_region(8, 8, 16, 16, lift=1)
            started = time.monotonic()
            got = client.capture_png(path)
            elapsed = time.monotonic() - started
            assert elapsed < 1.0, "the change must arrive within 1 s (%.2f s)" % elapsed
            # the fresh connection's whole screen shows the current content
            # (revision 1) everywhere
            assert_png_pixels(path, size, size, lift=1)
            started = time.monotonic()
            client.frame()
            elapsed = time.monotonic() - started
            assert elapsed < 1.0, "a no-change frame must return within 1 s (%.2f s)" % elapsed
        finally:
            client.close()
        lane.settle()
        assert len(lane.server.of_kind("fbreq")) == 3, \
            "one request per frame call: %d" % len(lane.server.of_kind("fbreq"))
        assert_no_encodings_logged(lane)


def case16_vmware_reconnect_on_drop():
    """VMware shape, case B: the server drops the connection (display-mode
    switch); the next capture_png reconnects once, resyncs (the whole screen
    again on the new connection) and stays pixel-correct; no private
    exception ever escapes a public method."""
    size = 32
    with Case(init_format=INIT_FORMAT_TARGET, width=size, height=size,
              vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            assert client.capture_png(lane.shot_path("b1.png")) == (size, size)
            assert_png_pixels(lane.shot_path("b1.png"), size, size)
            lane.server.change_region(4, 4, 8, 8, lift=1)
            lane.server.drop_connection(reset=True)
            time.sleep(0.3)  # let the reset reach the client
            started = time.monotonic()
            got = client.capture_png(lane.shot_path("b2.png"))
            assert time.monotonic() - started < 5.0, "the reconnect must be quick"
            assert got == (size, size), "capture_png returns (width, height)"
            # the reconnect syncs from scratch, so the pending change arrives
            # with the whole screen (server content revision is now 1)
            assert_png_pixels(lane.shot_path("b2.png"), size, size, lift=1)
        finally:
            client.close()
        lane.settle()
        # v5: constructor + the frame's own fresh connection + the reconnect
        assert lane.server.connections_accepted == 3, \
            "constructor, frame connection and the reconnect: %d" % lane.server.connections_accepted
        assert len(lane.server.of_kind("fbreq")) == 2, \
            "one whole-screen request per connection: %d" % len(lane.server.of_kind("fbreq"))


def case17_key_resend_semantics():
    """VMware shape, case C: a key whose send fails on a broken connection is
    resent exactly once on the reconnect; a key that was sent successfully is
    never resent when a later read discovers the drop."""
    size = 32
    with Case(init_format=INIT_FORMAT_TARGET, width=size, height=size,
              vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.frame()                      # sync on connection 1
            client.key(0xFF0D, delay=0)         # delivered
            deadline = time.monotonic() + 1.0
            while len(lane.server.of_kind("key")) < 2 and time.monotonic() < deadline:
                time.sleep(0.02)
            lane.server.drop_connection(reset=True)
            time.sleep(0.3)  # let the reset reach the client
            client.key(0xFF0D, delay=0)         # send fails: reconnect + resend once
        finally:
            client.close()
        lane.settle()
        assert len(lane.server.of_kind("key")) == 4, \
            "delivered pair plus exactly one resent pair: %d" % len(lane.server.of_kind("key"))
        # v5: constructor + the frame's fresh connection + the key's reconnect
        assert lane.server.connections_accepted == 3, \
            "constructor, frame connection and the key's reconnect: %d" % lane.server.connections_accepted
    # part 2: a successful send is never resent when a later read finds the drop
    with Case(init_format=INIT_FORMAT_TARGET, width=size, height=size,
              vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.frame()
            client.key(0xFF09, delay=0)         # delivered on connection 1
            deadline = time.monotonic() + 1.0
            while len(lane.server.of_kind("key")) < 2 and time.monotonic() < deadline:
                time.sleep(0.02)
            lane.server.change_region(0, 0, 4, 4, lift=1)
            lane.server.drop_connection(reset=False)  # graceful: sends still fit
            client.capture_png(lane.shot_path("c2.png"))  # reconnects, no key resend
            assert_png_pixels(lane.shot_path("c2.png"), size, size, lift=1)
        finally:
            client.close()
        lane.settle()
        assert len(lane.server.of_kind("key")) == 2, \
            "the successful key was never resent: %d" % len(lane.server.of_kind("key"))
        # v5: constructor + the frame's fresh connection + the capture's reconnect
        assert lane.server.connections_accepted == 3, \
            "constructor, frame connection and the capture's reconnect: %d" % lane.server.connections_accepted


def case18_never_full_timeout():
    """VMware shape, case D: the server answers even the first request with
    only a small region and never with the whole screen; frame() must raise
    VNCTimeoutError within the overall time limit instead of hanging."""
    with Case(init_format=INIT_FORMAT_TARGET, width=64, height=64,
              vmware=True, never_full=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=1)
        try:
            started = time.monotonic()
            try:
                client.frame()
            except VNC_CTL_MOD.VNCTimeoutError:
                elapsed = time.monotonic() - started
                assert elapsed < 5.0, \
                    "must fail within the time limit, took %.2f s" % elapsed
            else:
                raise AssertionError("a server that never sends the whole "
                                     "screen must raise VNCTimeoutError")
        finally:
            client.close()


def case19_closed_connection_is_public():
    """The input methods on a closed connection raise the public
    VNCProtocolError: never an attribute error on the missing socket, never a
    private exception. v5: frame()/capture_png() take a fresh connection by
    contract, so after close() they reconnect and succeed instead of raising
    — asserted afterwards."""
    size = 32
    with Case(init_format=INIT_FORMAT_TARGET, width=size, height=size,
              vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        client.capture_png(lane.shot_path("closed.png"))
        client.close()
        calls = [
            ("key", lambda: client.key(0xFF0D, delay=0)),
            ("type_text", lambda: client.type_text("y", delay=0)),
            ("move", lambda: client.move(1, 1)),
            ("click", lambda: client.click(1, 1)),
        ]
        for name, call in calls:
            try:
                call()
            except Exception as error:  # noqa: BLE001 - the point of the case
                assert type(error) is VNC_CTL_MOD.VNCProtocolError, \
                    "%s on a closed connection raised %s (%s)" % (
                        name, type(error).__name__, error)
            else:
                raise AssertionError("%s on a closed connection must raise" % name)
        # frame()/capture_png() are fresh-connection operations: they come
        # back with a whole screen instead of refusing the closed connection
        got = client.frame()
        assert got[1:] == (size, size), "frame() reconnects after close()"
        assert client.capture_png(lane.shot_path("reopened.png")) == (size, size)
        client.close()  # still idempotent


class ScriptedSocket:
    """A socket stand-in feeding a scripted server stream; the N-th send
    fails with the injected error. Deterministic, unlike a real reset."""

    def __init__(self, stream, fail_send_number):
        self.stream = bytearray(stream)
        self.fail_send_number = fail_send_number
        self.sends = 0
        self.sent = []

    def settimeout(self, _timeout):
        pass

    def recv(self, count):
        chunk = bytes(self.stream[:count])
        del self.stream[:count]
        return chunk

    def sendall(self, data):
        self.sends += 1
        self.sent.append(bytes(data))
        if self.sends == self.fail_send_number:
            raise ConnectionResetError("injected reset")

    def close(self):
        pass


def case20_break_after_handshake_is_public():
    """The connection resets exactly when the client sends SetPixelFormat
    after a completed handshake (the server announced a non-target format):
    the constructor raises the public VNCProtocolError, not the private
    connection-level exception. A scripted socket makes it deterministic."""
    server_init = (b"RFB 003.008\n" + b"\x01\x01" + struct.pack(">I", 0)
                   + struct.pack(">HH", WIDTH, HEIGHT) + INIT_FORMAT_BIG_ENDIAN
                   + struct.pack(">I", len(SERVER_NAME)) + SERVER_NAME)
    # client sends: 1 version, 2 security choice, 3 ClientInit, 4 SetPixelFormat
    sock = ScriptedSocket(server_init, fail_send_number=4)
    real_create = VNC_CTL_MOD.socket.create_connection
    VNC_CTL_MOD.socket.create_connection = lambda *_a, **_k: sock
    try:
        try:
            VNC_CTL_MOD.VNC("127.0.0.1", 5900, timeout=5)
        except Exception as error:  # noqa: BLE001 - the point of the case
            assert type(error) is VNC_CTL_MOD.VNCProtocolError, \
                "constructor raised %s (%s)" % (type(error).__name__, error)
        else:
            raise AssertionError("a reset at the SetPixelFormat send must "
                                 "fail the constructor")
    finally:
        VNC_CTL_MOD.socket.create_connection = real_create
    assert sock.sends == 4 and len(sock.sent[3]) == 20, \
        "the fourth send is the 20-byte SetPixelFormat"


def case21_reconnect_handshake_cut_is_public():
    """VMware shape, case E: the connection drops and the reconnect's own
    handshake is cut by the server: the public method raises the public
    VNCProtocolError after exactly one reconnect attempt, never a private
    exception."""
    size = 32
    with Case(init_format=INIT_FORMAT_TARGET, width=size, height=size,
              vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.capture_png(lane.shot_path("e1.png"))
            lane.server.drop_connection(reset=True)
            time.sleep(0.3)  # let the reset reach the client
            lane.server.reset_before_banner = 1
            try:
                client.capture_png(lane.shot_path("e2.png"))
            except Exception as error:  # noqa: BLE001 - the point of the case
                assert type(error) is VNC_CTL_MOD.VNCProtocolError, \
                    "capture_png raised %s (%s)" % (type(error).__name__, error)
            else:
                raise AssertionError("a cut reconnect handshake must fail the call")
        finally:
            client.close()
        lane.settle()
        # v5: constructor + the first frame's fresh connection + the cut reconnect
        assert lane.server.connections_accepted == 3, \
            "constructor, frame connection and the cut reconnect: %d" % lane.server.connections_accepted


def case22_typing_shift_semantics():
    """Typing under the measured console rules: uppercase letters carry an
    explicit Shift hold, the plus sign is the keypad-plus keysym 0xFFAB with
    no Shift around it, a Shift symbol raises ValueError before a single key
    event, and a 108-character mixed string is typed key-exact."""
    # part 1: exact sequence for the measured troublemaker string
    with Case(init_format=INIT_FORMAT_TARGET, vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.type_text("Az09+/=Qq", delay=0)
        finally:
            client.close()
        lane.settle()
        assert lane.server.of_kind("key") == _expected_key_events("Az09+/=Qq"), \
            "key sequence wrong: %r" % (lane.server.of_kind("key"),)
    # part 2: a Shift symbol raises before any key event exists
    with Case(init_format=INIT_FORMAT_TARGET, vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            try:
                client.type_text("a~b", delay=0)
            except ValueError as error:
                assert "Shift" in str(error), "the error must name the Shift problem"
            else:
                raise AssertionError("a Shift symbol must raise ValueError")
            assert lane.server.of_kind("key") == [], \
                "the refused text must not send a single key event"
        finally:
            client.close()
    # part 3: a long mixed string, key-exact, Shift never stuck down
    long_text = "Az09+/=-." * 12  # 108 characters, mixed case/digits/symbols
    with Case(init_format=INIT_FORMAT_TARGET, vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            client.type_text(long_text, delay=0)
        finally:
            client.close()
        lane.settle()
        events = lane.server.of_kind("key")
        assert events == _expected_key_events(long_text), \
            "long-string key sequence wrong (%d events)" % len(events)
        down_shifts = sum(1 for _kind, down, ks in events
                          if down and ks == 0xFFE1)
        up_shifts = sum(1 for _kind, down, ks in events
                        if not down and ks == 0xFFE1)
        assert down_shifts == up_shifts and down_shifts > 0, \
            "every Shift hold must be released (%d down, %d up)" % (down_shifts, up_shifts)
        assert any(down for _kind, down, ks in events if ks == 0xFFAB), \
            "the plus sign goes out as keypad-plus presses"
        assert not any(ks == 0x2B for _kind, _down, ks in events), \
            "the plain plus keysym 0x2B must never be sent"


def case23_frame_needs_fresh_connection():
    """A change the server only shows in a NEW connection's first whole
    screen (the measured unreliability of the increment path): capture_png
    must reflect it, and the server must have accepted exactly one more
    connection for that frame."""
    size = 32
    with Case(init_format=INIT_FORMAT_TARGET, width=size, height=size,
              vmware=True) as lane:
        client = VNC_CTL_MOD.VNC("127.0.0.1", lane.server.port, timeout=5)
        try:
            assert client.capture_png(lane.shot_path("h1.png")) == (size, size)
            assert_png_pixels(lane.shot_path("h1.png"), size, size)
            mid = lane.server.connections_accepted
            lane.server.hide_until_fresh(8, 8, 16, 16, lift=1)
            got = client.capture_png(lane.shot_path("h2.png"))
            assert got == (size, size), "capture_png returns (width, height)"
            assert lane.server.connections_accepted - mid == 1, \
                "the frame took exactly one fresh connection: +%d" % (
                    lane.server.connections_accepted - mid)
            # the fresh connection's whole screen carries the fresh-only region
            with open(lane.shot_path("h2.png"), "rb") as handle:
                ihdr, raw = parse_png(handle.read())
            assert ihdr == (size, size, 8, 2, 0, 0, 0)
            stride = 1 + size * 3
            for y in range(size):
                for x in range(size):
                    base = y * stride + 1 + x * 3
                    inside = 8 <= x < 24 and 8 <= y < 24
                    expected = pixel(x, y, 1 if inside else 0)
                    assert (raw[base], raw[base + 1], raw[base + 2]) == expected, \
                        "pixel (%d,%d) of the fresh whole screen differs" % (x, y)
        finally:
            client.close()
        lane.settle()
        assert_no_encodings_logged(lane)


CASES = [
    (1, "capture_png 无认证握手+空更新+双矩形拼帧+PNG 逐像素+大端重解释", case1_capture_png),    (2, "VNC 认证口令对 → SecurityResult=0", case2_auth_ok),
    (3, "VNC 认证口令错 → VNCAuthError", case3_auth_wrong_password),
    (4, "3.7 认证后断线 → VNCAuthError", case4_auth_close_37),
    (5, "DES 已知答案与按位反转对照", case5_des_known_answer),
    (6, "key(0xFF0D) 按下/抬起两包", case6_key_event),
    (7, 'type_text("yes\\n") 键序', case7_type_text),
    (8, "click 三包与 move 一包", case8_pointer_events),
    (9, "无人监听端口 → VNCConnectError", case9_connect_refused),
    (10, "wait_change 真/假两分支与 frame 形状", case10_wait_change),
    (11, "with 上下文与 close 幂等", case11_context_manager),
    (12, "3.7/3.3 握手、接口覆盖与签名、无 SetEncodings", case12_protocol_versions_and_interface),
    (13, "目标格式已相符 → 不发 SetPixelFormat", case13_pixelformat_skipped_when_target),
    (14, "bpp=16 初始 → 恰一个 SetPixelFormat 切到 32bpp", case14_pixelformat_switches_non32bpp),
    (15, "VMware 更新策略：首帧+变化区域 1s 内+无变化 1s 内", case15_vmware_update_policy),
    (16, "模式切换断线 → 下次截图自动重连重同步", case16_vmware_reconnect_on_drop),
    (17, "按键重发语义：断线重发恰一次；已送达不重发", case17_key_resend_semantics),
    (18, "永不整屏 → 时限内 VNCTimeoutError", case18_never_full_timeout),
    (19, "连接已关闭 → 各公开方法抛公开 VNCProtocolError", case19_closed_connection_is_public),
    (20, "握手刚完、发 SetPixelFormat 时断线 → 构造器抛公开异常", case20_break_after_handshake_is_public),
    (21, "重连时握手被切 → 公开方法抛公开异常、恰一次重连", case21_reconnect_handshake_cut_is_public),
    (22, "打字：大写显式 Shift、+ 走小键盘加号、Shift 符号拒绝且零按键、长串逐键", case22_typing_shift_semantics),
    (23, "取帧走新连接：只在整屏出现的变化必须被截图反映、恰多一条连接", case23_frame_needs_fresh_connection),
]


def main():
    for index, name, function in CASES:
        check(index, name, function)
    sys.stdout.write("SUMMARY: pass=%d fail=%d\n" % (len(PASS), len(FAIL)))
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
