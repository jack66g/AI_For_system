#!/bin/bash
# W17N: build ISO（sudo 于 L1）——版本号单点=build/VERSION
# soft 出厂。内核 B6/B1 6.18.66（bzImage 939943c4…；softdog.ko 同树 0bb563a6…）
set -e
REPO=${AIK_REPO:-$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)}
BUILD_HOME=${AIK_BUILD_HOME:-$HOME}
KERNEL_BUILD=${AIK_KERNEL_BUILD:-$BUILD_HOME/linux-k2}
BZ="$KERNEL_BUILD/arch/x86/boot/bzImage"
KO="$KERNEL_BUILD/drivers/watchdog/softdog.ko"
VERSION_FILE=${AIK_VERSION_FILE:-$REPO/build/VERSION}
VERSION=$(cat "$VERSION_FILE")
[[ "$VERSION" =~ ^0\.1\.0-alpha\.[0-9]+(\.[0-9]+)*$ ]] || {
    echo "invalid version in $VERSION_FILE" >&2; exit 1;
}
FROOT=${AIK_FACTORY_ROOT:-$BUILD_HOME/w7i-rootfs}
EDITION=${AIK_ISO_EDITION:-legacy}
case "$EDITION" in
    legacy|console|desktop) ;;
    *) echo "unknown ISO edition: $EDITION" >&2; exit 2 ;;
esac
CFG=${AIK_GRUB_CONFIG:-$REPO/packaging/iso/grub.cfg}
INITRD=${AIK_INITRD:-$BUILD_HOME/w6i-initrd.img}
ISO=${AIK_ISO_OUTPUT:-$BUILD_HOME/AIKernel-${VERSION}-x86_64.iso}
if [ -e "$ISO" ] || [ -L "$ISO" ]; then
    echo "ISO already exists: $ISO" >&2
    exit 1
fi
# The installed service creates its machine-specific state on first start.
streams_state="$FROOT/var/lib/aikernel-streams"
if [ -e "$streams_state" ] || [ -L "$streams_state" ]; then
    echo 'telemetry state directory must be absent from the factory root' >&2
    exit 1
fi
if ! awk '
    /^[[:space:]]*SENSE_REDACT_SALT[[:space:]]*=/ {
        sub(/^[^=]*=/, "")
        if ($0 ~ /[^[:space:]]/) bad = 1
    }
    END { exit bad }
' "$FROOT/etc/aikernel/aistreamd.conf"; then
    echo 'factory telemetry configuration must not contain a preset salt' >&2
    exit 1
fi
python3 "$REPO/packaging/iso/check_model_free.py" --root "$FROOT"
work=$(mktemp -d "$(dirname -- "$ISO")/.aikernel-iso.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
ISODIR="$work/image"
TAR="$ISODIR/rootfs-factory.tar"
TAR_LIST="$work/factory.list"

tmd5() { tar -xOf "$TAR" "$1" | md5sum | cut -d" " -f1; }

echo "== kernel =="
md5sum "$BZ"; file "$BZ" | head -1
bash "$REPO/packaging/iso/verify_kernel_inputs.sh" "$KERNEL_BUILD" "${AIK_KERNEL_SHA256SUMS:-}"
# Render the default template and leave concrete custom configurations intact.
edition_suffix=
if [ "$EDITION" != legacy ]; then edition_suffix=" [$EDITION]"; fi
rendered_cfg="$work/grub.cfg"
sed -e "s/@VERSION@/$VERSION/g" -e "s/@EDITION_SUFFIX@/$edition_suffix/g" \
    -- "$CFG" > "$rendered_cfg"
grep -Fq -- "$VERSION" "$rendered_cfg" || { echo "grub cfg not at $VERSION"; exit 1; }
[ -f "$INITRD" ] || { echo "initrd missing"; exit 1; }

echo "== ENG-14 factory manifest audit =="
# 出厂树每一件（清单内）必须等于仓内构建件（strip 后处理一致）；
# 漂移/缺件即停。NO_RECIPE 件只记账不判红（见 docs/design/build/FACTORY-PROVENANCE.md）。
python3 "$REPO/packaging/factory/factory_manifest.py" --audit --repo "$REPO" \
    --root "$FROOT" || {
    echo "ENG-14: factory tree != repo build (see table above)"; exit 1; }

echo "== factory tar =="
mkdir -p "$ISODIR"
printf '%s\n' "$VERSION" > "$ISODIR/aik-version"
printf '%s\n' "$EDITION" > "$ISODIR/aik-edition"
if [ -n "${AIK_ISO_INSTALL_PLAN:-}" ]; then
    sh -c '. "$1"; aik_install_plan_load "$2" auto && aik_install_plan_write "$3"' \
        install-plan "$REPO/packaging/initramfs/aik-install-plan.sh" \
        "$AIK_ISO_INSTALL_PLAN" "$ISODIR/aikinstall.plan"
fi
tar -C "$FROOT" -cf "$TAR" .
python3 "$REPO/packaging/iso/check_model_free.py" --tar "$TAR"
tar -tf "$TAR" > "$TAR_LIST" || { echo "cannot list factory tar"; exit 1; }
if grep -Eq '^\./var/lib/aikernel-streams(/|$)' "$TAR_LIST"; then
    echo 'factory archive contains per-machine telemetry state' >&2
    exit 1
fi
streams_unit=etc/systemd/system/aikernel-streams.service
if ! tar -xOf "$TAR" "./$streams_unit" | cmp -s - "$REPO/factory/$streams_unit"; then
    echo 'factory archive telemetry unit differs from source' >&2
    exit 1
fi
chmod 644 "$TAR"; sync
tar -xOf "$TAR" ./etc/motd | grep -q "$VERSION" || { echo "motd not $VERSION"; exit 1; }
# B7-1：双 ISO 的 edition 标记必须与本次打版一致（legacy 单版豁免）。
if [ "$EDITION" != legacy ]; then
    if [ ! -f "$FROOT/etc/hosts" ] || [ -L "$FROOT/etc/hosts" ] ||
        ! grep -Eq '^127\.0\.0\.1[[:space:]]+localhost([[:space:]]|$)' "$FROOT/etc/hosts"; then
        echo "edition hosts file is missing its local mapping" >&2
        exit 1
    fi
    if [ ! -f "$FROOT/etc/machine-id" ] || [ -L "$FROOT/etc/machine-id" ] ||
        [ -s "$FROOT/etc/machine-id" ] ||
        [ "$(readlink -- "$FROOT/var/lib/dbus/machine-id")" != /etc/machine-id ] ||
        grep -Eq '^\./(etc/ssh/ssh_host_|var/lib/systemd/random-seed$)' "$TAR_LIST"; then
        echo "edition contains build-time machine identity state" >&2
        exit 1
    fi
    if [ "$(readlink -- "$FROOT/etc/resolv.conf")" != /run/systemd/resolve/stub-resolv.conf ]; then
        echo "edition resolver must use the systemd-resolved stub" >&2
        exit 1
    fi
    apt_uid=$(chroot "$FROOT" id -u _apt)
    for apt_state in var/lib/apt/lists var/cache/apt/archives; do
        apt_partial="$FROOT/$apt_state/partial"
        if [ ! -d "$apt_partial" ] || [ -L "$apt_partial" ] ||
            [ "$(stat -c '%a:%u:%g' "$apt_partial")" != "700:$apt_uid:0" ]; then
            echo "$apt_state/partial must be 0700 and owned by the target _apt account" >&2
            exit 1
        fi
        apt_payload=$(awk -v prefix="./$apt_state/" '
            index($0, prefix) == 1 && $0 != prefix && $0 != prefix "partial/" { print; exit }
        ' "$TAR_LIST")
        if [ -n "$apt_payload" ]; then
            echo "edition includes APT state under $apt_state" >&2
            exit 1
        fi
    done
    edition_mark=$(tar -xOf "$TAR" ./etc/aikernel/edition 2>/dev/null || true)
    [ "$edition_mark" = "$EDITION" ] || {
        echo "edition marker '$edition_mark' != '$EDITION'"; exit 1; }
    python3 "$REPO/packaging/iso/lock_root_password.py" --verify-tar "$TAR"
    if ! factory_bash=$(realpath -e -- "$FROOT/bin/bash") ||
        [[ "$factory_bash" != "$(realpath -e -- "$FROOT")"/* || ! -f "$factory_bash" || ! -x "$factory_bash" ]]; then
        echo "edition bash missing or not executable in factory root"; exit 1
    fi
fi
# ENG-14: aik-sandbox 现由 Makefile 产物 user/ai-runtime/aik-sandbox 供给；旧
# 未跟踪锚路径退役（两处在当前源码上实测同一件，见 docs/design/build/FACTORY-PROVENANCE.md）。
[ -f "$REPO/user/ai-runtime/aik-sandbox" ] || { echo "aik-sandbox build product missing"; exit 1; }
tar -xOf "$TAR" ./etc/aikernel/ISO-SNAPSHOT-K17.txt | tail -2
snapshot=$(tar -xOf "$TAR" ./etc/aikernel/ISO-SNAPSHOT-W82.txt)
if [ -n "${AIK_KERNEL_SHA256SUMS:-}" ]; then
    bz_md5=$(md5sum "$BZ" | cut -d " " -f1)
    ko_md5=$(md5sum "$KO" | cut -d " " -f1)
    if ! grep -Fxq "kernel=6.18.66 manifest $bz_md5 ($(stat -c%s "$BZ") bytes)" <<< "$snapshot" ||
        ! grep -Fq "softdog.ko=$ko_md5 (same-tree 6.18.66;" <<< "$snapshot"; then
        echo "factory kernel snapshot differs from the verified build" >&2
        exit 1
    fi
fi
head -4 <<< "$snapshot"
# 既有面全量在位断言（17.7~17.10 沿承 + 17.11 新件）
for f in usr/local/bin/occ usr/local/bin/aikctl usr/local/bin/aik-compat \
         usr/local/bin/fbterm \
         usr/local/bin/aik-gcm usr/local/sbin/aipd \
         usr/local/bin/aik-console usr/local/sbin/aistreamd \
         usr/local/sbin/aik-upgrade usr/local/sbin/aik-reset \
         usr/local/bin/aik-pqdump \
         etc/systemd/system/aikernel-aipd.service etc/aikernel/aipd.conf \
         etc/aikernel/policy.conf \
         usr/bin/qemu-aarch64-static usr/bin/qemu-arm-static \
         usr/bin/python3.10 usr/lib/python3.10 \
         etc/ssh/sshd_config etc/ssh/sshd_config.d/50-aik-hardening.conf \
         etc/apt/apt.conf.d/51-aik-upgrade-policy \
         etc/aikernel/aistreamd.conf \
         etc/fonts/fonts.conf etc/sysctl.d/50-aik-console-quiet.conf \
         usr/local/sbin/aik-log-trim etc/systemd/system/aik-log-trim.timer \
         etc/systemd/system/timers.target.wants/aik-log-trim.timer \
         usr/local/bin/busybox usr/local/bin/crond usr/local/bin/crontab \
         usr/local/bin/fdisk etc/systemd/system/aik-cron.service \
         etc/systemd/system/multi-user.target.wants/aik-cron.service \
         usr/local/sbin/aik-backup usr/local/sbin/aikernel-health.sh \
         usr/local/sbin/aikernel-api \
         etc/systemd/system/aikernel-api.service \
         root/.aikernel/model.toml \
         usr/lib/modules/6.18.66/kernel/drivers/watchdog/softdog.ko; do
    grep -q "$f" "$TAR_LIST" || { echo "missing in tar: $f"; exit 1; }
done
# P-60 预建三目录（tar 目录件）+ 系统层共享槽
for d in etc/aikernel/models.d var/ai/work var/log/aik-console; do
    grep -q "$d" "$TAR_LIST" || { echo "missing dir in tar: $d"; exit 1; }
done
grep -q 'etc/aikernel/models.d/cloud.toml' "$TAR_LIST" || {
    echo "models.d cloud.toml missing"; exit 1; }
tar -xOf "$TAR" ./etc/aikernel/models.d/cloud.toml | \
    grep -q '\[models.cloud\]' || {
    echo "models.d cloud.toml lacks slot"; exit 1; }
# P-32 断言：repo 同源（tar 内件 = 仓裸件，出厂即所编）
[ "$(tmd5 ./usr/local/sbin/aistreamd)" = \
  "$(md5sum "$REPO/user/services/event-stream/aistreamd" | cut -d" " -f1)" ] || {
    echo "P-32: aistreamd in tar != repo build"; exit 1; }
[ "$(tmd5 ./usr/local/bin/occ)" = \
  "$(md5sum "$REPO/user/ai-runtime/occ/occ" | cut -d" " -f1)" ] || {
    echo "occ in tar != repo build"; exit 1; }
[ "$(tmd5 ./usr/local/bin/aikctl)" = \
  "$(md5sum "$REPO/user/services/aikctl/aikctl" | cut -d" " -f1)" ] || {
    echo "aikctl in tar != repo build"; exit 1; }
[ "$(tmd5 ./usr/local/bin/aik-pqdump)" = \
  "$(md5sum "$REPO/user/services/event-stream/aik-pqdump" | cut -d" " -f1)" ] || {
    echo "aik-pqdump in tar != repo build"; exit 1; }
[ "$(tmd5 ./usr/local/bin/aik-console)" = \
  "$(md5sum "$REPO/user/console/session/aik-console" | cut -d" " -f1)" ] || {
    echo "aik-console in tar != factory tree"; exit 1; }
# B7-2：图形登录包装器是两版共有的出厂底座件（桌面 greeter 只在 Web 组件里）。
[ "$(tmd5 ./usr/local/bin/fbterm)" = \
  "$(md5sum "$REPO/factory/usr/local/bin/fbterm" | cut -d" " -f1)" ] || {
    echo "fbterm wrapper in tar != factory tree"; exit 1; }
[ "$(tmd5 ./usr/local/sbin/aik-upgrade)" = \
  "$(md5sum "$REPO/factory/usr/local/sbin/aik-upgrade" | cut -d" " -f1)" ] || {
    echo "aik-upgrade in tar != factory tree"; exit 1; }
[ "$(tmd5 ./usr/local/libexec/aikernel/desktop-component)" = \
  "$(md5sum "$REPO/factory/usr/local/libexec/aikernel/desktop-component" | cut -d" " -f1)" ] || {
    echo "desktop component installer in tar != factory tree"; exit 1; }
[ "$(tmd5 ./usr/local/sbin/aik-reset)" = \
  "$(md5sum "$REPO/factory/usr/local/sbin/aik-reset" | cut -d" " -f1)" ] || {
    echo "aik-reset in tar != factory tree"; exit 1; }
[ "$(tmd5 ./etc/aikernel/policy.conf)" = \
  "$(md5sum "$REPO/factory/etc/aikernel/policy.conf" | cut -d" " -f1)" ] || {
    echo "policy.conf in tar != factory tree"; exit 1; }
tar -xOf "$TAR" ./usr/local/sbin/aistreamd | strings 2>/dev/null | \
    grep -q PARQUET_RETENTION_DAYS || {
    echo "P-32: aistreamd binary unaware of new conf key"; exit 1; }
# P-33 断言：softdog 同树件
tar -xOf "$TAR" ./usr/lib/modules/6.18.66/kernel/drivers/watchdog/softdog.ko | cmp -s -- - "$KO" || {
    echo "P-33: softdog.ko in tar not same-tree 6.18.66"; exit 1; }
# 17.9 新面断言（P-55/O-8/P-56/O-20）
for f in usr/local/bin/aik-ime \
         usr/local/lib/aik-ime/libleveldb.so.1d \
         usr/local/lib/aik-ime/libleveldb.so.1.23.0 \
         usr/local/lib/aik-ime/libyaml-cpp.so.0.7.0 \
         usr/local/lib/aik-ime/libboost_regex.so.1.74.0 \
         usr/local/lib/aik-ime/libicuuc.so.70.1 \
         usr/share/rime-data/essay.txt \
         usr/share/rime-data/build/luna_pinyin.prism.bin \
         usr/share/rime-data/build/luna_pinyin.table.bin \
         root/.fbtermrc; do
    grep -q "$f" "$TAR_LIST" || { echo "missing in tar: $f"; exit 1; }
done
tar -xOf "$TAR" ./root/.fbtermrc | grep -q 'input-method=aik-ime' || {
    echo "fbtermrc lacks IME hook"; exit 1; }
tar -xOf "$TAR" ./usr/local/sbin/aipd | strings 2>/dev/null | \
    grep -q aip_shadow_colname || { echo "aipd lacks P-56"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aik-sandbox | strings 2>/dev/null | \
    grep -q which.debianutils || { echo "sandbox lacks O-8"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | strings 2>/dev/null | \
    grep -q OCC_LANG || { echo "occ lacks O-20"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aik-ime | strings 2>/dev/null | \
    grep -q '/usr/local/lib/aik-ime' || { echo "aik-ime lacks RPATH"; exit 1; }
[ "$(tmd5 ./usr/local/bin/aik-ime)" = \
  "$(md5sum "$REPO/factory/usr/local/bin/aik-ime" | cut -d' ' -f1)" ] || {
    echo "aik-ime in tar != factory tree"; exit 1; }
[ "$(tmd5 ./usr/local/bin/aik-sandbox)" = \
  "$(md5sum "$REPO/user/ai-runtime/aik-sandbox" | cut -d' ' -f1)" ] || {
    echo "aik-sandbox in tar != repo build"; exit 1; }
[ "$(tmd5 ./usr/local/sbin/aipd)" = \
  "$(md5sum "$REPO/user/services/aipd/aipd" | cut -d' ' -f1)" ] || {
    echo "aipd in tar != repo build"; exit 1; }
echo "p55+o8+p56 anchors ok"

# ---- 出厂 tar 卫生断言（命中任一条即中止打版；ENG-01）----
# 通配模式在 17.11 的旧 tar 上干跑过：只命中当时尚未清掉的六处异物，
# 对合法出厂件零误伤（11-24）。
TAR_DENY=(
    '^\./opt/w7s(/|$)'
    '^\./opt/aikdesktop/aik-desktop\.service$'
    '^\./usr/local/libexec/aikernel/\.desktop(-x11|-voice)?\.(installing|removing)(/|$)'
    '^\./usr/local/bin/[^/]*\.pre-[^/]*$'
    '\.(bak|old|orig|rej|dpkg-old|dpkg-dist|ucf-old|swp|tmp)$'
    '/[^/]*~$'
)
if [ "$EDITION" = desktop ]; then
    components=(aik-desktop aik-desktop-x11 aik-desktop-web)
    voice_dir="$FROOT/usr/local/libexec/aikernel/desktop-voice"
    voice_lock="$FROOT/var/lib/aikernel/components/desktop-voice.lock"
    if [ -e "$voice_dir" ] || [ -L "$voice_dir" ] || [ -e "$voice_lock" ] || [ -L "$voice_lock" ]; then
        components+=(aik-desktop-voice)
    fi
    for component in "${components[@]}"; do
        AIK_UPGRADE_ROOT="$FROOT" "$FROOT/usr/local/sbin/aik-upgrade" status components "$component" |
            python3 -c 'import json, sys; state = json.load(sys.stdin); sys.exit(not(state["installed"] and not state["pending_cleanup"]))'
    done
    [ -x "$FROOT/usr/bin/Xvfb" ] && [ -x "$FROOT/opt/aikdesktop/desktopd" ] || exit 1
    # B7-2：桌面版才有图形登录卡；console 版由下面的 TAR_DENY 反向断言。
    [ -x "$FROOT/usr/local/libexec/aikernel/aik-greeter" ] || {
        echo "desktop graphical login greeter missing"; exit 1; }
    [ -x "$FROOT/usr/local/bin/fbterm" ] || {
        echo "desktop fbterm wrapper missing"; exit 1; }
    [ -f "$FROOT/etc/aikernel/X11-RUNTIME.json" ] || exit 1
    [ -f "$FROOT/etc/systemd/system/aik-desktop.service" ] || exit 1
    [ ! -e "$FROOT/etc/systemd/system/multi-user.target.wants/aik-desktop.service" ] || exit 1
    # B7-1：桌面版出厂默认模式=desktop（文字回退仍是 aik-console）。
    [ -f "$FROOT/etc/aikernel/console.d/default-mode.conf" ] || {
        echo "desktop default-mode.conf missing"; exit 1; }
    [ "$(cat "$FROOT/etc/aikernel/console.d/default-mode.conf")" = desktop ] || {
        echo "desktop default-mode.conf is not 'desktop'"; exit 1; }
else
    TAR_DENY+=(
        '^\./usr/local/libexec/aikernel/desktop(-x11)?(/|$)'
        '^\./var/lib/aikernel/components/desktop(-x11)?\.lock$'
    )
fi
if [ "$EDITION" = console ]; then
    TAR_DENY+=(
        '^\./opt/aikdesktop(/|$)'
        '^\./etc/systemd/system/(multi-user\.target\.wants/)?aik-desktop\.service$'
        '^\./usr/bin/Xvfb$'
        # B7-1：console 版不带 Web 组件注册目录与系统默认模式文件。
        '^\./var/lib/aikernel/components/aik-desktop-web(/|$)'
        '^\./usr/local/libexec/aikernel/(desktop-voice|\.desktop-voice\.(installing|removing))(/|$)'
        '^\./var/lib/aikernel/components/desktop-voice\.lock$'
        '^\./etc/aikernel/console\.d/default-mode\.conf$'
        # B7-2：图形登录卡（greeter）只随桌面 Web 组件安装；console 版
        # 保留底座 fbterm 包装器，它找不到 greeter 时自动回文字门。
        '^\./usr/local/libexec/aikernel/aik-greeter$'
    )
fi
if [ "$EDITION" != legacy ]; then
    TAR_DENY+=(
        '^\./root/\.ssh/authorized_keys$'
        '^\./var/lib/ollama/\.ollama/id_ed25519'
        '^\./etc/profile\.d/auto-fbterm\.sh\.superseded17(/|$)'
        '^\./home/aiuser/\.aikernel/history(/|$)'
        '^\./var/cache/apt/(src)?pkgcache\.bin$'
    )
fi
# /home 下允许出现的用户：用允许集，不写死打版机用户名
TAR_HOME_ALLOW=aiuser
for pat in "${TAR_DENY[@]}"; do
    hit=$(grep -E -e "$pat" "$TAR_LIST" | head -5)
    if [ -n "$hit" ]; then
        echo "factory tar hygiene: denied pattern [$pat]"; echo "$hit"; exit 1
    fi
done
homes=$(sed -n 's#^\./home/\([^/]*\)\(/.*\)\?$#\1#p' "$TAR_LIST" | sort -u)
# grep 选不出任何行时返回 1；set -e 下要显式吞掉，否则「只有允许的
# 那个家目录」这一正常情况会让打版直接退出。
for a in $TAR_HOME_ALLOW; do
    homes=$(printf '%s\n' "$homes" | { grep -v -x -F -e "$a" || true; })
done
if [ -n "$homes" ]; then
    echo "factory tar hygiene: stray home directories: $(echo $homes)"; exit 1
fi
echo "factory tar hygiene ok"

# 17.11.1 新面断言（P-60 收口）
tar -xOf "$TAR" ./usr/local/bin/aik-console | \
    grep -F -q 'HOME=/root USER=root' || { echo "aik-console not v11"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aik-console | \
    grep -F -q 'gate_perm_fix' || { echo "aik-console not v12"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aik-console | \
    grep -F -q 'env $FB_PRE' || {
    echo "aik-console not v12.1 (non-root fb chain via env)"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | LC_ALL=C grep -aF -q '登录凭据不可读' || {
    echo "occ lacks gate unreadable-credentials screen"; exit 1; }
# B5-3：出厂 API 二进制必须含 /act 写面闸（防止 11-13 陈旧件静默上船）
tar -xOf "$TAR" ./usr/local/sbin/aikernel-api | LC_ALL=C grep -aF -q 'AIK_API_ALLOW_WRITE' || {
    echo "aikernel-api lacks /act write gate (AIK_API_ALLOW_WRITE)"; exit 1; }
tar -xOf "$TAR" ./usr/local/sbin/aikernel-api | LC_ALL=C grep -aF -q 'write_disabled' || {
    echo "aikernel-api lacks write_disabled response"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | strings 2>/dev/null | \
    grep -q 'allow-w2' || { echo "occ lacks W2 decision audit"; exit 1; }
echo "17.11.1 anchors ok"

# 17.11 新面断言（P-2 全量+D-3① 双面+P-60）
tar -xOf "$TAR" ./usr/local/bin/aik-console | \
    grep -F -q '/var/ai/work/$t_user' || {
    echo "aik-console not v10 (workdir pre-seed)"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aikctl | \
    grep -q 'policy set' || { echo "aikctl lacks policy"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aikctl | \
    grep -q 'session list' || { echo "aikctl lacks session"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aikctl | \
    grep -q 'quota get' || { echo "aikctl lacks quota"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aikctl | \
    grep -q 'audit tail' || { echo "aikctl lacks audit"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aikctl | \
    grep -q -- '--from-gate' || { echo "aikctl lacks from-gate"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | strings 2>/dev/null | \
    grep -q '/etc/aikernel/models.d' || { echo "occ lacks models.d chain"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | strings 2>/dev/null | \
    grep -q '/var/ai/work' || { echo "occ lacks workdir const"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | \
    LC_ALL=C grep -aqF '本机未开 root 门' || {
    echo "occ lacks /su=root door"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | \
    LC_ALL=C grep -aqF '用户名或密码不正确' || {
    echo "occ lacks gate ghost"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | strings 2>/dev/null | \
    grep -qF '%63[^:]:%*[^:]:%u:%u' || {
    echo "occ lacks per-user policy"; exit 1; }
tar -xOf "$TAR" ./etc/aikernel/aistreamd.conf | \
    grep -q '^SENSE_REDACT=soft$' || {
    echo "aistreamd.conf not factory soft"; exit 1; }
tar -xOf "$TAR" ./etc/aikernel/policy.conf | \
    grep -q '\[user:' || { echo "policy.conf lacks [user:] sample"; exit 1; }
tar -xOf "$TAR" ./usr/local/sbin/aik-reset | \
    grep -q 'sense_redact = "soft"' || {
    echo "aik-reset template not soft"; exit 1; }
tar -xOf "$TAR" ./root/.aikernel/model.toml | \
    grep -q 'sense_redact = "soft"' || {
    echo "model.toml lacks exposure-side soft"; exit 1; }
tar -xOf "$TAR" ./root/.aikernel/model.toml | \
    grep -q '^\[api\]$' || { echo "model.toml lacks [api]"; exit 1; }
echo "p2+d3 anchors ok"

# P1 断言：硬化键 + u-u 显式禁用 + man 已删
tar -xOf "$TAR" ./etc/ssh/sshd_config.d/50-aik-hardening.conf | \
    grep -q "PermitRootLogin prohibit-password" || {
    echo "sshd hardening missing"; exit 1; }
tar -xOf "$TAR" ./etc/apt/apt.conf.d/51-aik-upgrade-policy | \
    grep -q 'Unattended-Upgrade "0"' || {
    echo "u-u disable decision missing"; exit 1; }
if grep -q '\./usr/share/man/' "$TAR_LIST"; then
    echo "C-P2c: man pages still in tar"; exit 1; fi
# P1e/P2e 断言：health 三闸+告警出口
tar -xOf "$TAR" ./usr/local/sbin/aikernel-health.sh | \
    grep -q "HEAL_GRACE_SEC" || { echo "health gates missing"; exit 1; }
# P2b 断言：crond 前台化
tar -xOf "$TAR" ./etc/systemd/system/aik-cron.service | \
    grep -q "crond -f -S -l 8" || { echo "crond not -f"; exit 1; }
# P2a/P47/P48 断言：occ 新面（netcfg+unstuck+marker）
tar -xOf "$TAR" ./usr/local/bin/occ | strings 2>/dev/null | \
    grep -q "config_write_network" || {
    echo "occ lacks config_write_network"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/occ | strings 2>/dev/null | \
    grep -q "unstuck" || { echo "occ lacks unstuck (P-48)"; exit 1; }
# O-1/P-47 断言：aik-console v8 面（沿承）+ v9 面
tar -xOf "$TAR" ./usr/local/bin/aik-console | grep -q "occ-logout-marker" || {
    echo "aik-console not v8"; exit 1; }
tar -xOf "$TAR" ./usr/local/bin/aik-console | \
    grep -q "OCC_NETCFG_TOOLS=1" || {
    echo "aik-console missing netcfg flag"; exit 1; }
# W-7/P-34/P-38 断言
tar -xOf "$TAR" ./usr/local/sbin/aik-upgrade | \
    grep -q "userland" || { echo "aik-upgrade lacks userland channel"; exit 1; }
tar -xOf "$TAR" ./etc/fonts/fonts.conf | \
    grep -q "Noto Sans Mono CJK SC" || { echo "P-34 fonts.conf missing"; exit 1; }
tar -xOf "$TAR" ./etc/sysctl.d/50-aik-console-quiet.conf | \
    grep -q "kernel.printk" || { echo "P-38 printk quiet missing"; exit 1; }
# PROV_PUBKEY 注入态（在/不在均合法——在则必须是单行公钥）
if grep -q '\./root/.ssh/authorized_keys' "$TAR_LIST"; then
    tar -xOf "$TAR" ./root/.ssh/authorized_keys | wc -l | grep -q '^1$' || {
        echo "authorized_keys must be single line"; exit 1; }
    tar -xOf "$TAR" ./root/.ssh/authorized_keys | \
        grep -qE '^(ssh-ed25519|ssh-rsa|ecdsa-sha2-)' || {
        echo "authorized_keys not a public key line"; exit 1; }
    echo "prov-key: present (single line)"
else
    echo "prov-key: absent (install-time nbd seeding required)"
fi
echo "conf-keyset-ok"

echo "== ISO tree =="
mkdir -p "$ISODIR/boot/grub"
cp "$BZ" "$ISODIR/boot/bzImage"
cp "$INITRD" "$ISODIR/boot/initrd.img"
cp "$rendered_cfg" "$ISODIR/boot/grub/grub.cfg"
md5sum "$ISODIR/boot/bzImage" "$ISODIR/boot/initrd.img" \
       "$ISODIR/rootfs-factory.tar" "$ISODIR/boot/grub/grub.cfg"

echo "== grub-mkrescue =="
if ! grub-mkrescue -o "$work/result.iso" "$ISODIR" > "$work/grub.log" 2>&1; then
    cat "$work/grub.log" >&2
    exit 1
fi
tail -3 "$work/grub.log"
ln -- "$work/result.iso" "$ISO"
ls -la "$ISO"; md5sum "$ISO"; stat -c%s "$ISO"
echo "ISO_BUILT $VERSION"
