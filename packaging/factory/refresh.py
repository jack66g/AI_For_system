#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""W17N: rootfs 刷新（现役打版脚本；sudo 于 L1）。

版本号与发布说明是单点：build/VERSION、build/RELEASE-NOTES.txt。
旧版本串从出厂树 motd 现读。离线重建根树首次打版使用仓内模板。

本版收编清单（HEAD=c97bc3f+，P-2 全量随车）：
  P-2 Phase A: aikctl user 族（add/del/list/passwd+from-gate+回滚器）+
        aik-console v9 降权链；v10（P-60）= setpriv 前 root 预建
        per-user 回退工作区 /var/ai/work/<name>
  P-2 Phase A/C: occ 重编——gate 多条目双框+/su=root 门+models.d 三层
        读取链+exit-marker per-uid+sandbox deny /home+回退 per-user
  P-2 Phase B: aikctl policy/session/quota/audit 四件+policy.conf
        [user:名] 注释示例段（factory 树）
  P-2 Phase C + D-3①: SENSE 双面出厂 soft——aistreamd.conf
        SENSE_REDACT=soft（产生侧，435ad37）+出厂 model.toml [api]
        sense_redact="soft"（暴露侧，646fb31；w17n 从 aik-reset
        heredoc 单源抽取写 /root/.aikernel/model.toml——build-rootfs
        同款出厂链路复建，[ui] 单源纪律沿承）
  P-60 预建三目录: /etc/aikernel/models.d（系统层空目录）+
        /var/log/aik-console（0750）+/var/ai/work（0755）
  P-27: aik-pqdump 新入厂（/usr/local/bin）
  ENG-14（11-25）: 二进制/脚本重装面改为清单驱动——单一清单在
        packaging/factory/factory_manifest.py；本脚本只装 installer=="refresh" 的件，
        每件装后断言 md5 == 后处理后的仓内件（strip 只在临时副本上做，
        不改仓内产物）。--check 为零写入核对模式；无安装器的件在
        ISO-SNAPSHOT 里逐件记 NO_RECIPE + 出厂 md5。
内核 B6 升级 6.18.66（B1 后 bzImage 939943c4…；softdog.ko 同树 0bb563a6…）。"""
import hashlib
import os
import re
import shutil
import subprocess
import sys

BUILD_HOME = os.environ.get("AIK_BUILD_HOME") or os.path.expanduser("~")
ROOT = os.environ.get("AIK_FACTORY_ROOT") or os.path.join(BUILD_HOME, "w7i-rootfs")

# ENG-14：清单/审计模块与刷新脚本同目录（build/）。
_BUILD_DIR = os.path.dirname(os.path.abspath(__file__))
REPO = os.environ.get("AIK_REPO") or os.path.abspath(os.path.join(_BUILD_DIR, "../.."))
if _BUILD_DIR not in sys.path:
    sys.path.insert(0, _BUILD_DIR)
import factory_manifest as FM  # noqa: E402
from release_history import update_history  # noqa: E402

# --check：零写入，按清单核对出厂树与仓内件；DRIFT/MISSING 退出非零。
if "--check" in sys.argv[1:]:
    sys.exit(FM.run_audit(ROOT, REPO, rev=FM.snapshot_ref(ROOT)))
_unknown = [a for a in sys.argv[1:] if a != "--check"]
if _unknown:
    sys.stderr.write("usage: %s [--check]\n" % os.path.basename(__file__))
    sys.exit(2)
CFG = os.environ.get("AIK_GRUB_CONFIG") or os.path.join(REPO, "packaging/iso/grub.cfg")
K2 = os.environ.get("AIK_KERNEL_BUILD") or os.path.join(BUILD_HOME, "linux-k2")
KREL = "6.18.66"
SOFTDOG_REL = "/lib/modules/%s/kernel/drivers/watchdog/softdog.ko" % KREL
KERNEL_MANIFEST = os.environ.get("AIK_KERNEL_SHA256SUMS", "")
KERNEL_ORIGIN = "manifest" if KERNEL_MANIFEST else "B6"
VERSION_FILE = os.environ.get("AIK_VERSION_FILE") or os.path.join(REPO, "build/VERSION")
NEW = open(VERSION_FILE, encoding="utf-8").read().strip()
RELEASE_NOTES = open(REPO + "/build/RELEASE-NOTES.txt",
                     encoding="utf-8").read().strip()
_motd_path = ROOT + "/etc/motd"
_motd_source = (_motd_path if os.path.lexists(_motd_path)
                else REPO + "/factory/etc/motd")
with open(_motd_source, encoding="utf-8") as fh:
    _motd = fh.read()
_m = re.search(r"0\.1\.0-alpha\.[0-9]+(?:\.[0-9]+)*", _motd)
# B5：motd 改为模板（@VERSION@ 占位，版本单源=build/VERSION）；
# 写死版本串的旧 seed 继续兼容，避免旧出厂树直接打版失败。
assert _m or "@VERSION@" in _motd, "factory tree /etc/motd carries no version marker"
OLD = _m.group(0) if _m else None
assert re.fullmatch(r"0\.1\.0-alpha\.[0-9]+(?:\.[0-9]+)*", NEW), NEW
print("release: %s -> %s" % (OLD or "@VERSION@", NEW))
PROV_PUBKEY = os.environ.get("AIK_PROVISION_PUBKEY") or ""


def md5(p):
    h = hashlib.md5()
    with open(p, "rb") as f:
        for c in iter(lambda: f.read(1 << 20), b""):
            h.update(c)
    return h.hexdigest()


def install_file(rel, src, mode):
    dst = ROOT + rel
    if os.path.lexists(dst):
        os.unlink(dst)
    shutil.copyfile(src, dst)
    os.chmod(dst, mode)
    os.chown(dst, 0, 0)
    print("install %s md5=%s" % (rel, md5(dst)))


def install_link(rel, target):
    dst = ROOT + rel
    if os.path.lexists(dst):
        os.unlink(dst)
    os.symlink(target, dst)
    os.lchown(dst, 0, 0)
    print("link %s -> %s" % (rel, target))


def ensure_dir(rel, mode):
    dst = ROOT + rel
    os.makedirs(dst, exist_ok=True)
    os.chmod(dst, mode)
    os.chown(dst, 0, 0)
    print("dir %s mode=%o" % (rel, mode))


F = REPO + "/factory"

# -1) 出厂树卫生前置门（ENG-01；与 build_iso 的 tar 卫生断言双保险）
_homes = sorted(set(os.listdir(ROOT + "/home")) - {"aiuser"})
assert not _homes, "factory tree has stray home dirs: %s" % _homes
for _rel in ("opt/w7s", "usr/local/bin/aik-console.pre-v3",
             "opt/aikdesktop/aik-desktop.service", "root/.occ",
             "root/.aikernel/history"):
    assert not os.path.lexists(ROOT + "/" + _rel), \
        "factory tree stray file: " + _rel
print("factory tree hygiene: ok")

# 0) P-33 前置门：#82 树一致性
bz = K2 + "/arch/x86/boot/bzImage"
ko = K2 + "/drivers/watchdog/softdog.ko"
subprocess.run(["bash", REPO + "/packaging/iso/verify_kernel_inputs.sh", K2, KERNEL_MANIFEST],
               check=True)
BZ_MD5, SOFTDOG_MD5 = md5(bz), md5(ko)
print("P33 gate: validated Linux 6.18.66 image and watchdog")
if KERNEL_MANIFEST:
    module_root = "/lib/modules/" + KREL
    install_file(SOFTDOG_REL, ko, 0o644)
    for index in ("modules.builtin", "modules.builtin.modinfo"):
        install_file(module_root + "/" + index, os.path.join(K2, index), 0o644)
    subprocess.run(["depmod", "-b", ROOT, KREL], check=True)

# 1) ENG-14：清单驱动的二进制/脚本重装面（P-32：conf 键与二进制同刷）
#    单一清单=packaging/factory/factory_manifest.py；这里只装 installer=="refresh" 的件。
#    每件装后立刻断言 md5 == 后处理后的仓内件；strip 只在临时副本上做，
#    绝不改仓内产物（旧 build-rootfs.sh 的就地 strip 不再沿用）。
# 席位界面字体的落点目录：install_file 不建父目录，出厂基础镜像只有
# truetype/wqy 一棵字体树，没有 opentype/noto。
ensure_dir("/usr/share/fonts/opentype/noto", 0o755)
# 随厂许可证文件的落点目录：出厂树没有上游字体包的 doc 子目录。
ensure_dir("/usr/share/doc/fonts-noto-cjk", 0o755)
# 先清点缺件再动手：缺任何一件（含新入库的字体面）都在开工前报全
# 名单并中止，绝不静默少装一个文件。
_missing = FM.missing_refresh_artifacts(REPO)
assert not _missing, (
    "ENG-14: %d refresh-installed pieces lack their repo artifact\n%s"
    % (len(_missing),
       "\n".join("  %s <- %s (build it first: %s)"
                 % (p, s, r or "(no recipe)") for p, s, r in _missing)))
ensure_dir("/usr/local/libexec/aikernel", 0o755)
_n_inst = 0
for _e in FM.ENTRIES:
    if _e["installer"] != "refresh":
        continue
    _src = os.path.join(REPO, _e["src"]) if _e.get("src") else ""
    assert _src and os.path.isfile(_src), (
        "ENG-14: repo artifact missing for %s: %s\n"
        "  build it first: %s"
        % (_e["path"], _e.get("src"), _e.get("recipe") or "(no recipe)"))
    with FM.prepared(_e, REPO) as _payload:
        _want = FM.md5_file(_payload)
        install_file(_e["path"], _payload, int(_e["mode"], 8))
    _got = md5(ROOT + _e["path"])
    assert _got == _want, (
        "ENG-14: installed md5 mismatch for %s: %s != %s (postprocess=%s)"
        % (_e["path"], _got, _want, _e["postprocess"]))
    _n_inst += 1
print("ENG-14 manifest install: %d pieces md5-asserted" % _n_inst)

# 1a) AM-1: aik-automount setuid 面（出厂首个特权件，无既有先例——
#     依据：属主 root、组=席位组 aik-gate（gid 942，§1c 同源断言）、
#     模式 4750（仅席位组成员可执行；清单 mode 已 4750，此处补组属主）。
#     刷新前先按清单核对本件（清单审计 --check 亦覆盖，双保险）。
_am = ROOT + "/usr/local/bin/aik-automount"
assert os.path.isfile(_am), "AM-1: aik-automount missing (build it: make -C user/services/automount)"
assert md5(_am) == FM.md5_file(os.path.join(REPO, "user/services/automount/aik-automount")), (
    "AM-1: installed aik-automount drifted from repo artifact")
os.chown(_am, 0, 942)   # aik-gate（gid 942 在 §1c 断言在位）
os.chmod(_am, 0o4750)
print("AM-1 setuid install: aik-automount mode=4750 owner=root group=aik-gate(942)")

# 1b) P-2 Phase C：conf 双面（产生侧 soft）
install_file("/etc/aikernel/aistreamd.conf",
             F + "/etc/aikernel/aistreamd.conf", 0o644)
install_file("/etc/systemd/system/aikernel-streams.service",
             F + "/etc/systemd/system/aikernel-streams.service", 0o644)
# P-2 Phase B：policy.conf（[user:名] 注释示例段随厂）
install_file("/etc/aikernel/policy.conf",
             F + "/etc/aikernel/policy.conf", 0o644)

# 1b-1) AM-1: 可移动介质自动挂载三件（规则/模板单元/conf；tmpfiles 行
#       随 §1 的 factory/etc/tmpfiles.d/aikernel-runtime.conf 仓内版本一并装）
install_file("/etc/udev/rules.d/81-aik-automount.rules",
             F + "/etc/udev/rules.d/81-aik-automount.rules", 0o644)
install_file("/etc/systemd/system/aik-automount@.service",
             F + "/etc/systemd/system/aik-automount@.service", 0o644)
install_file("/etc/aikernel/automount.conf",
             F + "/etc/aikernel/automount.conf", 0o644)
install_file("/etc/tmpfiles.d/aikernel-runtime.conf",
             F + "/etc/tmpfiles.d/aikernel-runtime.conf", 0o644)

# 1b-2) B7-3：首启一屏指南与 /root/README（仓内单源；版本串由 §10 统一替换）
install_file("/root/README.md", F + "/root/README.md", 0o644)
install_file("/etc/aikernel/first-boot-guide.txt",
             F + "/etc/aikernel/first-boot-guide.txt", 0o644)

# 1c) P-60 预建三目录（B 棒 build-rootfs 注记落位）
ensure_dir("/etc/aikernel/models.d", 0o755)
ensure_dir("/var/log/aik-console", 0o750)
ensure_dir("/var/ai/work", 0o755)
# P-60 定谳补件：系统层共享槽——fresh 用户三层链的可解析底座
# （全链空=load -1 硬拒契约；17.11 装机台架 admin 章咬出）
install_file("/etc/aikernel/models.d/cloud.toml",
             F + "/etc/aikernel/models.d/cloud.toml", 0o644)
# P-60：aik-gate 系统组（gate 文件 0640 组读面——非 root occ 须读
# gate 渲染 LOGIN；gid 942 定值=种子/断言用）
r = subprocess.run(["chroot", ROOT, "getent", "group", "aik-gate"],
                   capture_output=True, text=True)
if r.returncode != 0:
    r2 = subprocess.run(["chroot", ROOT, "groupadd", "-r", "-g", "942",
                         "aik-gate"], capture_output=True, text=True)
    assert r2.returncode == 0, "groupadd aik-gate: " + r2.stderr
    print("group aik-gate created (gid 942)")
else:
    print("group aik-gate present:", r.stdout.strip())

# 1d) P-2 Phase C：出厂 model.toml（暴露侧 soft）——单源= aik-reset
#     write_factory_model_toml heredoc（toml_replace_section 为逐段手术，
#     首启密钥向导写 [models.*] 不抹 [api]；occ 段分发只认 models.*/
#     provider.*，未知段忽略）
AIK_RESET = F + "/usr/local/sbin/aik-reset"
rs = open(AIK_RESET, encoding="utf-8").read()
m = re.search(r"cat > \"\$MODEL_TOML\.tmp\.\$\$\" <<'EOF'\n(.*?)\nEOF\n",
              rs, re.S)
assert m, "aik-reset heredoc not found"
tmpl = m.group(1) + "\n"
assert '[api]' in tmpl and 'sense_redact = "soft"' in tmpl, \
    "template lacks [api] soft (D-3①)"
assert '[models.cloud]' in tmpl and 'base_url = "http://127.0.0.1:11434/v1"' \
    in tmpl, "template lacks [models.cloud] skeleton (occ 零槽死循环修复)"
assert '[ui]' in tmpl and '[default]' in tmpl, "template malformed"
dst = ROOT + "/root/.aikernel"
os.makedirs(dst, exist_ok=True)
os.chown(dst, 0, 0)
os.chmod(dst, 0o700)
with open(dst + "/model.toml", "w", encoding="utf-8") as fh:
    fh.write(tmpl)
os.chmod(dst + "/model.toml", 0o600)
os.chown(dst + "/model.toml", 0, 0)
print("model.toml from aik-reset heredoc: %d bytes md5=%s"
      % (len(tmpl), hashlib.md5(tmpl.encode()).hexdigest()))

# 2) 17.7 既有件在位断言（ENG-14 起由 §1 从仓装，装后 md5 已在 §1 断言）
for rel in ("/usr/local/bin/aik-compat", "/usr/local/bin/aik-gcm"):
    assert os.path.isfile(ROOT + rel), "missing legacy file: " + rel

# 3) conf/出厂面收编（既有波全量幂等重装）
install_file("/etc/fonts/fonts.conf", F + "/etc/fonts/fonts.conf", 0o644)
install_file("/etc/sysctl.d/50-aik-console-quiet.conf",
             F + "/etc/sysctl.d/50-aik-console-quiet.conf", 0o644)

# 3b) 17.9 收编面（aipd / aik-sandbox / aik-ime 已由 §1 清单驱动重装；
#     aik-sandbox 取 Makefile 产物 user/ai-runtime/aik-sandbox，不再取未跟踪锚）
install_file("/root/.fbtermrc", F + "/root/.fbtermrc", 0o644)


def _copytree(src, dst):
    if os.path.isdir(dst):
        shutil.rmtree(dst)
    shutil.copytree(src, dst, symlinks=True)
    for root, dirs, files in os.walk(dst):
        os.chown(root, 0, 0)
        for fn in files:
            os.chown(os.path.join(root, fn), 0, 0)


_copytree(F + "/usr/share/rime-data", ROOT + "/usr/share/rime-data")
_copytree(F + "/usr/local/lib/aik-ime", ROOT + "/usr/local/lib/aik-ime")
n_rime = sum(len(fs) for _, _, fs in os.walk(ROOT + "/usr/share/rime-data"))
n_so = sum(len(fs) for _, _, fs in os.walk(ROOT + "/usr/local/lib/aik-ime"))
print("p55 staged: rime-data %d files, bundled .so %d" % (n_rime, n_so))

install_file("/etc/ld.so.conf.d/aik-ime.conf",
             F + "/etc/ld.so.conf.d/aik-ime.conf", 0o644)
r = subprocess.run(["chroot", ROOT, "ldconfig"], capture_output=True)
assert r.returncode == 0, "ldconfig failed"
r = subprocess.run(["chroot", ROOT, "ldconfig", "-p"],
                   capture_output=True, text=True)
n_hit = r.stdout.count("/usr/local/lib/aik-ime/")
assert n_hit >= 9, "ld cache lacks bundled so (%d)" % n_hit
print("ld.so.conf.aik-ime: cache hits=%d" % n_hit)

# 4) P-33 softdog 同树进厂
install_file(SOFTDOG_REL, ko, 0o644)

# 5) P-32 断言：conf/二进制一致（chroot 走真解析器，正反双向）
r = subprocess.run(
    ["chroot", ROOT, "/usr/local/sbin/aistreamd",
     "--check-conf", "--conf", "/etc/aikernel/aistreamd.conf"],
    capture_output=True, text=True)
assert r.returncode == 0, \
    "P-32: aistreamd conf/binary mismatch: %s%s" % (r.stdout, r.stderr)
pois = ROOT + "/tmp/w17n-pois.conf"
with open(pois, "w", encoding="utf-8") as fh:
    fh.write("SME_URL=http://127.0.0.1:8000\nBOGUS_KEY_W17N=1\n")
r = subprocess.run(
    ["chroot", ROOT, "/usr/local/sbin/aistreamd",
     "--check-conf", "--conf", "/tmp/w17n-pois.conf"],
    capture_output=True, text=True)
os.unlink(pois)
assert r.returncode != 0, "P-32: --check-conf lost teeth (bogus key passed)"
print("P32 check-conf two-way: good conf=rc0 / poisoned conf=rc!=0")

# 6) P-33 断言：模块配套
vr = subprocess.run(["modinfo", "-F", "vermagic", ROOT + SOFTDOG_REL],
                    capture_output=True, text=True)
assert vr.stdout.strip().startswith(KREL), \
    "softdog vermagic mismatch: " + vr.stdout
assert md5(ROOT + SOFTDOG_REL) == SOFTDOG_MD5, "installed softdog drifted"
dep = open(ROOT + "/lib/modules/%s/modules.dep" % KREL,
           encoding="utf-8").read()
assert "softdog.ko:" in dep, "modules.dep lacks softdog"
mld = ROOT + "/etc/modules-load.d"
mls = ""
for fn in sorted(os.listdir(mld)):
    p = os.path.join(mld, fn)
    if os.path.isfile(p):
        mls += open(p, encoding="utf-8").read()
assert "softdog" in mls, "modules-load.d lacks softdog"
print("P33 softdog: md5=%s vermagic=[%s]"
      % (SOFTDOG_MD5, vr.stdout.strip()))

# 7) 既有面字符串锚（17.8 起全量沿承）
occbin = open(ROOT + "/usr/local/bin/occ", "rb").read()
assert b"config_write_network" in occbin, "occ lacks netcfg tool"
assert b"OCC_NETCFG_TOOLS" in occbin
assert b"unstuck" in occbin, "occ lacks P-48 unstuck"
assert b"aik-occ-exit" in occbin, "occ lacks P-47 exit marker"
console = open(ROOT + "/usr/local/bin/aik-console",
               encoding="utf-8").read()
assert "occ-logout-marker" in console, "aik-console not v8"
assert "OCC_NETCFG_TOOLS=1" in console, "console missing netcfg flag"
upg = open(ROOT + "/usr/local/sbin/aik-upgrade",
           encoding="utf-8").read()
assert "userland" in upg, "aik-upgrade lacks W-7 userland channel"
fonts = open(ROOT + "/etc/fonts/fonts.conf", encoding="utf-8").read()
assert "Noto Sans Mono CJK SC" in fonts, "P-34 CJK prefer missing"
# 席位界面字体锚：desktop-seat 指名的 Noto 面（face 2）必须在出厂树；
# 缺了它会静默退回文泉驿面——装出来的机器和构建机量测的就不是一套字。
_seat_font = ROOT + "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"
assert os.path.isfile(_seat_font), "seat interface font missing: " + _seat_font
print("seat font: %s (%d bytes)"
      % (_seat_font, os.path.getsize(_seat_font)))
quiet = open(ROOT + "/etc/sysctl.d/50-aik-console-quiet.conf",
             encoding="utf-8").read()
assert "kernel.printk" in quiet, "P-38 printk quiet missing"
ret = open(ROOT + "/etc/aikernel/aistreamd.conf",
           encoding="utf-8").read()
assert "PARQUET_RETENTION_DAYS=7" in ret

# 7b) 17.9 新面锚（沿承）
aipdbin = open(ROOT + "/usr/local/sbin/aipd", "rb").read()
assert b"producer" in aipdbin, "aipd lacks P-56 producer"
assert b"aip_shadow_colname" in aipdbin, "aipd lacks P-56 API"
assert b"OCC_LANG" in occbin, "occ lacks O-20 lang"
assert b"tui_lang" in occbin, "occ lacks O-20 table"
sbx = open(ROOT + "/usr/local/bin/aik-sandbox", "rb").read()
assert b"which.debianutils" in sbx, "aik-sandbox lacks O-8 fixups"
assert b"mawk" in sbx, "aik-sandbox lacks O-8 awk"
imebin = open(ROOT + "/usr/local/bin/aik-ime", "rb").read()
assert b"/usr/local/lib/aik-ime" in imebin, "aik-ime lacks RPATH"
assert b"FBTERM_IM_SOCKET" in imebin, "aik-ime not fbterm IM protocol"
imerc = open(ROOT + "/root/.fbtermrc", encoding="utf-8").read()
assert "input-method=aik-ime" in imerc, "fbtermrc lacks IME hook"
assert os.path.isfile(ROOT + "/usr/share/rime-data/essay.txt"), "essay"
assert os.path.isfile(
    ROOT + "/usr/share/rime-data/build/luna_pinyin.prism.bin"), "prism"
assert os.path.isfile(
    ROOT + "/usr/share/rime-data/build/luna_pinyin.table.bin"), "table"
assert os.path.islink(
    ROOT + "/usr/local/lib/aik-ime/libleveldb.so.1d"), "so symlink"
print("17.9 anchors ok")

# 7c) 17.11 新面锚（P-2 全量+D-3①+P-60）
# aik-console v10：per-user 工作区预建 + v9 供给链
assert '/var/ai/work/$t_user' in console, "aik-console not v10 (workdir)"
assert '--from-gate' in console, "aik-console lacks v9 admin 归位"
# aikctl：user/policy/session/quota/audit 五族
ctl = open(ROOT + "/usr/local/bin/aikctl", encoding="utf-8").read()
for key in ("user add", "policy set", "session list", "quota get",
            "audit tail", "--from-gate", "[user:"):
    assert key in ctl, "aikctl lacks P-2 face: " + key
# occ：models.d 三层链+/su=root 门+gate 双框+per-user 回退常量
assert b"/etc/aikernel/models.d" in occbin, "occ lacks models.d chain"
assert b"/var/ai/work" in occbin, "occ lacks sandbox workdir const"
assert "本机未开 root 门".encode() in occbin, "occ lacks /su=root door"
assert "用户名或密码不正确".encode() in occbin, "occ lacks gate ghost 文案"
assert b"%63[^:]:%*[^:]:%u:%u" in occbin, "occ lacks per-user policy reader"
# aik-pqdump
pq = open(ROOT + "/usr/local/bin/aik-pqdump", "rb").read()
assert b"thrift" in pq.lower() or b"parquet" in pq.lower(), "pqdump bogus"
# SENSE 双面出厂
assert "SENSE_REDACT=soft" in ret, "aistreamd.conf not soft (D-3①)"
mtoml = open(ROOT + "/root/.aikernel/model.toml", encoding="utf-8").read()
assert '[api]' in mtoml and 'sense_redact = "soft"' in mtoml, \
    "model.toml lacks [api] soft (D-3① 暴露侧)"
polc = open(ROOT + "/etc/aikernel/policy.conf", encoding="utf-8").read()
assert "[user:" in polc, "policy.conf lacks [user:] 示例段"
assert os.path.isdir(ROOT + "/etc/aikernel/models.d")
r = subprocess.run(["chroot", ROOT, "getent", "group", "aik-gate"],
                   capture_output=True, text=True)
assert r.returncode == 0 and ":942:" in r.stdout, "aik-gate group missing"
mdc = open(ROOT + "/etc/aikernel/models.d/cloud.toml",
           encoding="utf-8").read()
assert "[models.cloud]" in mdc and "base_url" in mdc, \
    "models.d cloud.toml malformed"
assert os.path.isdir(ROOT + "/var/ai/work")
assert os.path.isdir(ROOT + "/var/log/aik-console")
# 7d) 17.11.1 新面锚（P-60 收口：gate 读失败根因 / aik-console v11+v12 /
#     occ W2 裁决审计）
assert 'FB_PRE="HOME=/root USER=root "' in console, \
    "aik-console not v11 (fbterm reads system config)"
assert "gate_perm_fix" in console, "aik-console not v12 (gate perm fix)"
assert "env $FB_PRE" in console, \
    "aik-console not v12.1 (non-root fb chain via env)"
assert "登录凭据不可读".encode() in occbin, \
    "occ lacks gate unreadable-credentials screen"
assert b"allow-w2" in occbin and b"tier-deny" in occbin, \
    "occ lacks W2 decision audit"
print("17.11.1 anchors: gate DENIED screen / aik-console v11+v12 / W2 audit")
print("17.11 anchors: P-2 全量（console v9/v10+aikctl 五族+occ 四面）"
      "+ SENSE 双面 soft + 预建三目录")
# AM-1 锚（7 系既有面字符串锚的 AM-1 增量）
amb = open(ROOT + "/usr/local/bin/aik-automount", "rb").read()
assert b"automount.conf" in amb and b"aik-automount" in amb, "AM-1 anchor"
amst = os.stat(ROOT + "/usr/local/bin/aik-automount")
assert amst.st_mode & 0o7777 == 0o4750, "AM-1 mode anchor"
assert (amst.st_uid, amst.st_gid) == (0, 942), "AM-1 owner anchor"
amc = open(ROOT + "/etc/aikernel/automount.conf", encoding="utf-8").read()
assert "enabled = 1" in amc and "noexec = 1" in amc and "seat_uid = 0" in amc
# AM-1（上机返工二版 D1）：上面这条子串锚证明不了配置可用。出厂配置每个值后面
#     带行尾注释，第一版的解析器把注释当成值的一部分——"enabled = 1" in amc
#     照样成立，装出来的机器却对每一回挂载回 E_CONF（候选机 2026-12-11 实跑
#     38 过 / 24 败）。所以让装进 ROOT 的辅助程序自己解析 ROOT 里的配置：
#     --check-conf 走的就是 mount 用的那条解析路径；chroot 进去读的是目标根
#     里的默认路径，与单元日后读的是同一个文件。
_amcc = subprocess.run(
    ["chroot", ROOT, "/usr/local/bin/aik-automount", "--check-conf"],
    capture_output=True, text=True)
assert _amcc.returncode == 0 and _amcc.stdout.strip() == "OK", (
    "AM-1: installed automount.conf rejected by aik-automount "
    "(rc=%d): %s" % (_amcc.returncode, (_amcc.stderr or "").strip()[:400]))
assert os.path.isfile(ROOT + "/etc/udev/rules.d/81-aik-automount.rules")
assert os.path.isfile(ROOT + "/etc/systemd/system/aik-automount@.service")
amtf = open(ROOT + "/etc/tmpfiles.d/aikernel-runtime.conf",
            encoding="utf-8").read()
assert "/run/aikernel/automount" in amtf, "AM-1 tmpfiles anchor"
print("AM-1 anchors: setuid 4750 root:aik-gate + rules/unit/conf/tmpfiles")
print("AM-1 conf check: aik-automount --check-conf OK in ROOT")

# 8) 沿用面在位断言（只验不装）
hard = open(ROOT + "/etc/ssh/sshd_config.d/50-aik-hardening.conf",
            encoding="utf-8").read()
assert "PermitRootLogin prohibit-password" in hard
assert "PasswordAuthentication no" in hard, "hardening keys missing"
trim = open(ROOT + "/usr/local/sbin/aik-log-trim",
            encoding="utf-8").read()
assert "KEEP_DAYS=14" in trim and "MAX_BYTES" in trim
health = open(ROOT + "/usr/local/sbin/aikernel-health.sh",
              encoding="utf-8").read()
assert "HEAL_GRACE_SEC" in health and "WEBHOOK_URL" in health
cron = open(ROOT + "/etc/systemd/system/aik-cron.service",
            encoding="utf-8").read()
assert "crond -f -S -l 8" in cron, "crond not foreground"
assert os.access(ROOT + "/usr/local/bin/busybox", os.X_OK)
assert os.path.islink(ROOT + "/usr/local/bin/crontab")
r = subprocess.run([ROOT + "/usr/local/bin/busybox", "--list"],
                   capture_output=True, text=True)
assert "crond" in r.stdout and "crontab" in r.stdout \
    and "fdisk" in r.stdout, "busybox applets missing"
assert not os.path.exists(ROOT + "/usr/share/man"), \
    "C-P2c: man pages should be deleted"
uup = ROOT + "/etc/apt/apt.conf.d/51-aik-upgrade-policy"
assert 'Unattended-Upgrade "0"' in open(uup, encoding="utf-8").read()

# 9) PROV_PUBKEY（可选——演示机首启 ssh 接管通道）
if os.path.isfile(PROV_PUBKEY):
    key = open(PROV_PUBKEY, encoding="utf-8").read().strip()
    assert key.startswith(("ssh-ed25519 ", "ssh-rsa ", "ecdsa-sha2-")), \
        "prov.pubkey not a public key line"
    assert "\n" not in key, "prov.pubkey must be a single line"
    d = ROOT + "/root/.ssh"
    os.makedirs(d, exist_ok=True)
    with open(d + "/authorized_keys", "w", encoding="utf-8") as fh:
        fh.write(key + "\n")
    os.chmod(d, 0o700)
    os.chmod(d + "/authorized_keys", 0o600)
    os.chown(d, 0, 0)
    os.chown(d + "/authorized_keys", 0, 0)
    print("prov pubkey injected (md5=%s...)"
          % md5(d + "/authorized_keys")[:8])
else:
    print("NOTE: no prov.pubkey — ssh 首启接管需装后 nbd 预种")

# 10) 版本串 OLD → NEW
if _motd_source != _motd_path:
    install_file("/etc/motd", _motd_source, 0o644)
for rel in ("/etc/motd", "/root/README.md"):
    p = ROOT + rel
    s = open(p, encoding="utf-8").read()
    if "@VERSION@" in s:
        open(p, "w", encoding="utf-8").write(s.replace("@VERSION@", NEW))
        print("bump", rel, "(template)")
    elif OLD and OLD in s:
        open(p, "w", encoding="utf-8").write(s.replace(OLD, NEW))
        print("bump", rel)
s = open(CFG, encoding="utf-8").read()
# ISO build renders templates with the validated version and edition.
if "@VERSION@" not in s and NEW not in s:
    updated = re.sub(r"0\.1\.0-alpha\.[0-9]+(?:\.[0-9]+)*", NEW, s)
    assert NEW in updated, "GRUB config has no version placeholder"
    open(CFG, "w", encoding="utf-8").write(updated)
    print("grub-iso.cfg bumped")

# 11) ISO-SNAPSHOT-W82.txt 重写
head = subprocess.run(["git", "-C", REPO, "rev-parse", "HEAD"],
                      capture_output=True, text=True).stdout.strip()
bzsize = os.path.getsize(bz)
# 快照数字实测（不写死）：工具数/通道数取出厂树现装的 tools.json，种子
# 行数取出厂树现装的种子文件；读不到就写 unknown，不编造。
import datetime
import json
today = datetime.date.today().isoformat()
try:
    _tj = json.load(open(ROOT + "/etc/aikernel/tools.json",
                         encoding="utf-8"))
    _tools = str(_tj.get("tool_count", "unknown"))
    _chans = str(len(_tj.get("channel_counts", {})) or "unknown")
except (OSError, ValueError) as _e:
    _tools = _chans = "unknown"
    print("WARN: tools.json not measurable:", _e)
try:
    _seed = str(sum(1 for _ in open(
        ROOT + "/usr/local/share/aikernel/sme-seed.jsonl",
        encoding="utf-8")))
except OSError as _e:
    _seed = "unknown"
    print("WARN: seed not measurable:", _e)
# aikd（记忆服务）自 ENG-14 起由 §1 清单驱动从仓内构建件安装；
# 快照只记实测 md5 和清单摘要，不再写「userland=main@…」暗示整棵树同源。
_aikd = ROOT + "/usr/local/sbin/aikd"
_aikd_md5 = md5(_aikd) if os.path.isfile(_aikd) else "absent"
_n_refresh = sum(1 for _e in FM.ENTRIES if _e["installer"] == "refresh")
_n_norecipe = sum(1 for _e in FM.ENTRIES if _e["installer"] != "refresh")
_norecipe_lines = []
for _e in FM.ENTRIES:
    if _e["installer"] == "refresh":
        continue
    _p = ROOT + _e["path"]
    _m = md5(_p) if os.path.isfile(_p) else "absent"
    _norecipe_lines.append("norecipe=%s md5=%s" % (_e["path"], _m))
snap = ROOT + "/etc/aikernel/ISO-SNAPSHOT-W82.txt"
with open(snap, "w", encoding="utf-8") as fh:
    fh.write(
        "version=%s-w82-%s\n"
        "kernel=6.18.66 %s %s (%d bytes)\n"
        "softdog.ko=%s (same-tree 6.18.66; vermagic \"%s\")\n"
        "refresh_commit=main@%s\n"
        "manifest=packaging/factory/factory_manifest.py entries=%d refresh=%d "
        "norecipe=%d\n"
        "manifest_ledger=/etc/aikernel/FACTORY-MANIFEST.txt\n"
        "tools=%s channels=%s seed=%s\n"
        "built=%s on L1\n"
        "aikd_md5=%s (installed from repo build; includes MEM-01a/b/c "
        "and MEM-02a/b)\n"
        "%s"
        "correction=2026-11-18: prior entry erroneously said #62 "
        "a667e9160b23036a859ebc8a70aae62b (provenance drift); the "
        "correction=2026-12-01: B6 upgrade 6.18.39(#82) -> 6.18.66; "
        "the kernel line records the selected 6.18.66 bzImage\n"
        % (NEW, today.replace("-", ""), KERNEL_ORIGIN, BZ_MD5, bzsize, SOFTDOG_MD5,
           vr.stdout.strip(), head, len(FM.ENTRIES), _n_refresh,
           _n_norecipe, _tools, _chans, _seed, today, _aikd_md5,
           "".join(ln + "\n" for ln in _norecipe_lines)))
print("W82 snapshot rewritten")
# 出厂树内留一份完整清单（含 NO_RECIPE 逐件 md5），随 tar 出厂自描述。
_mf = ROOT + "/etc/aikernel/FACTORY-MANIFEST.txt"
FM.write_manifest(_mf, ROOT, REPO)
os.chmod(_mf, 0o644)
os.chown(_mf, 0, 0)

# 12) K17 快照追加本版条目（发布说明单点=build/RELEASE-NOTES.txt；
#     同版本重跑不重复追加）
snap = ROOT + "/etc/aikernel/ISO-SNAPSHOT-K17.txt"
if os.path.lexists(snap):
    with open(snap, encoding="utf-8") as fh:
        _k17 = fh.read()
else:
    _k17 = ""
_updated = update_history(_k17, NEW, RELEASE_NOTES)
if _updated != _k17:
    with open(snap, "w", encoding="utf-8") as fh:
        fh.write(_updated)
    print("K17 snapshot: recorded", NEW)
else:
    print("K17 snapshot: already up to date for", NEW)
print("W17N_OK")
