#!/bin/sh
# ============================================================
# AIKernel 0.1.0-alpha installer executor (busybox ash, PID 1)
# 流程: 挂载ISO -> 扫描目标盘 -> 一次Y/n确认(默认Y)
#       -> sfdisk 双分区(ESP FAT32 512M + ext4根)
#       -> mkfs.vfat/mkfs.ext4 -> 解出厂rootfs -> 2G swapfile
#       -> 装内核 -> API token 生成 -> fstab(UUID)
#       -> grub-install 双跑(i386-pc 到 MBR + x86_64-efi 到 ESP)
#       -> ESP fallback \EFI\BOOT\BOOTX64.EFI -> 完成提示
# 内核参数: aiinstall.autoreboot=1 完成后自动关机(自动化试装用)
# 幂等: 可重复运行(重跑覆盖同布局)
# v2: GRUB 步骤改用真 grub-install(修复手工 dd core.img 自写
#     early.cfg 导致的引导期 prefix 解析失败 bug); fstab/grub.cfg
#     的 root 落实为 UUID
# v3(I3): grub.cfg 控制台顺序修复 —— 默认项 console=ttyS0 console=tty0
#     (交互落 tty0, VMware 图形窗口用户可见可输入); 新增第二菜单项
#     '(serial console)' 保持旧顺序 tty0→ttyS0 供串口用户
# v4(W12): EFI/UEFI 双路径 —— 目标盘改双分区(ESP FAT32 512M 类型EF
#     + ext4 根, MBR/dos 布局保证 BIOS 嵌入位); grub-install 双跑
#     (i386-pc 与 x86_64-efi 各自 try/catch, 一种失败不阻塞另一种,
#     两者皆败才判安装失败); ESP 放 fallback \EFI\BOOT\BOOTX64.EFI
#     (无 NVRAM 场景 OVMF 亦可引导); fstab 增 ESP 行(vfat umask=0077);
#     安装时生成 /etc/aikernel/api-token(随机32hex, 600) 供
#     aikernel-api 远程 AI 接口鉴权
# v4.1(W12 修复): a) 补挂 ESP 到 /mnt/newroot/boot/efi (漏 mount 导致
#     grub-install x86_64-efi 报 "doesn't look like an EFI partition");
#     b) reboot/poweroff 改走 PATH(busybox applet 在 /bin, 原 /sbin/绝对
#     路径不存在 -> PID1 exit 127 -> 重启期 kernel panic)
# v5(P-36): ①确认问句 [y/N] 默认N 改 [Y/n] 默认Y——旧语义回车=取消=
#     cancel() 重启, 而 ISO 仍是首启设备 => 回车即回安装器循环(真机
#     发现⑤); 现回车=继续安装, 仅显式 n 取消。②用户可见串全部改
#     ASCII 英文——initramfs 阶段无 CJK 字体(内核内建字体 512 字形
#     上限, build-initramfs.sh 亦不打包字体/setfont), 中文在 tty0 渲染
#     为方块(真机发现⑥); 串口侧 UTF-8 锚点随之 ASCII 化(连动
#     w17j_boot.py: y/N→Y/n, 按回车→Press ENTER)。代码注释保留中文。
# ============================================================
AUTOREBOOT=0
case "$(cat /proc/cmdline)" in *aiinstall.autoreboot=1*) AUTOREBOOT=1;; esac

die() {
  printf '\n[!] Install failed: %s\n' "$*"
  printf '[!] Target disk may be in an intermediate state; re-running the installer repairs it (idempotent).\n'
  if [ "$AUTOREBOOT" = 1 ]; then sleep 3; poweroff -f; fi
  printf 'Press ENTER to reboot... '
  read x
  reboot -f
}

cancel() {
  printf '\nCancelled, no changes were made.\n'
  if [ "$AUTOREBOOT" = 1 ]; then sleep 2; poweroff -f; fi
  printf 'Press ENTER to reboot... '
  read x
  reboot -f
}

printf '\n'
printf '==================================================\n'
printf '   AIKernel Installer 0.1.0-alpha\n'
printf '   (busybox initramfs, BIOS+EFI)\n'
printf '==================================================\n'
cat /proc/version
printf '\n'

# ---- 1. 挂载安装介质(3轮重试, 防光驱注册竞态) ----
MEDIA=""
round=0
while [ -z "$MEDIA" ] && [ $round -lt 3 ]; do
  round=$(( round + 1 ))
  for dev in /dev/sr0 /dev/sr1 /dev/sr2; do
    [ -b "$dev" ] || continue
    if mount -t iso9660 "$dev" /media 2>/dev/null; then
      if [ -f /media/rootfs-factory.tar ] && [ -f /media/boot/bzImage ]; then
        MEDIA="$dev"; break
      fi
      umount /media 2>/dev/null
    fi
  done
  [ -n "$MEDIA" ] || sleep 2
done
[ -n "$MEDIA" ] || die "installation media not found (ISO with rootfs-factory.tar)"
printf 'Install media: %s\n' "$MEDIA"
printf '  - /media/boot/bzImage        OK (%s bytes)\n' "$(stat -c %s /media/boot/bzImage)"
printf '  - /media/rootfs-factory.tar  OK (%s bytes)\n' "$(stat -c %s /media/rootfs-factory.tar)"

# ---- 2. 扫描目标盘(排除安装介质自身/光驱/虚拟设备, >=6GiB) ----
MDEV="${MEDIA#/dev/}"
CANDS=""
for sysd in /sys/block/*; do
  d="${sysd##*/}"
  case "$d" in loop*|ram*|fd*|zram*|dm-*|md*|nbd*|rom*|sr*) continue;; esac
  [ "$d" = "$MDEV" ] && continue
  [ -e "$sysd/device" ] || continue
  sz=$(cat "$sysd/size" 2>/dev/null)
  [ -n "$sz" ] || continue
  gib=$(( sz * 512 / 1073741824 ))
  [ "$gib" -ge 6 ] || continue
  CANDS="$CANDS $d"
done
set -- $CANDS
N=$#
if [ "$N" -eq 0 ]; then die "no installable hard disk found (need >= 6GiB)"; fi
if [ "$N" -eq 1 ]; then
  TARGET="/dev/$1"
else
  printf '\nMultiple hard disks detected:\n'
  i=1
  for d in $CANDS; do
    model=$(cat /sys/block/$d/device/model 2>/dev/null | tr -s ' ')
    sz=$(cat /sys/block/$d/size)
    printf '  %d) /dev/%-10s %-20s %d GiB\n' $i "$d" "${model:-?}" $(( sz * 512 / 1073741824 ))
    i=$(( i + 1 ))
  done
  printf 'Select target disk number [1-%d]: ' "$N"
  read sel
  case "$sel" in ''|*[!0-9]*) die "invalid selection: $sel";; esac
  if [ "$sel" -lt 1 ] || [ "$sel" -gt "$N" ]; then die "invalid selection: $sel"; fi
  i=1
  for d in $CANDS; do
    [ "$i" = "$sel" ] && TARGET="/dev/$d"
    i=$(( i + 1 ))
  done
fi
case "${TARGET#/dev/}" in
  nvme*|mmcblk*) PART1="${TARGET}p1"; PART2="${TARGET}p2" ;;
  *)             PART1="${TARGET}1";  PART2="${TARGET}2" ;;
esac

# ---- 3. 一次 Y/n 确认(P-36: 默认 Y、回车=继续; 显式 n 才取消) ----
model=$(cat /sys/block/${TARGET#/dev/}/device/model 2>/dev/null | tr -s ' ')
[ -n "$model" ] || case "${TARGET#/dev/}" in
  vd*)    model="VirtIO Block Device" ;;
  nvme*)  model="NVMe Device" ;;
  sd*)    model="SCSI Disk" ;;
  *)      model="Unknown model" ;;
esac
sz=$(cat /sys/block/${TARGET#/dev/}/size)
gib=$(( sz * 512 / 1073741824 ))
printf '\n--------------------------------------------------\n'
printf 'Target    : %s (%s, %d GiB)\n' "$TARGET" "${model:-Unknown model}" "$gib"
printf 'Layout    : ESP(FAT32 512M) + ext4 root + 2G swapfile\n'
printf '            GRUB dual install (BIOS MBR + UEFI ESP)\n'
printf 'WARNING   : ALL DATA ON THE TARGET DISK WILL BE ERASED!\n'
printf '--------------------------------------------------\n'
printf 'Install to %s? [Y/n] ' "$TARGET"
read ANS
case "$ANS" in
  n|N) cancel ;;
  *) ;;
esac

# ---- 4. 分区: dos 布局, p1=ESP(type ef, 512MiB, bootable) p2=Linux ----
printf '\n[1/8] Partitioning %s (MBR: p1=ESP 512MiB type-ef bootable, p2=Linux rest)...\n' "$TARGET"
sfdisk "$TARGET" >/dev/null <<EOF
label: dos
start=2048, size=1048576, type=ef, bootable
type=83
EOF
[ $? -eq 0 ] || die "sfdisk partitioning failed"
i=0
while { [ ! -b "$PART1" ] || [ ! -b "$PART2" ]; } && [ $i -lt 20 ]; do sleep 1; mdev -s 2>/dev/null; i=$(( i + 1 )); done
[ -b "$PART1" ] || die "partition node $PART1 did not appear"
[ -b "$PART2" ] || die "partition node $PART2 did not appear"

# ---- 5. 格式化 ----
printf '[2/8] Formatting ESP %s (mkfs.vfat -F32, label=AIK-EFI)...\n' "$PART1"
/sbin/mkfs.vfat -F 32 -n AIK-EFI "$PART1" >/dev/null 2>&1
[ $? -eq 0 ] || die "mkfs.vfat failed"
printf '      Formatting ext4 %s (label=aikernel-root)...\n' "$PART2"
mkfs.ext4 -F -L aikernel-root "$PART2" >/dev/null 2>&1
[ $? -eq 0 ] || die "mkfs.ext4 failed"

# ---- 6. 解压出厂 rootfs ----
mkdir -p /mnt/newroot
mount -t ext4 "$PART2" /mnt/newroot || die "mount $PART2 failed"
printf '[3/8] Extracting factory rootfs (~2GB, may take minutes under TCG, please wait)...\n'
tar -xpf /media/rootfs-factory.tar -C /mnt/newroot
[ $? -eq 0 ] || die "rootfs extraction failed"
# 注意: /sbin/init 是绝对符号链接链(→/lib/systemd/systemd), 挂载点视角会逃逸出树;
# 检查树内真实二进制
[ -x /mnt/newroot/usr/lib/systemd/systemd ] || die "missing /usr/lib/systemd/systemd after extraction"
printf '      Extract done: %s files\n' "$(find /mnt/newroot -mindepth 1 | wc -l)"

# ---- 7. swapfile ----
printf '[4/8] Creating 2G swapfile...\n'
dd if=/dev/zero of=/mnt/newroot/swapfile bs=1M count=2048 2>/dev/null
chmod 600 /mnt/newroot/swapfile
mkswap /mnt/newroot/swapfile >/dev/null 2>&1 || die "mkswap failed"

# ---- 8. 内核 ----
printf '[5/8] Installing kernel -> /boot/vmlinuz-aikernel...\n'
mkdir -p /mnt/newroot/boot
cp /media/boot/bzImage /mnt/newroot/boot/vmlinuz-aikernel || die "kernel copy failed"

# ---- 9. API token(随机 32 hex, 600) ----
printf '      Generating /etc/aikernel/api-token (remote AI API auth)...\n'
TOKEN=$(od -An -N16 -tx1 /dev/urandom 2>/dev/null | tr -d ' \n')
[ ${#TOKEN} -eq 32 ] || TOKEN=$(hexdump -n 16 -v -e '/1 "%02x"' /dev/urandom 2>/dev/null | tr -d ' \n')
[ ${#TOKEN} -eq 32 ] || die "api-token generation failed"
mkdir -p /mnt/newroot/etc/aikernel
printf '%s\n' "$TOKEN" > /mnt/newroot/etc/aikernel/api-token
chmod 600 /mnt/newroot/etc/aikernel/api-token

# ---- 10. fstab(UUID) ----
UUID=$(blkid -s UUID -o value "$PART2" 2>/dev/null)
[ -n "$UUID" ] || die "blkid got no UUID for root partition"
PARTUUID=$(blkid -s PARTUUID -o value "$PART2" 2>/dev/null)
[ -n "$PARTUUID" ] || die "blkid got no PARTUUID for root partition"
ESPUUID=$(blkid -s UUID -o value "$PART1" 2>/dev/null)
[ -n "$ESPUUID" ] || die "blkid got no UUID for ESP"
# 内核无 initramfs 引导: root=UUID= 需读 fs(仅 initramfs 期可做), 必须用
# 内核原生可解析的 PARTUUID(MBR: <diskid>-02)
printf '[6/8] Writing /etc/fstab (root UUID=%s, ESP UUID=%s, cmdline PARTUUID=%s)...\n' "$UUID" "$ESPUUID" "$PARTUUID"
mkdir -p /mnt/newroot/boot/efi
mount -t vfat "$PART1" /mnt/newroot/boot/efi || die "mount ESP $PART1 failed"
cat > /mnt/newroot/etc/fstab <<EOF
UUID=$UUID / ext4 defaults 1 1
UUID=$ESPUUID /boot/efi vfat umask=0077 0 2
/swapfile none swap sw 0 0
EOF

# ---- 11. GRUB 双装: i386-pc -> MBR + x86_64-efi -> ESP (各自 try/catch) ----
printf '[7/8] Installing GRUB...\n'
mkdir -p /mnt/newroot/boot/grub
GRUB_BIOS_RC=1
GRUB_EFI_RC=1

printf '      [BIOS] grub-install --target=i386-pc -> %s MBR...\n' "$TARGET"
/sbin/grub-install --target=i386-pc --boot-directory=/mnt/newroot/boot "$TARGET" > /tmp/grub-bios.log 2>&1
GRUB_BIOS_RC=$?
if [ $GRUB_BIOS_RC -eq 0 ]; then
  printf '      [BIOS] OK\n'
else
  printf '      [BIOS] FAILED (rc=%d, EFI path not blocked), log tail:\n' "$GRUB_BIOS_RC"
  tail -5 /tmp/grub-bios.log | sed 's/^/        /'
fi

printf '      [UEFI] grub-install --target=x86_64-efi -> ESP...\n'
/sbin/grub-install --target=x86_64-efi --efi-directory=/mnt/newroot/boot/efi \
  --boot-directory=/mnt/newroot/boot --bootloader-id=aikernel --no-nvram \
  > /tmp/grub-efi.log 2>&1
GRUB_EFI_RC=$?
if [ $GRUB_EFI_RC -eq 0 ]; then
  printf '      [UEFI] OK\n'
else
  printf '      [UEFI] FAILED (rc=%d, BIOS path not blocked), log tail:\n' "$GRUB_EFI_RC"
  tail -5 /tmp/grub-efi.log | sed 's/^/        /'
fi
[ $GRUB_BIOS_RC -eq 0 ] || [ $GRUB_EFI_RC -eq 0 ] || die "grub-install both paths failed (bios rc=$GRUB_BIOS_RC, efi rc=$GRUB_EFI_RC)"

# ---- 12. ESP fallback: \EFI\BOOT\BOOTX64.EFI (无NVRAM时 OVMF 兜底路径) ----
if [ $GRUB_EFI_RC -eq 0 ]; then
  printf '      [UEFI] Placing fallback \\EFI\\BOOT\\BOOTX64.EFI...\n'
  mkdir -p /mnt/newroot/boot/efi/EFI/BOOT
  cp /mnt/newroot/boot/efi/EFI/aikernel/grubx64.efi /mnt/newroot/boot/efi/EFI/BOOT/BOOTX64.EFI \
    || die "ESP fallback BOOTX64.EFI copy failed"
fi

cat > /mnt/newroot/boot/grub/grub.cfg <<EOF
set default=0
set timeout=3
serial --unit=0 --speed=115200
terminal_input serial console
terminal_output serial console
# 默认项: ttyS0 先注册、tty0 收尾 => 交互控制台落在图形控制台(VMware 窗口可见可输入)
menuentry 'AIKernel 0.1.0-alpha' {
	linux /boot/vmlinuz-aikernel root=PARTUUID=$PARTUUID rw console=ttyS0 console=tty0 vga=791 ai.enabled=1 kunit.enable=0 lsm=ai
}
# 第二项: 旧顺序(tty0 先、ttyS0 收尾) => 交互落在串口, 供 -nographic/串口用户
menuentry 'AIKernel 0.1.0-alpha (serial console)' {
	linux /boot/vmlinuz-aikernel root=PARTUUID=$PARTUUID rw console=tty0 console=ttyS0 ai.enabled=1 kunit.enable=0 lsm=ai
}
EOF
sync
umount /mnt/newroot/boot/efi 2>/dev/null
umount /mnt/newroot
sync

# ---- 13. 完成 ----
printf '\n==================================================\n'
printf '   AIKernel installation complete!\n'
printf '   Target : %s (%s, %d GiB)\n' "$TARGET" "${model:-disk}" "$gib"
printf '   ESP    : %s FAT32 UUID=%s -> /boot/efi\n' "$PART1" "$ESPUUID"
printf '   Root   : %s  UUID=%s\n' "$PART2" "$UUID"
printf '   Boot   : BIOS(MBR)=%s  UEFI(ESP)=%s\n' \
  "$([ $GRUB_BIOS_RC -eq 0 ] && echo OK || echo FAIL)" \
  "$([ $GRUB_EFI_RC -eq 0 ] && echo OK || echo FAIL)"
printf '   Watchdog: softdog module + autostart installed (RuntimeWatchdogSec=15s)\n'
printf '\n'
printf '   Reboot into AIKernel; on first boot the AI guides you through setup.\n'
printf '==================================================\n'
if [ "$AUTOREBOOT" = 1 ]; then
  sleep 3
  poweroff -f
else
  printf 'Press ENTER to reboot... '
  read x
  reboot -f
fi
