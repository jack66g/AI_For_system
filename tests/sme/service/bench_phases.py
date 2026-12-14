#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""
bench_phases.py - MEM-09 记忆服务（aikd）分相位测量：导入 / 存盘 / 冷读 / 查找

（开发/测试工具链，只用 Python 标准库；出厂件本体仍是 C 的 aikd，本脚本与
bench_phases_shim.c 都不进镜像。）

量什么
------
把四个相位分开量。每个相位记三项：wall（perf_counter）、守护进程 CPU
（/proc/<pid>/stat 的 utime+stime）、峰值 RSS（/proc/<pid>/status 的
VmHWM）。每个规模点重复 --reps 遍（缺省 2），报中位数与最小/最大。

五条序列（--phases 选择，缺省全跑）
  import       纯导入：持久化关、storage.autosave=false，POST /import 逐批
               灌入，全程不落盘。记每批延迟随「批前库内条数」的变化。
  import_ckpt  导入 + 每批检查点：persistence.enabled=true，aik_engine_import
               每批结束整库存盘（engine.c aik_engine_import 尾部）。这是
               上一棒 MEM-08 复现走的路径，也顺带造出下面三条序列要用的
               检查点。
  cold         冷读：在检查点上重启，Popen 到第一个 GET /health 成功。
               页缓存是热的（检查点刚写过），不含冷盘读。
  search       查找：冷读后同一进程里 POST /memories/search（aikd 没有
               /search 路由），--queries 次（缺省 200，另有 --warmup 次不
               计），报 p50 / p95。
  save         存盘：在「每条写都存盘」的检查点上 POST /memories 单条写入。
               基线是同一规模、另一份检查点上的「单条写、不存盘」，存盘
               耗时 = 带检查点的请求延迟中位数 − 基线中位数。每遍
               --save-samples 次。

cold / search / save 需要检查点，所以只要选了它们，脚本都会先按
import_ckpt 的方式把检查点造出来（即使 --phases 没选 import_ckpt）。

为什么要造两种检查点
--------------------
实测从快照重启后，引擎的存盘节奏取自快照内嵌的 persistence.checkpoint_every，
重启时的配置文件改不动它（文件写 1、GET /config 也显示 1，但单条写并不
存盘）。所以 cold / search / 基线用内嵌 100000（永不自动存盘）的检查点，
save 用内嵌 1 的检查点；后者每个规模点多造一份，它的导入数据也计入
import_ckpt。另有一条同源的行为：从拷贝目录重启时 WAL 追加落到源目录
（快照内嵌的 persistence.wal_path）。save 每遍从拷贝目录起，脚本会在起
之前删掉源目录的 wal.jsonl，跑完断言源目录的快照与向量文件没动，并把
WAL 落点记进结果。

存盘 / 冷读的分段
----------------
用 LD_PRELOAD 垫片 bench_phases_shim.c（脚本启动时用 cc 编到工作目录；
--no-shim 关闭，没有 cc 时自动跳过）给 zlib 与落盘调用计时：
  存盘：gzip 压缩（deflate，级别 9）、NPZ 校验和（crc32）、NPZ 写盘
        （write + fsync + rename）、快照写盘（同上）、目录 fsync、WAL、
        旧向量文件清理（unlink）；其余部分（JSON DOM 构建与序列化、NPZ
        内存拼装等垫片看不见的引擎代码）= 存盘耗时 − 以上各项，记作
        「余项」。
  冷读：gzip 解压（inflate）、快照读取（fread）、NPZ 读取（fread）、NPZ
        校验和（crc32）；其余为「余项」。
分段只到这一层；余项内部要靠采样剖析。

合成数据
--------
全部由本脚本按固定种子生成，不读任何机器上的真实记忆数据。第 n 档第 idx
条的文本只由 (n, idx) 决定：长度对数正态（中位 1284 字节，sigma 0.35，
夹在 [600, 4000]），与出厂种子文件的实测分布同族；内容是运维词表的随机
拼接。字段取 text / metadata / tags / importance / source，不带 id（由
aikd 生成）。每档逐条 JSON 的 SHA-256 记在报告里。
查找用短查询（词表随机拼 2-6 个词），不是整条记忆文本。

资源护栏
--------
守护进程 VmRSS 超过 --rss-limit-mib（缺省 4096）即杀掉并把该遍记为失败，
更大的规模点不再跑；工作目录所在文件系统可用空间低于 --min-free-gib
（缺省 15）即整体停止。查找相位另有 50ms 一次的看门狗：实测查找每次
查询的临时内存随库的大小线性增长（约每条 60 KiB），单次请求内部就可能
吃掉数 GiB。--search-max-n 可让超过它的规模点不跑查找（记入「未跑」，
不算失败）。守护进程只绑 127.0.0.1 的临时端口（--port-base 起的区间内
先试绑），数据目录在工作目录里，用完即删（--keep 保留）。
SME_* / AIKD_DATA_DIR / LD_PRELOAD 不传给守护进程。

用法
----
  python3 tests/sme/service/tests/bench_phases.py                       # 1/2/4/8 万，各 2 遍
  python3 tests/sme/service/tests/bench_phases.py --sizes 10000 --reps 1   # 冒烟
  python3 tests/sme/service/tests/bench_phases.py --sizes 150000 --json out.json
  python3 tests/sme/service/tests/bench_phases.py --phases cold,search --sizes 40000,80000

退出码：0 全部成功；1 有任一相位失败、超限或被跳过（结果仍会输出）；
2 参数错误；130 被信号打断。

读法
----
每个相位对规模做 log-log 最小二乘 t = c * N^b，另给相邻倍增档的
t(2N)/t(N)。判定规则写死在脚本里：b <= 1.15 记「线性」，1.15 < b < 1.7 记
「超线性」，b >= 1.7 记「超线性（近平方）」；倍增比 2 对应线性、4 对应
平方。导入序列另对「每批延迟 ~ 批前库内条数」做一次池化线性拟合：斜率
明显大于 0 说明单批成本随库的大小上涨，累计耗时因此是超线性。
"""

import argparse
import hashlib
import http.client
import json
import math
import os
import platform
import random
import shutil
import signal
import socket
import statistics
import struct
import subprocess
import sys
import tempfile
import threading
import time
from datetime import datetime

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_AIKD = os.path.abspath(os.path.join(HERE, "..", "..", "..", "..", "user", "sme", "service", "aikd"))
DEFAULT_STATIC = os.path.abspath(os.path.join(HERE, "..", "..", "..", "..", "user", "sme", "service", "static"))
SHIM_SRC = os.path.join(HERE, "bench_phases_shim.c")
SHIM_MAGIC = 0x4D485339304D454D
SEED = 0x4D454D39			# "MEM9"
TEXT_MEDIAN_BYTES = 1284		# 出厂种子文件实测中位长度
BODY_BYTE_CAP = 6 * 1024 * 1024		# 服务端请求体上限 8 MiB，留余量
PHASES = ("import", "import_ckpt", "cold", "search", "save")
PHASE_DESC = {
    "import": "纯导入（不存盘）",
    "import_ckpt": "导入 + 每批检查点",
    "cold": "冷读（Popen 到 /health）",
    "search": "查找（POST /memories/search）",
    "save": "存盘（单条写触发整库存盘）",
}
LINEAR_MAX = 1.15
QUAD_MIN = 1.7
NO_CKPT_EVERY = 100000			# 配置项上限；单条写永远到不了
KIB = 1024.0
CLK_TCK = os.sysconf("SC_CLK_TCK") or 100

CJK_POOL = [
    "进程调度", "内存压力", "输入输出", "网络接口", "防火墙规则", "系统服务",
    "定时任务", "磁盘分区", "文件系统", "内核模块", "安全策略", "日志审计",
    "资源配额", "命名空间", "沙箱隔离", "证书轮换", "备份恢复", "升级回滚",
    "电源管理", "传感器读数", "启动耗时", "依赖版本", "路由表项", "连接跟踪",
    "地址解析", "带宽限制", "缓存命中", "异常回滚", "会话跟踪", "租约签发",
    "主机名", "时区时钟", "用户账户", "用户组", "登录会话", "主密钥", "仓库源",
    "可用更新", "块设备", "逻辑卷", "磁盘健康", "网卡链路", "域名解析",
    "压力失速", "调频策略", "交换分区", "块层统计", "预读窗口", "单元文件",
    "镜像构建", "出厂校验", "签名验证", "审计跟踪", "配额告警", "快照回滚",
]
ASCII_POOL = [
    "aikctl", "occ", "aikd", "aik-sandbox", "systemd", "networkd", "procfs",
    "sysfs", "netlink", "cgroup", "journal", "quota", "lease", "policy",
    "session", "audit", "snapshot", "checkpoint", "wal", "engine", "region",
    "vector", "hashing", "retrieval", "topk", "recall", "trace", "export",
    "import", "verify", "rollback", "rotate", "mount", "socket", "timer",
    "unit", "nftables", "dpkg", "journalctl", "resolvectl", "lsblk",
]
HEADS = ["本区负责", "何时来本区", "常见同义问法", "本区工具", "相关对象", "注意事项"]


class PhaseError(Exception):
    """某个相位没按预期完成（状态码不对、条数不对、该落盘没落盘……）。"""


class DaemonGone(Exception):
    """守护进程在请求期间消失（被护栏杀掉、崩溃或提前退出）。"""


class RssLimit(Exception):
    """守护进程常驻内存超过护栏。"""


class ResourceLimit(Exception):
    """整机资源不够，整体停止。"""


# ---------------------------------------------------------------------------
# 合成数据
# ---------------------------------------------------------------------------

def seed_of(n, idx, salt=0):
    """64 位种子：salt[63:60] n[59:40] idx[39:8] SEED 低 8 位。"""
    return (((salt & 0xF) << 60) | ((n & 0xFFFFF) << 40) |
            ((idx & 0xFFFFFFFF) << 8) | (SEED & 0xFF))


def make_text(n, idx, salt=0):
    """一条合成记忆正文（UTF-8 字节数对数正态，中位 1284，夹在 [600, 4000]）。"""
    rng = random.Random(seed_of(n, idx, salt))
    target = int(min(4000, max(600, rng.lognormvariate(
        math.log(TEXT_MEDIAN_BYTES), 0.35))))
    out = ["[mem09 n=%d idx=%d] 分相位测量合成记忆" % (n, idx)]
    size = 0
    k = 0
    while size < target:
        words = []
        for _ in range(rng.randint(4, 12)):
            if rng.random() < 0.6:
                words.append(rng.choice(CJK_POOL))
            else:
                words.append(rng.choice(ASCII_POOL))
        line = "%s：%s。" % (HEADS[k % len(HEADS)], "、".join(words))
        out.append(line)
        size += len(("\n" + line).encode("utf-8"))
        k += 1
    return "\n".join(out)


def make_item(n, idx):
    """一条记忆对象（字段取 AddMemoryRequest 里的；不带 id，由 aikd 生成）。"""
    return {"text": make_text(n, idx),
            "metadata": {"kind": "mem09", "n": n, "idx": idx},
            "tags": ["mem09"],
            "importance": 0.6,
            "source": "mem09"}


def iter_item_json(n):
    """逐条产出记忆对象的紧凑 JSON（与分批方式无关）。"""
    for idx in range(n):
        yield json.dumps(make_item(n, idx), ensure_ascii=False,
                         separators=(",", ":")).encode("utf-8")


def iter_bodies(items, rows_cap, byte_cap=BODY_BYTE_CAP):
    """把逐条 JSON（bytes）切成 (批前库内条数, 请求体 bytes, 本批条数)。

    每批最多 rows_cap 条；字节超过 byte_cap 时提前切批。
    """
    parts = []
    size = 2
    rows = 0
    rows_before = 0
    for s in items:
        size += len(s) + 1
        parts.append(s)
        rows += 1
        if rows >= rows_cap or size >= byte_cap:
            yield (rows_before,
                   b'{"memories":[' + b",".join(parts) + b"]}",
                   rows)
            rows_before += rows
            parts = []
            size = 2
            rows = 0
    if parts:
        yield (rows_before,
               b'{"memories":[' + b",".join(parts) + b"]}",
               rows)


def make_query(qi):
    """一条短查询：词表随机拼 2-6 个词。"""
    rng = random.Random(seed_of(0, qi, 5))
    words = []
    for _ in range(rng.randint(2, 6)):
        if rng.random() < 0.6:
            words.append(rng.choice(CJK_POOL))
        else:
            words.append(rng.choice(ASCII_POOL))
    return "%s：%s" % (rng.choice(HEADS), "、".join(words))


def dataset_info(n):
    """一档合成数据的指纹：逐条 JSON 以 LF 连接后的 SHA-256，与正文长度分布。"""
    h = hashlib.sha256()
    lens = []
    total = 0
    for s in iter_item_json(n):
        h.update(s)
        h.update(b"\n")
        total += len(s) + 1
        lens.append(len(json.loads(s.decode("utf-8"))["text"].encode("utf-8")))
    lens.sort()
    return {"rows": n, "sha256": h.hexdigest(), "body_bytes": total,
            "text_bytes_min": lens[0],
            "text_bytes_median": lens[len(lens) // 2],
            "text_bytes_max": lens[-1]}


# ---------------------------------------------------------------------------
# HTTP / 进程小件
# ---------------------------------------------------------------------------

def child_env():
    """不继承会改配置或注入代码的环境变量。"""
    return {k: v for k, v in os.environ.items()
            if not k.startswith("SME_") and k not in ("AIKD_DATA_DIR",
                                                      "LD_PRELOAD")}


def http_post(port, path, body, timeout):
    """一次 POST（每次新连接）。返回 (status, 响应体 bytes)。"""
    conn = http.client.HTTPConnection("127.0.0.1", port, timeout=timeout)
    try:
        conn.putrequest("POST", path)
        conn.putheader("Content-Type", "application/json")
        conn.putheader("Content-Length", str(len(body)))
        conn.putheader("Connection", "close")
        conn.endheaders()
        conn.send(body)
        resp = conn.getresponse()
        raw = resp.read()
        return resp.status, raw
    except (OSError, http.client.HTTPException) as exc:
        raise DaemonGone("%s: %s" % (type(exc).__name__, exc))
    finally:
        conn.close()


def memories_count(port):
    conn = http.client.HTTPConnection("127.0.0.1", port, timeout=60)
    try:
        conn.request("GET", "/health")
        resp = conn.getresponse()
        raw = resp.read()
    except (OSError, http.client.HTTPException) as exc:
        raise DaemonGone("%s: %s" % (type(exc).__name__, exc))
    finally:
        conn.close()
    obj = json.loads(raw.decode("utf-8"))
    if resp.status != 200 or obj.get("status") != "ok":
        raise PhaseError("/health -> %d %r" % (resp.status, raw[:200]))
    return int(obj.get("memories", -1))


def wait_health(port, proc, max_wait_s, t0):
    """轮询到 /health 首次成功。返回 (t_listen, t_health, memories)，单位秒，
    相对 t0。监听未起（connect 被拒）时 2ms 一轮；连上后只发一个请求并等到
    响应头到达（加载期间连接会被内核排进 backlog，不重连）。"""
    deadline = t0 + max_wait_s
    while True:
        if proc.poll() is not None:
            raise DaemonGone("aikd 提前退出 rc=%d" % proc.returncode)
        now = time.perf_counter()
        if now > deadline:
            raise TimeoutError("等待 /health 超过 %ds" % max_wait_s)
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(min(0.2, max(0.01, deadline - now)))
        try:
            s.connect(("127.0.0.1", port))
        except (ConnectionRefusedError, socket.timeout, OSError):
            s.close()
            time.sleep(0.002)
            continue
        t_listen = time.perf_counter()
        s.settimeout(max(1.0, deadline - t_listen))
        try:
            s.sendall(b"GET /health HTTP/1.1\r\nHost: 127.0.0.1\r\n"
                      b"Connection: close\r\n\r\n")
            buf = b""
            t_health = None
            while True:
                chunk = s.recv(65536)
                if not chunk:
                    break
                buf += chunk
                if t_health is None and b"\r\n\r\n" in buf:
                    t_health = time.perf_counter()
        finally:
            s.close()
        if t_health is None or not (buf.startswith(b"HTTP/1.1 200") or
                                    buf.startswith(b"HTTP/1.0 200")):
            raise PhaseError("/health 首答异常：%r" % buf[:200])
        _head, _, body = buf.partition(b"\r\n\r\n")
        try:
            obj = json.loads(body.decode("utf-8"))
        except ValueError:
            raise PhaseError("/health 响应体不是 JSON：%r" % body[:200])
        if obj.get("status") != "ok":
            raise PhaseError("/health status=%r" % obj.get("status"))
        return t_listen - t0, t_health - t0, int(obj.get("memories", -1))


def proc_cpu(pid):
    """(utime, stime)，单位 clock tick。comm 里的 ')' 之后按空白切。"""
    with open("/proc/%d/stat" % pid, "rb") as f:
        data = f.read()
    rest = data[data.rindex(b")") + 1:].split()
    return int(rest[11]), int(rest[12])		# 第 14、15 字段


def cpu_s(c0, c1):
    return (c1[0] + c1[1] - c0[0] - c0[1]) / float(CLK_TCK)


def read_mem(pid):
    out = {}
    try:
        with open("/proc/%d/status" % pid, "r", encoding="ascii",
                  errors="replace") as f:
            for line in f:
                if line.startswith(("VmHWM:", "VmRSS:")):
                    k, v = line.split(":", 1)
                    out[k] = int(v.strip().split()[0])		# kB
    except OSError:
        pass
    return out


def reset_hwm(pid):
    """把 VmHWM 重置到当前 VmRSS（clear_refs 写 5）。无权限时返回 False。"""
    try:
        with open("/proc/%d/clear_refs" % pid, "w") as f:
            f.write("5")
        return True
    except OSError:
        return False


def dir_stat(path):
    """{相对路径: (bytes, ino, mtime_ns)}——只数普通文件。"""
    out = {}
    for root, _dirs, files in os.walk(path):
        for name in files:
            p = os.path.join(root, name)
            if os.path.islink(p) or not os.path.isfile(p):
                continue
            st = os.stat(p)
            out[os.path.relpath(p, path)] = (st.st_size, st.st_ino,
                                             st.st_mtime_ns)
    return out


def ckpt_stat(path):
    """只看检查点相关文件：快照与向量边车（含写盘途中的 .tmp.*）。"""
    return {k: v for k, v in dir_stat(path).items()
            if os.path.basename(k).startswith(("engine.json",
                                               "engine.embeddings."))}


def percentile(sorted_vals, p):
    if not sorted_vals:
        return None
    k = int(math.ceil(p / 100.0 * len(sorted_vals))) - 1
    return sorted_vals[max(0, min(k, len(sorted_vals) - 1))]


def stat_summary(vals):
    vals = [v for v in vals if v is not None]
    if not vals:
        return {"reps": 0, "median": None, "min": None, "max": None}
    return {"reps": len(vals), "median": statistics.median(vals),
            "min": min(vals), "max": max(vals)}


def median_of(vals):
    vals = [v for v in vals if v is not None]
    return statistics.median(vals) if vals else None


def max_of(vals):
    vals = [v for v in vals if v is not None]
    return max(vals) if vals else None


# ---------------------------------------------------------------------------
# LD_PRELOAD 垫片
# ---------------------------------------------------------------------------

class Shim:
    """读 bench_phases_shim.c 的计数器文件（布局见该文件头注）。"""

    def __init__(self, path):
        self.fd = os.open(path, os.O_RDONLY)
        head = os.pread(self.fd, 40, 0)
        if len(head) < 40:
            raise ValueError("shim header short")
        magic, version, n_ops, n_cls, name_len = struct.unpack_from("<5Q", head,
                                                                    0)
        if magic != SHIM_MAGIC or version != 1 or name_len == 0:
            raise ValueError("shim header bad")
        self.cells_off = 40 + (n_ops + n_cls) * name_len
        self.n_ops, self.n_cls, self.name_len = n_ops, n_cls, name_len
        blob = os.pread(self.fd, self.cells_off, 0)
        names = [blob[40 + i * name_len:40 + (i + 1) * name_len]
                 for i in range(n_ops + n_cls)]
        names = [b.split(b"\0")[0].decode("ascii") for b in names]
        self.ops = names[:n_ops]
        self.cls = names[n_ops:]
        self.cells_len = n_ops * n_cls * 24

    def read(self):
        """{(op, cls): (calls, ns, bytes)}（只含非零单元）。"""
        blob = os.pread(self.fd, self.cells_len, self.cells_off)
        out = {}
        for i, op in enumerate(self.ops):
            for j, cls in enumerate(self.cls):
                c, ns, b = struct.unpack_from("<3Q", blob,
                                              (i * self.n_cls + j) * 24)
                if c or ns or b:
                    out[(op, cls)] = (c, ns, b)
        return out

    def close(self):
        os.close(self.fd)


def shim_diff(before, after):
    """{"op.cls": [calls, ns, bytes]}（只含有变化的单元）。"""
    out = {}
    for key in set(before) | set(after):
        c0, n0, b0 = before.get(key, (0, 0, 0))
        c1, n1, b1 = after.get(key, (0, 0, 0))
        if c1 != c0 or n1 != n0 or b1 != b0:
            out["%s.%s" % key] = [c1 - c0, n1 - n0, b1 - b0]
    return out


def shim_ns(cells):
    """{"op.cls": 纳秒}。"""
    return {k: v[1] for k, v in cells.items()} if cells else {}


def ns_sum(ns, prefix=None, suffix=None):
    total = 0
    for k, v in (ns or {}).items():
        if prefix and not k.startswith(prefix):
            continue
        if suffix and not k.endswith(suffix):
            continue
        total += v
    return total


def build_shim(workdir, log):
    """把 bench_phases_shim.c 编到工作目录；没有编译器就返回 None。"""
    out = os.path.join(workdir, "bench_phases_shim.so")
    cc = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if not cc:
        log("没有 C 编译器，跳过分段（--no-shim 同效）")
        return None
    if not os.path.isfile(SHIM_SRC):
        log("找不到垫片源码 %s，跳过分段" % SHIM_SRC)
        return None
    cmd = [cc, "-O2", "-Wall", "-Wextra", "-Werror", "-std=c11", "-fPIC",
           "-shared", "-o", out, SHIM_SRC, "-ldl"]
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       universal_newlines=True)
    if r.returncode != 0:
        log("垫片编译失败，跳过分段：\n%s" % r.stdout.strip())
        return None
    return out


def save_parts(ns):
    """一次检查点写出的垫片分段（秒）。键固定，缺的记 0。"""
    ns = ns or {}
    return {
        "gzip": ns.get("deflate.other", 0) / 1e9,
        "npz_crc": ns.get("crc32.other", 0) / 1e9,
        "npz_io": sum(ns.get(k, 0) for k in ("write.npz", "fsync.npz",
                                              "rename.npz")) / 1e9,
        "snap_io": sum(ns.get(k, 0) for k in ("write.snap", "fsync.snap",
                                               "rename.snap")) / 1e9,
        "dir_fsync": ns.get("fsync.dir", 0) / 1e9,
        "wal": ns_sum(ns, suffix=".wal") / 1e9,
        "unlink_old": ns_sum(ns, prefix="unlink.") / 1e9,
    }


def cold_parts(ns):
    """一次冷读的垫片分段（秒）。"""
    ns = ns or {}
    ungzip = ns.get("inflate.other", 0)
    read_snap = ns_sum(ns, prefix="fread.snap")
    read_npz = ns_sum(ns, prefix="fread.npz")
    npz_crc = ns.get("crc32.other", 0)
    return {
        "ungzip": ungzip / 1e9,
        "read_snap": read_snap / 1e9,
        "read_npz": read_npz / 1e9,
        "npz_crc": npz_crc / 1e9,
        "other_io": (sum(ns.values()) - ungzip - read_snap - read_npz
                     - npz_crc) / 1e9,
    }


SAVE_PARTS = ("gzip", "npz_crc", "npz_io", "snap_io", "dir_fsync", "wal",
              "unlink_old")
COLD_PARTS = ("ungzip", "read_snap", "read_npz", "npz_crc", "other_io")
SAVE_PART_DESC = {
    "gzip": "gzip 压缩（deflate 级别 9）",
    "npz_crc": "NPZ 校验和（crc32）",
    "npz_io": "NPZ 写盘（write+fsync+rename）",
    "snap_io": "快照写盘（write+fsync+rename）",
    "dir_fsync": "目录 fsync",
    "wal": "WAL 追加与截断",
    "unlink_old": "清理旧向量文件",
    "rest": "余项（JSON 构建与序列化、NPZ 内存拼装等）",
}
COLD_PART_DESC = {
    "ungzip": "gzip 解压（inflate）",
    "read_snap": "读快照文件（fread）",
    "read_npz": "读向量文件（fread）",
    "npz_crc": "NPZ 校验和（crc32）",
    "other_io": "其它落盘调用",
    "rest": "余项（JSON 解析、逐条建记忆、查向量行等）",
}


class Watchdog:
    """某个相位进行中每 50ms 看一次守护进程的 VmRSS，超限就杀进程。

    用于单次请求内部就可能吃掉大量内存的相位（查找）：等请求返回再看
    已经太晚。
    """

    def __init__(self, proc, limit_kb):
        self.proc = proc
        self.limit_kb = limit_kb
        self.breached = None
        self.peak_kb = 0
        self.evt = threading.Event()
        self.thread = None

    def start(self):
        self.thread = threading.Thread(target=self.run)
        self.thread.daemon = True
        self.thread.start()

    def run(self):
        while not self.evt.wait(0.05):
            rss = read_mem(self.proc.pid).get("VmRSS")
            if rss is None:
                return
            self.peak_kb = max(self.peak_kb, rss)
            if rss > self.limit_kb:
                self.breached = rss
                try:
                    self.proc.kill()
                except Exception:
                    pass
                return

    def stop(self):
        self.evt.set()
        if self.thread:
            self.thread.join(timeout=2)


# ---------------------------------------------------------------------------
# 守护进程
# ---------------------------------------------------------------------------

class Daemon:
    """一次 aikd 运行：显式配置、回环临时端口、独立数据目录、可选垫片。"""

    def __init__(self, bench, cfg, run_dir, port):
        self.b = bench
        self.port = port
        self.pid = None
        self.rc = None
        self.t_spawn = None
        self.shim = None
        self.proc = None
        env = child_env()
        seq = bench.next_seq()
        counters = None
        if bench.shim_so:
            counters = os.path.join(run_dir, "shim-%d.cnt" % seq)
            env["LD_PRELOAD"] = bench.shim_so
            env["AIK_PHASE_SHIM_OUT"] = counters
            env["AIK_PHASE_SHIM_SNAP"] = "engine.json"
        self.err = open(os.path.join(run_dir, "aikd-%d.stderr" % seq), "wb")
        out = open(os.path.join(run_dir, "aikd-%d.stdout" % seq), "wb")
        argv = [bench.a.aikd, "--config", cfg, "--host", "127.0.0.1",
                "--port", str(port), "--static-dir", bench.a.static_dir]
        self.t_spawn = time.perf_counter()	# 冷读计时的起点
        try:
            self.proc = subprocess.Popen(argv, cwd=run_dir, stdout=out,
                                         stderr=self.err, env=env)
        finally:
            out.close()
        self.pid = self.proc.pid
        bench.procs.add(self)
        if counters:
            deadline = time.monotonic() + 10
            while True:
                try:
                    self.shim = Shim(counters)
                    break
                except (OSError, ValueError):
                    if self.proc.poll() is not None or time.monotonic() > deadline:
                        rc = self.stop()
                        raise PhaseError("垫片计数器文件没有就绪（aikd rc=%r）"
                                         % rc)
                    time.sleep(0.01)

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc, tb):
        self.stop()

    def io(self):
        return self.shim.read() if self.shim else None

    def stop(self):
        if self.proc is None:
            return self.rc
        if self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=10)
            except subprocess.TimeoutExpired:
                self.proc.kill()
                self.proc.wait()
        self.rc = self.proc.returncode
        self.err.close()
        self.b.procs.discard(self)
        self.proc = None
        return self.rc


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------

class Bench:
    def __init__(self, args):
        self.a = args
        self.t_start = time.monotonic()
        self.workdir = args.workdir or tempfile.mkdtemp(
            prefix="aik-bench-phases-", dir=args.tmp_root)
        os.makedirs(self.workdir, mode=0o700, exist_ok=True)
        self.rng_port = random.Random(0x5EED09)
        self.seq_n = 0
        self.procs = set()
        self.stopped = False
        self.halt_larger = False
        self.failed = False
        host = host_info()
        self.res = {
            "meta": {
                "time": datetime.now().isoformat(timespec="seconds"),
                "args": vars(args),
                "platform": platform.platform(),
                "python": sys.version.split()[0],
                "aikd": os.path.abspath(args.aikd),
                "aikd_sha256": sha256_file(args.aikd),
                "host": host,
                "loadavg_start": host.get("loadavg"),
            },
            "data": {}, "sizes": [], "skipped": [], "not_run": [],
            "import": {}, "import_ckpt": {}, "cold": {}, "search": {},
            "save": {}, "fits": {},
        }
        self.log("workdir=%s" % self.workdir)
        self.shim_so = None
        if not args.no_shim:
            self.shim_so = build_shim(self.workdir, self.log)
        self.res["meta"]["shim"] = bool(self.shim_so)
        self.log("垫片：%s" % ("开" if self.shim_so else "关"))

    # ---- 杂项 ----
    def log(self, msg):
        print("[%7.1fs] %s" % (time.monotonic() - self.t_start, msg),
              flush=True)

    def next_seq(self):
        self.seq_n += 1
        return self.seq_n

    def pick_port(self):
        """在 [port_base, port_base+port_span) 里先试绑确认空闲。"""
        for _ in range(1000):
            p = self.a.port_base + self.rng_port.randrange(self.a.port_span)
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            try:
                s.bind(("127.0.0.1", p))
                return p
            except OSError:
                continue
            finally:
                s.close()
        raise RuntimeError("找不到空闲端口（port_base=%d span=%d）"
                           % (self.a.port_base, self.a.port_span))

    def new_dir(self, name):
        path = os.path.join(self.workdir, "%s-%d" % (name, self.next_seq()))
        os.makedirs(path, mode=0o700)
        return path

    def write_config(self, path, storage, autosave, wal, wal_path,
                     checkpoint_every):
        """与 bench_coldstart.py 同一组键：hashing dim 64、json 后端、gzip。"""
        cfg = {
            "embedding": {"provider": "hashing", "dim": 64},
            "storage": {"path": storage, "autosave": autosave,
                        "autosave_interval": 100, "compress": True,
                        "backend": "json"},
            "persistence": {"enabled": wal, "wal_path": wal_path,
                            "checkpoint_every": checkpoint_every,
                            "sync_mode": "fsync"},
            "api": {"host": "127.0.0.1", "auth_token": ""},
        }
        with open(path, "w", encoding="utf-8") as f:
            json.dump(cfg, f, indent=1)

    def check_rss(self, pid, where):
        rss = read_mem(pid).get("VmRSS")
        if rss is not None and rss / KIB > self.a.rss_limit_mib:
            raise RssLimit("%s：VmRSS %.0f MiB 超过 %.0f MiB"
                           % (where, rss / KIB, self.a.rss_limit_mib))

    def check_disk(self, where):
        free_gib = shutil.disk_usage(self.workdir).free / float(1 << 30)
        if free_gib < self.a.min_free_gib:
            raise ResourceLimit("%s：可用空间 %.1f GiB 低于 %.1f GiB"
                                % (where, free_gib, self.a.min_free_gib))
        return free_gib

    # ---- 导入（纯 / 每批检查点） ----
    def run_import(self, n, wal, every=10):
        """every 只在 wal=True 时有意义：写进配置的 persistence.checkpoint_every。
        导入本身每批必存盘，与它无关；它会随快照内嵌，决定这份检查点重启后
        单条写的存盘节奏（见 run_restart 的说明）。"""
        tag = "import_ckpt" if wal else "import"
        run = self.new_dir("%s-%d" % (tag, n))
        data = os.path.join(run, "data")
        os.makedirs(data, mode=0o700)
        cfg = os.path.join(run, "sme.config.json")
        storage = os.path.join(data, "engine.json")
        self.write_config(cfg, storage, True, wal,
                          os.path.join(data, "wal.jsonl") if wal else "",
                          every)
        rows_cap = self.a.ckpt_batch_rows if wal else self.a.batch_rows
        port = self.pick_port()
        out = {"n": n, "data_dir": data, "run_dir": run, "every": every}
        with Daemon(self, cfg, run, port) as d:
            t0 = time.perf_counter()
            _tl, _th, count = wait_health(port, d.proc, 60, t0)
            if count != 0:
                raise PhaseError("%s n=%d：空库启动后 memories=%d" % (tag, n,
                                                                     count))
            batches = []
            cpu_first = cpu_last = None
            io_first = io_last = None
            for rows_before, body, rows in iter_bodies(iter_item_json(n),
                                                       rows_cap):
                io0 = d.io()
                c0 = proc_cpu(d.pid)
                t0 = time.perf_counter()
                status, raw = http_post(port, "/import", body, 3600)
                wall = time.perf_counter() - t0
                c1 = proc_cpu(d.pid)
                io1 = d.io()
                if status != 200:
                    raise PhaseError("%s n=%d：/import 批前 %d 条 -> %d %r"
                                     % (tag, n, rows_before, status, raw[:200]))
                imported = json.loads(raw.decode("utf-8")).get("imported")
                if imported != rows:
                    raise PhaseError("%s n=%d：批前 %d 条，imported=%r != %d"
                                     % (tag, n, rows_before, imported, rows))
                if cpu_first is None:
                    cpu_first, io_first = c0, io0
                cpu_last, io_last = c1, io1
                rec = {"r0": rows_before, "rows": rows, "bytes": len(body),
                       "wall": wall, "cpu": cpu_s(c0, c1),
                       "rss_kb": read_mem(d.pid).get("VmRSS")}
                if io0 is not None:
                    rec["io"] = shim_ns(shim_diff(io0, io1))
                batches.append(rec)
                self.check_rss(d.pid, "%s n=%d 批前 %d 条" % (tag, n, rows_before))
                if wal and len(batches) % 10 == 0:
                    self.log("[%s n=%d] 第 %d 批：批前 %d 条，本批 %.2fs"
                             % (tag, n, len(batches), rows_before, wall))
            count = memories_count(port)
            mem = read_mem(d.pid)
            files = ckpt_stat(data)
            if count != n:
                raise PhaseError("%s n=%d：导入后 memories=%d" % (tag, n, count))
        if files != ckpt_stat(data):
            raise PhaseError("%s n=%d：停进程时检查点文件变了" % (tag, n))
        if d.rc != 0:
            raise PhaseError("%s n=%d：aikd 退出码 %d" % (tag, n, d.rc))
        if wal and not files:
            raise PhaseError("%s n=%d：没写出检查点" % (tag, n))
        if not wal and files:
            raise PhaseError("%s n=%d：纯导入模式不该落盘，却有 %r"
                             % (tag, n, sorted(files)))
        out.update({
            "batches": batches,
            "wall_s": sum(b["wall"] for b in batches),
            "cpu_s": cpu_s(cpu_first, cpu_last),
            "hwm_kb": mem.get("VmHWM"), "rss_end_kb": mem.get("VmRSS"),
            "memories": count,
            "checkpoint": {k: v[0] for k, v in files.items()},
        })
        if io_first is not None:
            out["io"] = shim_ns(shim_diff(io_first, io_last))
        self.log("[%s n=%d] %d 批 %.2fs CPU %.2fs VmHWM %.0f MiB"
                 % (tag, n, len(batches), out["wall_s"], out["cpu_s"],
                    (out["hwm_kb"] or 0) / KIB))
        return out


    # ---- 冷读 + 查找 + 单条写 ----
    def drop_wal(self, data):
        """删掉 data/wal.jsonl（若有）。只用于本脚本自己造的检查点目录。"""
        p = os.path.join(data, "wal.jsonl")
        if os.path.exists(p):
            os.remove(p)

    def run_restart(self, n, src, in_place, with_search, with_add, expect_ckpt):
        """在一份检查点上重启。返回 cold / search / add 三段与落盘去向。

        in_place=True：就在检查点自己的目录里起（只读相位与「不存盘的
        基线」）。in_place=False：先拷一份再起（会存盘的相位），每遍都从
        同一份 N 条的检查点出发。

        生效的存盘节奏来自快照内嵌的 persistence.checkpoint_every，不来自
        重启时的配置文件（实测：文件写 1、GET /config 也显示 1，但单条写
        并不存盘）。所以 src 必须按需要造：expect_ckpt=True 配 every=1 造
        的检查点，False 配 every=NO_CKPT_EVERY 造的。

        实测的另一条行为：从拷贝目录起时，WAL 追加落到源目录（快照内嵌
        的 persistence.wal_path），快照与向量文件则写进拷贝目录。所以拷贝
        运行前先删掉源目录的 wal.jsonl（它不属于这份检查点），运行后断言
        源目录的快照与向量文件没动，并把 WAL 落在哪记进结果。
        """
        tag = "ckpt-on" if expect_ckpt else "ckpt-off"
        every = 1 if expect_ckpt else NO_CKPT_EVERY
        run = self.new_dir("%s-%d" % (tag, n))
        if in_place:
            data = src
        else:
            # 先删源目录的 wal.jsonl 再拷：它是上一遍落在源目录的，不属于
            # 这份检查点，不该被带进拷贝
            self.drop_wal(src)
            data = os.path.join(run, "data")
            shutil.copytree(src, data)
        cfg = os.path.join(run, "sme.config.json")
        self.write_config(cfg, os.path.join(data, "engine.json"), True, True,
                          os.path.join(data, "wal.jsonl"), every)
        port = self.pick_port()
        src_ckpt = ckpt_stat(src)
        out = {"n": n, "data_dir": data, "run_dir": run, "every": every,
               "in_place": in_place}
        k = self.a.save_samples
        with Daemon(self, cfg, run, port) as d:
            t0 = d.t_spawn
            t_listen, t_health, count = wait_health(port, d.proc,
                                                    self.a.max_wait_s, t0)
            c0 = proc_cpu(d.pid)
            mem = read_mem(d.pid)
            out["cold"] = {
                "wall_s": t_health, "listen_s": t_listen, "memories": count,
                "cpu_s": (c0[0] + c0[1]) / float(CLK_TCK),
                "hwm_kb": mem.get("VmHWM"), "rss_kb": mem.get("VmRSS"),
                "io": shim_ns(shim_diff({}, d.io() or {})),
            }
            if count != n:
                raise PhaseError("冷读 n=%d：memories=%d" % (n, count))
            self.log("[cold n=%d] %.3fs CPU %.3fs VmHWM %.0f MiB"
                     % (n, t_health, out["cold"]["cpu_s"],
                        (mem.get("VmHWM") or 0) / KIB))
            if with_search:
                lat = []
                hits = []
                reset_ok = reset_hwm(d.pid)
                c0 = proc_cpu(d.pid)
                wd = Watchdog(d.proc, self.a.rss_limit_mib * KIB)
                wd.start()
                try:
                    for qi in range(self.a.warmup + self.a.queries):
                        body = json.dumps({"text": make_query(qi),
                                           "top_k": self.a.top_k},
                                          ensure_ascii=False).encode("utf-8")
                        t0 = time.perf_counter()
                        status, raw = http_post(port, "/memories/search", body,
                                                600)
                        dt = time.perf_counter() - t0
                        if status != 200:
                            raise PhaseError("search n=%d 第 %d 次 -> %d %r"
                                             % (n, qi, status, raw[:200]))
                        if qi >= self.a.warmup:
                            lat.append(dt)
                            hits.append(int(json.loads(raw.decode("utf-8"))
                                            .get("count", -1)))
                except DaemonGone:
                    if wd.breached:
                        raise RssLimit("search n=%d：VmRSS %.0f MiB 超过 "
                                       "%.0f MiB"
                                       % (n, wd.breached / KIB,
                                          self.a.rss_limit_mib))
                    raise
                finally:
                    wd.stop()
                c1 = proc_cpu(d.pid)
                mem = read_mem(d.pid)
                lat.sort()
                per_query = cpu_s(c0, c1) / max(1, self.a.queries)
                out["search"] = {
                    "queries": len(lat),
                    "p50": percentile(lat, 50), "p95": percentile(lat, 95),
                    "max": lat[-1], "mean": statistics.mean(lat),
                    "wall_s": percentile(lat, 50), "cpu_s": per_query,
                    "cpu_per_query": per_query,
                    "hits_mean": statistics.mean(hits),
                    "hits_zero": sum(1 for h in hits if h == 0),
                    "hwm_kb": mem.get("VmHWM") if reset_ok else None,
                    "rss_kb": mem.get("VmRSS"),
                    "watch_rss_kb": wd.peak_kb,
                }
                self.log("[search n=%d] p50 %.2fms p95 %.2fms CPU/次 %.2fms "
                         "零命中 %d/%d"
                         % (n, out["search"]["p50"] * 1e3,
                            out["search"]["p95"] * 1e3, per_query * 1e3,
                            out["search"]["hits_zero"], len(lat)))
            files_before = ckpt_stat(data)
            if with_add:
                reset_ok = reset_hwm(d.pid)
                lat = []
                ios = []
                c0 = proc_cpu(d.pid)
                prev = files_before
                for i in range(k):
                    body = json.dumps({"text": "mem09 single add %d-%d"
                                       % (n, i)}).encode("utf-8")
                    io0 = d.io()
                    t0 = time.perf_counter()
                    status, raw = http_post(port, "/memories", body, 3600)
                    lat.append(time.perf_counter() - t0)
                    io1 = d.io()
                    if status != 200:
                        raise PhaseError("%s n=%d：POST /memories 第 %d 次 -> "
                                         "%d %r" % (tag, n, i, status, raw[:200]))
                    ios.append(shim_diff(io0, io1) if io0 is not None else None)
                    self.check_rss(d.pid, "%s n=%d 第 %d 次单条写"
                                   % (tag, n, i))
                    cur = ckpt_stat(data)
                    if expect_ckpt and cur == prev:
                        raise PhaseError("%s n=%d：第 %d 次单条写后检查点没变"
                                         % (tag, n, i))
                    if not expect_ckpt and cur != files_before:
                        raise PhaseError("%s n=%d：不存盘的基线却改了检查点"
                                         % (tag, n))
                    prev = cur
                c1 = proc_cpu(d.pid)
                mem = read_mem(d.pid)
                out["add"] = {
                    "lat": lat, "io": ios, "cpu_s": cpu_s(c0, c1),
                    "hwm_kb": mem.get("VmHWM") if reset_ok else None,
                    "rss_kb": mem.get("VmRSS"),
                }
                self.log("[%s n=%d] 单条写 ×%d：中位 %.3fs VmHWM %.0f MiB"
                         % (tag, n, k, statistics.median(lat),
                            (out["add"]["hwm_kb"] or 0) / KIB))
            count = memories_count(port)
            files_after = ckpt_stat(data)
        if ckpt_stat(src) != src_ckpt:
            raise PhaseError("%s n=%d：源检查点的快照/向量文件被改动" % (tag, n))
        if d.rc != 0:
            raise PhaseError("%s n=%d：aikd 退出码 %d" % (tag, n, d.rc))
        want = n + (k if with_add else 0)
        if count != want:
            raise PhaseError("%s n=%d：结束时 memories=%d != %d"
                             % (tag, n, count, want))
        if with_add and expect_ckpt and files_after == files_before:
            raise PhaseError("%s n=%d：带检查点的单条写没改检查点" % (tag, n))
        out["rc"] = d.rc
        # 起之前已删掉源目录的 wal.jsonl，所以它存在即说明这一遍写的是源目录
        out["wal_in_source"] = os.path.exists(os.path.join(src, "wal.jsonl"))
        out["wal_in_copy"] = os.path.exists(os.path.join(data, "wal.jsonl"))
        return out

    def save_rep(self, base, full):
        """存盘一遍：带检查点的单条写 − 不存盘的基线。"""
        b_lat = base["add"]["lat"]
        f_lat = full["add"]["lat"]
        save_s = statistics.median(f_lat) - statistics.median(b_lat)
        rep = {
            "n": base["n"], "save_s": save_s, "wall_s": save_s,
            "base_lat": b_lat, "ckpt_lat": f_lat,
            "cpu_s": (full["add"]["cpu_s"] / len(f_lat)
                      - base["add"]["cpu_s"] / len(b_lat)),
            "hwm_kb": full["add"]["hwm_kb"],
            "rss_kb": full["add"]["rss_kb"],
            "wal_in_source": full["wal_in_source"],
            "wal_in_copy": full["wal_in_copy"],
        }
        if self.shim_so and full["add"]["io"] and full["add"]["io"][0]:
            samples = [save_parts(shim_ns(cells))
                       for cells in full["add"]["io"]]
            rep["parts"] = {key: statistics.median([s[key] for s in samples])
                            for key in SAVE_PARTS}
            rep["parts"]["rest"] = save_s - sum(rep["parts"].values())
            first = full["add"]["io"][0]
            rep["write_bytes"] = {
                "snap": sum(v[2] for k2, v in first.items()
                            if k2.startswith("write.snap")),
                "npz": sum(v[2] for k2, v in first.items()
                           if k2.startswith("write.npz")),
                "wal": sum(v[2] for k2, v in first.items()
                           if k2.startswith("write.") and k2.endswith(".wal")),
            }
        return rep

    # ---- 一个规模点 ----
    def run_size(self, n, phases):
        if self.stopped or self.halt_larger:
            why = "被信号打断" if self.stopped else "此前已 RSS 超限"
            self.res["skipped"].append({"n": n, "why": why})
            self.log("n=%d 跳过（%s）" % (n, why))
            return
        free0 = self.check_disk("n=%d 开始" % n)
        self.log("n=%d 开始；可用盘 %.1f GiB；合成数据指纹计算中…" % (n, free0))
        info = dataset_info(n)
        self.res["data"][str(n)] = info
        self.log("n=%d 数据：sha256 %s… 逐条 JSON 共 %d B；正文 中位/最小/最大 "
                 "%d/%d/%d B"
                 % (n, info["sha256"][:16], info["body_bytes"],
                    info["text_bytes_median"], info["text_bytes_min"],
                    info["text_bytes_max"]))
        want = set(phases)
        dirs = []
        keep = []			# 本档跑完才删的目录
        ckpt_reps = []
        bases = []
        build_y = None
        try:
            if "import" in phases:
                reps = []
                for r in range(self.a.reps):
                    out = self.run_import(n, False)
                    reps.append(out)
                    dirs.append(out["run_dir"])
                self.res["import"][str(n)] = reps
            if want & {"import_ckpt", "cold", "search", "save"}:
                # 一份内嵌 100000 的检查点：cold / search / 基线各遍共用
                out = self.run_import(n, True, NO_CKPT_EVERY)
                ckpt_reps.append(out)
                keep.append(out["run_dir"])
            if want & {"cold", "search", "save"}:
                do_search = "search" in phases
                if "search" in phases and self.a.search_max_n and \
                        n > self.a.search_max_n:
                    do_search = False
                    why = ("查找未跑：N 超过 --search-max-n=%d（实测查找每次"
                           "查询的临时内存随 N 线性增长，约每条 60 KiB）"
                           % self.a.search_max_n)
                    self.res["not_run"].append({"n": n, "why": why})
                    self.log("n=%d %s" % (n, why))
                reps_c, reps_s = [], []
                for r in range(self.a.reps):
                    # 上一遍不存盘的单条写会在检查点目录里留下 WAL 记录；
                    # 每遍都要从 N 条的检查点出发，所以先清掉
                    self.drop_wal(ckpt_reps[0]["data_dir"])
                    base = self.run_restart(n, ckpt_reps[0]["data_dir"],
                                            in_place=True,
                                            with_search=do_search,
                                            with_add="save" in phases,
                                            expect_ckpt=False)
                    bases.append(base)
                    dirs.append(base["run_dir"])
                    if "cold" in phases:
                        reps_c.append(base["cold"])
                    if do_search:
                        reps_s.append(base["search"])
                if reps_c:
                    self.res["cold"][str(n)] = reps_c
                if reps_s:
                    self.res["search"][str(n)] = reps_s
            if "save" in phases:
                # 另一份内嵌 1 的检查点给存盘相位；它的导入数据同样计入
                build_y = self.run_import(n, True, 1)
                keep.append(build_y["run_dir"])
                ckpt_reps.append(build_y)
                reps_v = []
                for r in range(self.a.reps):
                    full = self.run_restart(n, build_y["data_dir"],
                                            in_place=False,
                                            with_search=False, with_add=True,
                                            expect_ckpt=True)
                    dirs.append(full["run_dir"])
                    reps_v.append(self.save_rep(bases[r], full))
                self.res["save"][str(n)] = reps_v
            if "import_ckpt" in phases and ckpt_reps:
                self.res["import_ckpt"][str(n)] = ckpt_reps
            self.res["sizes"].append(n)
        except RssLimit as exc:
            self.failed = True
            self.halt_larger = True
            self.res["skipped"].append({"n": n, "why": "RSS 超限：%s" % exc})
            self.log("n=%d RSS 超限：%s（更大规模点不再跑）" % (n, exc))
        except PhaseError as exc:
            self.failed = True
            self.res["skipped"].append({"n": n, "why": "失败：%s" % exc})
            self.log("n=%d 失败：%s" % (n, exc))
        finally:
            if not self.a.keep:
                for path in dirs + keep:
                    shutil.rmtree(path, ignore_errors=True)

    # ---- 收尾 ----
    def cleanup(self):
        for d in list(self.procs):
            try:
                d.stop()
            except Exception:
                pass
        self.res["meta"]["loadavg_end"] = read_loadavg()
        if self.workdir and os.path.isdir(self.workdir) and not self.a.keep:
            shutil.rmtree(self.workdir, ignore_errors=True)
            self.log("已清理 %s" % self.workdir)


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def read_loadavg():
    try:
        with open("/proc/loadavg") as f:
            return f.read().split()[:3]
    except OSError:
        return None


# ---------------------------------------------------------------------------
# 拟合与报告
# ---------------------------------------------------------------------------

def fit_powerlaw(ns, ts):
    """log-log 最小二乘 t = c * N^b。"""
    pts = [(math.log(n), math.log(t)) for n, t in zip(ns, ts) if n > 0 and t > 0]
    if len(pts) < 2:
        return None
    mx = sum(p[0] for p in pts) / len(pts)
    my = sum(p[1] for p in pts) / len(pts)
    sxx = sum((p[0] - mx) ** 2 for p in pts)
    sxy = sum((p[0] - mx) * (p[1] - my) for p in pts)
    syy = sum((p[1] - my) ** 2 for p in pts)
    if sxx == 0:
        return None
    b = sxy / sxx
    return {"exp": b, "coef": math.exp(my - b * mx),
            "r2": (sxy * sxy) / (sxx * syy) if syy else 1.0}


def verdict(b):
    if b is None:
        return "点数不足"
    if b <= LINEAR_MAX:
        return "线性"
    if b < QUAD_MIN:
        return "超线性"
    return "超线性（近平方）"


def fit_batches(reps, rows_cap):
    """导入的「本批延迟 ~ 批前库内条数」，只取满批（rows == rows_cap）。

    返回 首 / 末 10% 满批的实际延迟中位数（秒，各遍池化）；满批的批前
    条数有两种以上时再给最小二乘的 截距（秒）与 斜率（微秒 / 库内每多
    1 条），否则这两项为 None。
    """
    xs, ys, head, tail = [], [], [], []
    for rep in reps:
        full = [b for b in rep["batches"] if b["rows"] == rows_cap]
        if not full:
            continue
        lo = max(1, len(full) // 10)
        head.extend(b["wall"] for b in full[:lo])
        tail.extend(b["wall"] for b in full[-lo:])
        xs.extend(b["r0"] for b in full)
        ys.extend(b["wall"] for b in full)
    if not xs:
        return None
    out = {"head_median": statistics.median(head),
           "tail_median": statistics.median(tail),
           "intercept_s": None, "slope_us_per_row": None}
    if len(set(xs)) >= 2:
        mx = sum(xs) / float(len(xs))
        my = sum(ys) / float(len(ys))
        sxx = sum((x - mx) ** 2 for x in xs)
        sxy = sum((x - mx) * (y - my) for x, y in zip(xs, ys))
        if sxx > 0:
            slope = sxy / sxx
            out["intercept_s"] = my - slope * mx
            out["slope_us_per_row"] = slope * 1e6
    return out


def fmt_s(v):
    return "-" if v is None else "%.3f s" % v


def fmt_ms(v):
    return "-" if v is None else "%.2f ms" % (v * 1e3)


def fmt_mib(kb):
    return "-" if kb is None else "%.0f MiB" % (kb / KIB)


def fmt_n(n):
    if n is None:
        return "（全部规模点）"
    return "{:,}".format(n)


def host_info():
    info = {}
    try:
        u = os.uname()
        info["uname"] = "%s %s %s" % (u.sysname, u.release, u.machine)
        info["nproc"] = os.cpu_count()
        with open("/proc/meminfo") as f:
            for line in f:
                if line.startswith("MemTotal"):
                    info["mem_total_kb"] = int(line.split()[1])
                    break
        with open("/proc/loadavg") as f:
            info["loadavg"] = f.read().split()[:3]
        with open("/proc/cpuinfo") as f:
            for line in f:
                if line.startswith("model name"):
                    info["cpu"] = line.split(":", 1)[1].strip()
                    break
    except (OSError, ValueError, IndexError):
        pass
    return info


def phase_table(res, ph):
    return res[ph]


def phase_values(ph, reps):
    """一遍的代表值列表（wall_s 与 cpu_s）。"""
    if ph == "search":
        return [r["p50"] for r in reps], [r["cpu_per_query"] for r in reps]
    if ph == "save":
        return [r["save_s"] for r in reps], [r["cpu_s"] for r in reps]
    return [r["wall_s"] for r in reps], [r["cpu_s"] for r in reps]


def strip_paths(obj):
    """落盘 JSON 前去掉临时目录的绝对路径。"""
    if isinstance(obj, dict):
        return {k: strip_paths(v) for k, v in obj.items()
                if k not in ("run_dir", "data_dir")}
    if isinstance(obj, list):
        return [strip_paths(v) for v in obj]
    return obj


def render_report(res, phases):
    a = res["meta"]["args"]
    host = res["meta"].get("host", {})
    L = ["", "# MEM-09 分相位测量报告", ""]
    L.append("- 时间 %s；aikd sha256 %s" % (res["meta"]["time"],
                                          res["meta"].get("aikd_sha256", "?")))
    L.append("- 机器 %s；%s 核；内存 %s KiB；%s"
             % (host.get("uname", "?"), host.get("nproc", "?"),
                host.get("mem_total_kb", "?"), host.get("cpu", "?")))
    L.append("- loadavg 起 %s / 止 %s" % (res["meta"].get("loadavg_start"),
                                          res["meta"].get("loadavg_end")))
    L.append("- 配置：hashing 嵌入 dim 64、json 后端、快照 gzip（级别 9）；"
             "区域演化等其余键取内置默认值")
    L.append("- 每档 %d 遍；纯导入每批 ≤%d 条；导入+检查点每批 ≤%d 条；"
             "查找 %d 次（另预热 %d 次）；存盘每遍 %d 次；垫片%s"
             % (a["reps"], a["batch_rows"], a["ckpt_batch_rows"], a["queries"],
                a["warmup"], a["save_samples"],
                "开" if res["meta"].get("shim") else "关"))

    if res["data"]:
        L.append("")
        L.append("## 合成数据（逐条 JSON 以 LF 连接后的 SHA-256）")
        L.append("")
        L.append("| N | JSON 字节 | 正文中位/最小/最大 B | sha256 |")
        L.append("|---:|---:|---:|---|")
        for k in sorted(res["data"], key=int):
            d = res["data"][k]
            L.append("| %s | %s | %d/%d/%d | %s |"
                     % (fmt_n(int(k)), "{:,}".format(d["body_bytes"]),
                        d["text_bytes_median"], d["text_bytes_min"],
                        d["text_bytes_max"], d["sha256"]))

    L.append("")
    L.append("## 各相位（wall 为客户端侧墙钟；CPU 为守护进程 user+sys；"
             "峰值 RSS 取 VmHWM）")
    for ph in phases:
        table = phase_table(res, ph)
        if not table:
            continue
        L.append("")
        L.append("### %s：%s" % (ph, PHASE_DESC[ph]))
        L.append("")
        if ph == "search":
            L.append("| N | p50 中位 (最小–最大) | p95 中位 | 最大 | CPU/次 中位 "
                     "| 峰值 RSS | 遍数 |")
            L.append("|---:|---:|---:|---:|---:|---:|---:|")
            for k in sorted(table, key=int):
                reps = table[k]
                p50 = [r["p50"] for r in reps]
                L.append("| %s | %s (%s–%s) | %s | %s | %s | %s | %d |"
                         % (fmt_n(int(k)), fmt_ms(median_of(p50)),
                            fmt_ms(min(p50)), fmt_ms(max(p50)),
                            fmt_ms(median_of([r["p95"] for r in reps])),
                            fmt_ms(max_of([r["max"] for r in reps])),
                            fmt_ms(median_of([r["cpu_per_query"] for r in reps])),
                            fmt_mib(max_of([r["hwm_kb"] for r in reps])),
                            len(reps)))
        else:
            L.append("| N | wall 中位 (最小–最大) | CPU 中位 | 峰值 RSS | 遍数 |")
            L.append("|---:|---:|---:|---:|---:|")
            for k in sorted(table, key=int):
                reps = table[k]
                walls, cpus = phase_values(ph, reps)
                rss = [r.get("hwm_kb") for r in reps]
                L.append("| %s | %s (%s–%s) | %s | %s | %d |"
                         % (fmt_n(int(k)), fmt_s(median_of(walls)),
                            fmt_s(min(walls)), fmt_s(max(walls)),
                            fmt_s(median_of(cpus)),
                            fmt_mib(max_of(rss)) if all(r is not None
                                                        for r in rss) else "-",
                            len(reps)))

    L.append("")
    L.append("## 规模拟合（log-log 最小二乘 t = c·N^b）")
    L.append("")
    L.append("判定：b ≤ %.2f 线性；%.2f < b < %.2f 超线性；b ≥ %.2f 超线性"
             "（近平方）。" % (LINEAR_MAX, LINEAR_MAX, QUAD_MIN, QUAD_MIN))
    for ph in phases:
        table = phase_table(res, ph)
        ns, ts = [], []
        for k in sorted(table, key=int):
            walls, _cpus = phase_values(ph, table[k])
            m = median_of(walls)
            if m is not None and m > 0:
                ns.append(int(k))
                ts.append(m)
        fit = fit_powerlaw(ns, ts)
        if not fit:
            continue
        ratios = ["%.0f→%.0f 万 ×%.2f" % (ns[i] / 1e4, ns[i + 1] / 1e4,
                                         ts[i + 1] / ts[i])
                  for i in range(len(ns) - 1) if ns[i + 1] == 2 * ns[i]]
        res["fits"][ph] = {"sizes": ns, "medians": ts, "exp": fit["exp"],
                           "r2": fit["r2"], "verdict": verdict(fit["exp"])}
        L.append("")
        L.append("- **%s**：b = %.2f（r² = %.3f）→ **%s**%s"
                 % (ph, fit["exp"], fit["r2"], verdict(fit["exp"]),
                    "；倍增比 " + "，".join(ratios) if ratios else ""))

    L.append("")
    L.append("## 导入：每批延迟随「批前库内条数」")
    L.append("")
    L.append("拟合只取满批、各遍池化：本批延迟 ≈ 截距 + 斜率 × 批前库内条数。"
             "斜率明显大于 0 即单批成本随库的大小上涨。")
    for ph in ("import", "import_ckpt"):
        table = phase_table(res, ph)
        if not table:
            continue
        rows_cap = a["ckpt_batch_rows"] if ph == "import_ckpt" else a["batch_rows"]
        L.append("")
        L.append("%s（每批 ≤%d 条）" % (PHASE_DESC[ph], rows_cap))
        L.append("")
        L.append("| N | 批数 | 首 10% 批中位 | 末 10% 批中位 | 末/首 | 截距 | "
                 "斜率（µs / 条） |")
        L.append("|---:|---:|---:|---:|---:|---:|---:|")
        for k in sorted(table, key=int):
            reps = table[k]
            fb = fit_batches(reps, rows_cap)
            if not fb:
                continue
            L.append("| %s | %d | %s | %s | ×%.2f | %s | %s |"
                     % (fmt_n(int(k)), len(reps[0]["batches"]),
                        fmt_s(fb["head_median"]), fmt_s(fb["tail_median"]),
                        fb["tail_median"] / fb["head_median"],
                        fmt_s(fb["intercept_s"]),
                        "-" if fb["slope_us_per_row"] is None
                        else "%.1f" % fb["slope_us_per_row"]))

    if res["save"]:
        L.append("")
        L.append("## 存盘分段（一遍检查点写出；各遍中位数）")
        L.append("")
        L.append("| N | 存盘耗时 | gzip | NPZ 校验和 | NPZ 写盘 | 快照写盘 | "
                 "目录 fsync | WAL | 清理旧向量 | 余项 | 快照 B | NPZ B |")
        L.append("|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|"
                 "---:|---:|")
        for k in sorted(res["save"], key=int):
            reps = res["save"][k]
            have = [r for r in reps if "parts" in r]
            if not have:
                continue
            med = {key: median_of([r["parts"][key] for r in have])
                   for key in SAVE_PARTS + ("rest",)}
            wb = have[0]["write_bytes"]
            L.append("| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s | %s |"
                     % (fmt_n(int(k)), fmt_s(median_of([r["save_s"] for r in reps])),
                        fmt_s(med["gzip"]), fmt_s(med["npz_crc"]),
                        fmt_s(med["npz_io"]), fmt_s(med["snap_io"]),
                        fmt_s(med["dir_fsync"]), fmt_s(med["wal"]),
                        fmt_s(med["unlink_old"]), fmt_s(med["rest"]),
                        "{:,}".format(wb["snap"]), "{:,}".format(wb["npz"])))
        L.append("")
        L.append("分段含义：" + "；".join("%s=%s" % (k, SAVE_PART_DESC[k])
                                        for k in SAVE_PARTS + ("rest",)))
        in_src = sum(1 for k in res["save"] for r in res["save"][k]
                     if r.get("wal_in_source"))
        in_copy = sum(1 for k in res["save"] for r in res["save"][k]
                      if r.get("wal_in_copy"))
        total = sum(len(res["save"][k]) for k in res["save"])
        L.append("")
        L.append("WAL 落点（各规模点各遍合计 %d 遍；存盘相位从检查点的拷贝目录"
                 "启动）：落在源目录 %d 遍，落在拷贝目录 %d 遍。"
                 % (total, in_src, in_copy))

    if res["cold"] and res["meta"].get("shim"):
        L.append("")
        L.append("## 冷读分段（各遍中位数）")
        L.append("")
        L.append("| N | 冷读耗时 | 解压 | 读快照 | 读向量 | NPZ 校验和 | "
                 "其它落盘 | 余项 |")
        L.append("|---:|---:|---:|---:|---:|---:|---:|---:|")
        for k in sorted(res["cold"], key=int):
            reps = res["cold"][k]
            parts = []
            for r in reps:
                p = cold_parts(r["io"])
                p["rest"] = r["wall_s"] - sum(p.values())
                parts.append(p)
            med = {key: median_of([p[key] for p in parts])
                   for key in COLD_PARTS + ("rest",)}
            L.append("| %s | %s | %s | %s | %s | %s | %s | %s |"
                     % (fmt_n(int(k)), fmt_s(median_of([r["wall_s"] for r in reps])),
                        fmt_s(med["ungzip"]), fmt_s(med["read_snap"]),
                        fmt_s(med["read_npz"]), fmt_s(med["npz_crc"]),
                        fmt_s(med["other_io"]), fmt_s(med["rest"])))
        L.append("")
        L.append("分段含义：" + "；".join("%s=%s" % (k, COLD_PART_DESC[k])
                                        for k in COLD_PARTS + ("rest",)))

    if "100000" in res["cold"]:
        m = median_of([r["wall_s"] for r in res["cold"]["100000"]])
        L.append("")
        L.append("## 任务书目标「10 万条内加载 <5 秒」")
        L.append("")
        L.append("N=100,000 冷读中位 %s → **%s**"
                 % (fmt_s(m), "达到" if m < 5 else "未达到"))

    if res["not_run"]:
        L.append("")
        L.append("## 主动未跑（不算失败）")
        L.append("")
        for s in res["not_run"]:
            L.append("- n=%s：%s" % (fmt_n(s.get("n")), s["why"]))
    if res["skipped"]:
        L.append("")
        L.append("## 失败 / 跳过")
        L.append("")
        for s in res["skipped"]:
            L.append("- n=%s：%s" % (fmt_n(s.get("n")), s["why"]))
    L.append("")
    return "\n".join(L)


# ---------------------------------------------------------------------------
# 入口
# ---------------------------------------------------------------------------

def parse_sizes(text):
    out = []
    for part in text.split(","):
        part = part.strip()
        if not part:
            continue
        v = int(part)
        if v <= 0:
            raise ValueError
        out.append(v)
    if not out:
        raise ValueError
    return sorted(set(out))


def parse_phases(text):
    out = []
    for part in text.split(","):
        part = part.strip()
        if not part:
            continue
        if part not in PHASES:
            return None
        if part not in out:
            out.append(part)
    return out or None


def main(argv=None):
    ap = argparse.ArgumentParser(
        description="MEM-09 记忆服务（aikd）分相位测量")
    ap.add_argument("--aikd", default=DEFAULT_AIKD, help="aikd 二进制")
    ap.add_argument("--static-dir", default=DEFAULT_STATIC,
                    help="aikd 的出厂静态件目录")
    ap.add_argument("--sizes", default="10000,20000,40000,80000",
                    help="规模点，逗号分隔（条数）")
    ap.add_argument("--reps", type=int, default=2, help="每个规模点重复几遍")
    ap.add_argument("--phases", default=",".join(PHASES),
                    help="逗号分隔：%s" % ",".join(PHASES))
    ap.add_argument("--batch-rows", type=int, default=500,
                    help="纯导入每批条数上限")
    ap.add_argument("--ckpt-batch-rows", type=int, default=2500,
                    help="导入+检查点每批条数上限")
    ap.add_argument("--queries", type=int, default=200,
                    help="每个规模点的查找次数")
    ap.add_argument("--warmup", type=int, default=5, help="查找预热次数（不计）")
    ap.add_argument("--save-samples", type=int, default=5,
                    help="存盘每遍采样次数")
    ap.add_argument("--top-k", type=int, default=10, help="查找的 top_k")
    ap.add_argument("--workdir", default="",
                    help="工作目录（缺省在 --tmp-root 下自建）")
    ap.add_argument("--tmp-root", default="/tmp",
                    help="自建工作目录的父目录")
    ap.add_argument("--keep", action="store_true", help="保留工作目录")
    ap.add_argument("--json", default="", help="结果 JSON 落盘路径")
    ap.add_argument("--no-shim", action="store_true",
                    help="不用 LD_PRELOAD 垫片（不做分段）")
    ap.add_argument("--search-max-n", type=int, default=0,
                    help="超过此条数的规模点不跑查找（0=不设上限）")
    ap.add_argument("--rss-limit-mib", type=float, default=4096,
                    help="守护进程 VmRSS 护栏（MiB）")
    ap.add_argument("--min-free-gib", type=float, default=15,
                    help="工作目录所在盘的可用空间护栏（GiB）")
    ap.add_argument("--port-base", type=int, default=21000,
                    help="回环端口区间起点")
    ap.add_argument("--port-span", type=int, default=900,
                    help="回环端口区间长度")
    ap.add_argument("--max-wait-s", type=float, default=3600,
                    help="等 /health 的上限（秒）")
    args = ap.parse_args(argv)

    try:
        sizes = parse_sizes(args.sizes)
    except ValueError:
        print("--sizes 非法", file=sys.stderr)
        return 2
    phases = parse_phases(args.phases)
    if not phases:
        print("--phases 非法，可选：%s" % ",".join(PHASES), file=sys.stderr)
        return 2
    if not os.path.isfile(args.aikd):
        print("找不到 aikd：%s（先在 user/sme/service 下 make）" % args.aikd,
              file=sys.stderr)
        return 2
    if (args.reps < 1 or args.batch_rows < 1
            or args.ckpt_batch_rows < 1 or args.queries < 1
            or args.save_samples < 1 or args.top_k < 1):
        print("--reps / --batch-rows / --queries / --save-samples 必须 >= 1",
              file=sys.stderr)
        return 2

    bench = Bench(args)

    def on_signal(signum, frame):
        bench.stopped = True
        for d in list(bench.procs):
            try:
                d.proc.terminate()
            except Exception:
                pass

    signal.signal(signal.SIGINT, on_signal)
    signal.signal(signal.SIGTERM, on_signal)

    rc = 0
    try:
        for n in sizes:
            if bench.stopped:
                break
            bench.run_size(n, phases)
        if bench.stopped:
            rc = 130
            bench.res["skipped"].append({"n": None, "why": "被信号打断"})
        elif bench.failed or bench.res["skipped"]:
            rc = 1
    except ResourceLimit as exc:
        rc = 1
        bench.res["skipped"].append({"n": None, "why": "资源不足：%s" % exc})
        bench.log("整体停止：%s" % exc)
    except (DaemonGone, PhaseError, TimeoutError, OSError) as exc:
        rc = 1
        bench.res["skipped"].append(
            {"n": None, "why": "异常中止：%s: %s" % (type(exc).__name__, exc)})
        bench.log("异常中止：%s: %s" % (type(exc).__name__, exc))
    finally:
        bench.cleanup()
    # 先落 JSON 再渲染报告：报告函数出错时原始结果不丢
    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump(strip_paths(bench.res), f, ensure_ascii=False, indent=1)
    print(render_report(bench.res, phases))
    return rc


if __name__ == "__main__":
    sys.exit(main())
