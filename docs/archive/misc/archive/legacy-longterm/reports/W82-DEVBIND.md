# W82 V5.1 / V5.2 — USB 设备身份 + 绑定控制面

- 分支：`w82c-devbind〈工作分支〉main@efef15d〈基线分支〉` 拉出，未动 main）
- 提交：`21a445e feat(agent): W82 V5.1/V5.2 USB 设备身份 + 绑定控制面（device 四件）`
- 基线：220 工具 / 24 通道 / 9 域 / seed 237；`run_all` 56/56
- 结果：**224 工具 / 25 通道 / 9 域 / seed 241；`run_all` 57/57；audit CHECK PASS**
- 环境：L1 `⟨USER@HOST-1⟩`，Linux 6.8.0-138-generic，VMware 虚拟机

## 1. 能力面（通道 device，四件）

| 工具 | risk / D 级 | 作用 |
|---|---|---|
| `dev_list` | R / D0 | 枚举 `/sys/bus/usb/devices` 全部节点（设备+接口）：idVendor:idProduct、modalias、class、driver、driver_override、is_hub/is_root_hub、bNumInterfaces、bindable |
| `dev_identify` | R / D0 | 类别推断 hub/hid/storage/net/audio/other + 人话名称（sysfs product/manufacturer + 内置最小 ids 表）；认不出报 unknown/vendor-only |
| `dev_bind` | W2 / **D3** | `mode=override`（driver_override+bind）/ `mode=new_id`（new_id[+bind]）/ `mode=bind`；`action=unbind` 撤当前接口驱动。快照→写→读回→失败自动回滚 |
| `dev_restore` | W2 / **D2** | 按快照恢复原驱动与 driver_override，读回校验 |

设计要点：
- 绑定发生在**接口**（`1-1:1.0`）而不是设备（`1-1`）。用户传设备名时自动解析到唯一接口并从接口目录重读 driver/override，避免误写设备级 `usb` 驱动（会把整条设备解绑）。
- 硬拒绝：根 hub（usbN）、bDeviceClass=9、任一接口 class=9、多接口设备、目标驱动 hub/usb/usbfs、未注册驱动、非法 mode。
- 写约束：先在状态目录（root `/run/aik-device`，测试用 `AIKERNEL_DEVICE_DIR`）落快照才允许写；每次写记账+审计；写后读回；失败回滚并校验，回滚失败不粉饰。
- 测试缝：`AIKERNEL_USB_SYSFS_ROOT` 指向假 sysfs 树；非 /sys 假树才允许非 root 写，真实 `/sys` 仍要求 root。

## 2. 注册 6 处 + 锚点 + 生成物

1. `agent/ai/tools/tool_registry.h`：`TOOL_CH_DEVICE` 枚举
2. `agent/ai/tools/tool_registry.c`：`"device"` ↔ `TOOL_CH_DEVICE` 双向
3. `agent/ai/tools/executor.c`：include、`case TOOL_CH_DEVICE`、审计通道名
4. `agent/ai/shell/commands/cmd_tools.c`：`/tools` 通道展示名
5. `agent/ai/tools/gen_registry.py`：`CH_DEVICE`、`device_tools()`、SUB_MAP、锚点
6. `agent/ai/policy/ai_lease.c`：`dev_bind` 危险级 D3（dev_restore 保持 W2 默认 D2）

锚点同步：`EXPECTED_TOOL_COUNT 220→224`、`EXPECTED_TOOL_NAMES +4`、`EXPECTED_TOOL_NAMES_SHA256 f2b0b78c…`、`audit EXPECTED_TOOLS/SEED/SEED_KINDS`、`test_corpus_aliases 241/224`、各测试硬编码 220→224。
生成物：`tools.json`、`tools.openai.json`、`tools-sandbox.json`、`tool_catalog.txt`、`sme-seed-w51.jsonl`、`tools_report.txt`（gen_registry 单源重生成）。
另更新 `README.md`、`SOURCE-MANIFEST.json` 计数（未重算 `MANIFEST.sha256`，按前几棒惯例留到收口）。

## 3. 测试

新增 `agent/ai/tests/test_device_tools.c`（并入 `run_all`）：
- 默认非 root：纯函数 + 假 sysfs 树（复刻 L1 8 节点）+ 安全闸门 + 假树绑定失败/回滚/恢复；**105 checks 全过**。
- `--live` root：真 `/sys` 六步；**27 checks 全过**；硬编码只允许 1-1 = 0e0f:0003 / 单接口 / class=03 / 当前 usbhid，否则 REFUSE 零写。
- `test_lease.c` 增加 `dev_list/identify D0、dev_bind D3、dev_restore D2` 断言。
- 所有工具 JSON 输出用 `json.loads` 校验通过（无尾逗号）；测试内含 `,}`/`,]` 形状断言。

`run_all` 末尾 5 行：

```
PASS tests/test_tls_gateway.py
PASS audit_capabilities --check

SUMMARY: pass=57 fail=0
ALL PASS
```

`audit --check` 原文：

```
W75 CHECK PASS
objects=97 read_any=94/97 (96.9%) direct=87 (89.7%) semantic_structured=68 (70.1%) write=67/75 (89.3%) gaps=33 (P0=0 P1=13 P2=15 P3=5 closed=3) tools=224 domains=9 desktop=20 seed=241
```

## 4. 真机实测（证据目录 `~/aikernel-longterm/evidence/w82c/`）

准备：`sudo modprobe usb-storage`（仅为制造真实 probe 失败；结束后 `modprobe -r usb-storage`，模块状态复原）。所有步骤由 `sudo test_device_tools --live --emit <证据目录>` 真跑，原始命令/RC/JSON 逐步落盘。

### 步骤 1：dev_list 全量
`count=8`、`root_hubs=2`、`hubs=6`（2 根 hub + 2 根 hub 接口 + 1-2 + 1-2:1.0）；含 `usb1/usb2/1-0:1.0/2-0:1.0/1-2/1-2:1.0/1-1/1-1:1.0`，`1-1:1.0 driver=usbhid`。证据 `01-dev_list.json`。

### 步骤 2：dev_identify 1-1
`class=hid`、`ids=0e0f:0003`、`human_name=VMware Virtual USB Mouse（VMware）`、`confidence=exact`、`bindable=true`。证据 `02-dev_identify.json`。

### 步骤 3：撤驱动（dev_bind action=unbind）
原始读回（`03-unbind.json`）：

```
driver_before = usbhid
writes        = usbhid/unbind value=1-1:1.0 rc=0 errno=0
readback      = driver=null, bound=false, device_node_exists=true, iface_node_exists=true
```

sysfs 侧 `readlink /sys/bus/usb/devices/1-1:1.0/driver` 为空；设备节点 `1-1` 仍在。

### 步骤 3b：回到已绑定基线（为步骤 4 提供原驱动）
重新 `mode=bind` 到 usbhid，读回 usbhid（`03b-rebind-baseline.json`）。

### 步骤 4：故意绑错 → probe 失败 → 自动回滚

4a `mode=override`（任务指定）：本内核 **没有 driver_override 属性**（`ls /sys/bus/usb/devices/1-1:1.0/driver_override` 不存在），工具 fail-closed：

```
error_code=override_unsupported, changed=false, writes=[], driver_before=usbhid
```

4b 等价的强制错绑 `mode=new_id`（本任务书允许 override 或 new_id）：向 `usb-storage/new_id` 写 `0e0f 0003` 强制匹配，probe 失败，自动回滚。原始读回（`04b-newid-wrong-bind.json`）：

```
driver_before = usbhid, target=usb-storage
writes:
  usbhid/unbind          rc=0  errno=0
  usb-storage/new_id     rc=0  errno=0   value=0e0f 0003
  usb-storage/bind       rc=-1 errno=6   No such device or address
  usb-storage/remove_id  rc=0  errno=0
  usbhid/bind            rc=0  errno=0
readback:
  driver=usbhid, bound=true, device_node_exists=true, iface_node_exists=true,
  input_devices=[VMware VMware Virtual USB Mouse], input_device_count=1, input_ok=true
rollback: attempted=true, ok=true, message="已恢复到 usbhid"
error_code: probe_failed
```

### 步骤 5：绑回原驱动
先撤到未绑定（`05a`），再 `dev_bind 1-1 usbhid mode=bind`（`05b`）：

```
driver_before = null
writes        = usbhid/bind value=1-1:1.0 rc=0
readback      = driver=usbhid, input_devices=[VMware VMware Virtual USB Mouse],
                input_device_count=1, input_ok=true
```

`/dev/input/by-id/` 仍可见 `usb-VMware_VMware_Virtual_USB_Mouse-event-mouse` 与 `-mouse`。

### 步骤 6：hub 与其他设备未受影响
受保护节点 `usb1/usb2/1-0:1.0/2-0:1.0/1-2/1-2:1.0` 前后签名逐字一致（`07`/`07b`）：

```
usb1 driver=usb;bDeviceClass=09;override=absent
usb2 driver=usb;bDeviceClass=09;override=absent
1-0:1.0 driver=hub;bInterfaceClass=09;override=absent
2-0:1.0 driver=hub;bInterfaceClass=09;override=absent
1-2 driver=usb;bDeviceClass=09;override=absent
1-2:1.0 driver=hub;bInterfaceClass=09;override=absent
```

实验后 `10-post-sysfs.txt`：8 节点不变，`1-1:1.0 driver=usbhid`，鼠标输入节点在；`usb-storage` 已 rmmod，`/sys/bus/usb/drivers/usb-storage` 消失。

## 5. 偏差与未做到

1. **`dev_unbind` 未单独注册成第 5 件工具**：任务表明确「四件工具」，撤驱动能力并入 `dev_bind` 的 `action=unbind`（D3，同样先快照/读回）。实测步骤 3 用该路径完成。
2. **override 模式在 L1 内核不可用**：6.8.0-138-generic 没有 USB `driver_override` 属性（工具 fail-closed，零写）。任务指定的 override 步骤如实记录为 `override_unsupported`；随后用任务允许的 `new_id` 完成「强制错绑 → 真实 probe 失败（ENXIO）→ 自动回滚 usbhid」。
3. **临时加载 `usb-storage` 模块**：仅为让错绑目标驱动存在；实验后已 `modprobe -r` 复原。未装包、未改内核、未重启、未碰 PCI/生产 VM。
4. **MANIFEST.sha256 未重算**：与 W82 V4.4/V4.5 两棒一致，留待收口波统一重算源码清单。

## 6. 证据文件

`00-pre-sysfs.txt`、`00-preflight-sysfs.txt`、`01-dev_list.json`、`02-dev_identify.json`、`03-unbind.json`、`03b-rebind-baseline.json`、`04a-override-attempt.json`、`04b-newid-wrong-bind.json`、`05a-unbind-before-rebind.json`、`05b-rebind-usbhid.json`、`06-dev_list-after.json`、`07-protected-hubs-before-after.txt`、`07b-protected-hubs-after.txt`、`08-audit.log`、`08-audit-full.log`、`09-live-run.log`、`10-post-sysfs.txt`、`state/snapshots/1-1.json`。
