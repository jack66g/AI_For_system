# K2-FULL — K2 轨（内核处置）编年史·逐字合并本

> 生成：2026-11-09 · DOCMERGE 域 3（K1–K3 内核适配轨）纯宿主文档合并。
> 本文件由 4 份原件逐字合并而成：除本头部、目录与节间分隔行外，正文一字未改。
> 原件已归档：work/refactor/archive/docs-merged-20261109/K/（文件名不变）。
> K2 无 SURVEY 原件（摸底依赖 K1-SURVEY 与 KERNEL-AUDIT-REPORT），故无附录节。
> 验证记录（节数=原件数、逐字抽查、字节数）见 DOCMERGE-K-REPORT.md / DOCMERGE-K-PROGRESS.md。

## 执行摘要（数字抄自原文；勘误以轨内最新记载为准）

- K2（2026-11-04→05，内核处置轨）：按 KERNEL-AUDIT-REPORT §4 清单逐项处置 K1 发现；用户拍板 D-K2-1：护城河口径=「语义等价 + 零 AI 机器码/符号/可调用面」，UAPI 声明层（~46B）豁免并文档化。
- K2a（内核 #63）：正典 3 处入册（MANIFEST 169→172 全绿）；F1/F2/K1B-23 三修复（F1 rev1 被 A/B 当场打回、rev2 全 payload 前置构建）；B 侧 8 引导 F1=0/F2=0（A 侧 12/14 与 27 发）；KUnit 7 套件 57/57×2；回滚演练识破 cp -p 假演练重做；收口 commit 18911ed + tag k2-kernel-fixes。
- K2b（内核 #64）：Med 4 条 + nice 立项双根因修复（真根因=decision_id 在 handler 后才分配→快照环恒空、rollback 假成功）+ Low 13 条清零（9 修 + 4 论证不改）；A/B 差分决定性（sw2=60/nice2=0 全回；SENSE nobody EPERM；infer 泄漏 1200×4KB→0）；KUnit 64/0×2；run_all 58/59（环境条件项）；收口 commit a7be37d + tag k2b-hardening。
- K2c（出厂整合）：#63 入位 + ISO alpha.15.1（330,049,536B，md5 d187b1c8879d3f56961d0e12c979aa7b）四阶段 install 6/6 + diskboot 12/12 + contentcheck 72/72 + deskcheck 23/23 全绿；护城河门 M1-M5（轻量静态版）固化进 ISO 脚本；qsmoke-alpha15_1 派生（EXPECT 仅两锚换代，机器验证）；新发现 #63 拒载 #62 代模块（BTF 非确定的出厂面后果）→ 16 模块 objcopy 去 .BTF（备份+台账+softdog 新门）；事故三条如实（refresh 删件即刻恢复+整改、aik-sudo 失效、deskcheck 顺序误排重跑）。
- 追记纠错（K2-LOG 2026-11-06，W-RUNALL 复核、主会话亲验）：历史「run_all 59/59」实为 L1 宿主形态瞬态绿（90/97=92.8%）；工厂形态实测 89/97=91.8% 仍败 → 拍板 audit 校准（6 by-design + TIME-02 标 n/a）+ smartctl 出厂补件，随 alpha.15.3 落地。

## 目录（时间序；各节为原件全文逐字收录）

- §1 K2A-REPORT.md（2026-11-04）— 正典入册 + 三条 High 修复（#63）+ A/B 验证
- §2 K2B-REPORT.md（2026-11-05）— 内核侧 Med/Low 批量处置（#64）+ 行为 A/B
- §3 K2C-REPORT.md（2026-11-05）— #63 出厂整合：ISO alpha.15.1 + qsmoke 换代 + 护城河门固化
- §4 K2-LOG.md（2026-11-04→06）— K2 执行日志（含 2026-11-06 追记纠错）

---

## §1 K2A-REPORT.md（2026-11-04 · 原件全文逐字收录）

# K2A 报告：正典入册 + 三条 High 修复（内核 #63）+ A/B 验证

> 2026-11-04 · K2a 实现智能体 · 依据 KERNEL-AUDIT-REPORT §1/§4 处置清单 P0×2 + P1×2
> 红线遵守：**#62 树（~/linux-6.18.39）全程只读**（收工复核 bzImage md5=`a667e916…` 不变、
> 三修复位点源文件 md5 与开工前逐位一致）；修复全部落在拷贝树 `~/linux-k2`；破坏性只在
> qemu（qcow2 overlay，基底盘零接触）；未碰 .138；未 git commit（仓库改动留验收）；
> L1 磁盘全程 ≥14G avail（收工 18G，红线 8G 未触）。
> 产物与证据：L1 `~/aik-k2a/`（bzImage×2 + System.map×2 + vmlinux.kasan63 + patches/ +
> matrix/ 全部串口日志 + rev1-evidence/）；进度台账 `K2A-PROGRESS.md`。

---

## 0. 一页结论

| 项 | 结果 |
|---|---|
| **正典 3 处入册** | ✅ cgroup_subsys.h / samples/Kconfig / samples/Makefile 入 overlays，MANIFEST 169→**172 全绿**（旧 169 行逐字节稳定），README 计数漂移（168/169）一并修正（172） |
| **F1（K1c-F1 sched UAF）** | ✅ 修复（rev2=全 payload 前置构建）；**B 侧 8 引导 0 复发**（A=14 引导 12 中）。**rev1 只前置 prev 字段被 B 侧当场打回**（next 悬挂读仍触发 UAF）——A/B 方法论的直接战果，根因认识已修正 |
| **F2（K1c-F2 seccomp GFP_KERNEL）** | ✅ GFP_KERNEL→GFP_ATOMIC（最小 diff）；B 侧 **systemd 引导 ×2 + 全服务装过滤器窗口 sleeping 0 发**（A=3 引导 27 发），seccomp 钩子出现于栈 **0 次** |
| **K1B-23（回滚临界区）** | ✅ 锁内只拷贝快照、restore 回调移出临界区（两函数同修）；rollback rc=0、invalid-context 前后全 0、LSM/policy 功能零回归（A/B 同序列对照逐值一致） |
| **KUnit** | ✅ 7 套件 **57/57 测试全过 ×2 引导**（0 fail 0 skip；dmesg 口径 ok 行 64=57+7 套件摘要） |
| **回归** | ✅ #63-plain 盘启全 systemd：banner `#63`、lsm=ai,bpf、AIKernel init 正常、/proc/ai/status 活；✅ grub 默认引导装机 #62 成功至用户态 |
| **回滚演练** | ✅ 三 patch 逐个 revert 后均 `rc=0 重编通过`（产物 md5 各异=真实重编；cp -p 保 mtime 的假演练坑已识别并重做）；末态树与正典回贴一致 |
| **正典保真** | ✅ 修后 overlays 172 文件 vs ~/linux-k2 **0 不一致**；repo AIKernel vs 树 **零源码漂移**；apply-overlays.sh 空靶试跑 172 verified；#63-kasan 即「tar+正典重解」构建（端到端验证正典可重建出修复内核） |
| **新发现（登记）** | ⚠️ rollback `all` 后 **sched.nice 实际未恢复**（nice2=5）——A 侧（未修复内核）同序列**同样 =5**：#62 既有行为非本次回归（快照 pre=参数表全局 cur 语义 + pid1 场景），建议 K2 后续立项 |

## 1. 布局侦察结论（决定正典策略）

- **`~/aikernel-repo-alpha11/AIKernel/` 镜像存在**（与 K1 预期相反）：`diff -rq` 证明
  repo AIKernel vs #62 树内 AIKernel **零源码漂移**（差异全部是树内构建产物 Only-in-tree）。
  K1CD 的 KASAN 重建配方正是 `cp repo/{AIKernel,agent}`，且以该源复现出 F1/F2——仓库镜像
  与 #62 同构有双重实证。**结论：无需「AIKernel 收编仓库」提案**；本任务把 F2/K1B-23
  修复文件同步回 repo AIKernel/（与 F1 同步 overlays 同理），K2 后续无遗留动作。
- **#62/#63 版本号机制**：EXTRAVERSION 空、无 localversion*、无 .scmversion、
  CONFIG_LOCALVERSION=""+AUTO=y；UTS 串里 `#62` 来自 **.version 构建计数**（实测 =62）。
  #63 采用 `KBUILD_BUILD_VERSION=63` 环境变量（确定性；注意覆盖 buildenv.sh 里的 =1）。
- 树内 agent/ 为 W78 旧副本、repo 为现役——**不影响 bzImage**（K1CD 同法实证）；正典重建
  kasan 树需 cp repo agent/（顶层 Kconfig source "agent/Kconfig" 依赖，本次实证踩坑）。

## 2. 正典 3 处入册（重建保真前提，先做）

- 以 **#62 树内实文为准** `cp -p` 拷入 `kernel-overlays/`（树只读）：
  `include/linux/cgroup_subsys.h`（`#if IS_ENABLED(CONFIG_AIKERNEL_CGROUP) SUBSYS(ai)`）、
  `samples/Kconfig`（`source "samples/ai/Kconfig"`）、`samples/Makefile`
  （3 行 `obj-$(CONFIG_SAMPLE_AI_*) += ai/`）——三者原均不在 overlays（全新条目）。
- **MANIFEST.sha256：169→172 条，`sha256sum -c` 172/172 全绿**；旧 169 行逐字节稳定
  （diff 证明）；条目按路径 LC_ALL=C 排序插入。最终自哈希
  `1c2bd30484d06f562a347681d48ba88c94ef4a03b5fee42cff4d705bc4e8e538`。
- README.md：总计数 168→**172**、`include/` 6→8、`samples/ai/` 5→`samples/` 7，并加入册
  说明段（注明 K1a/K1cd 发现与「重建静默缺 ai cgroup 控制器与 SAMPLE_AI 接线」的风险）。
- 仓库改动（git 未 commit，留验收）：`M {MANIFEST, README, kernel/sched/core.c,
  AIKernel/security/ai_lsm_telemetry.c, AIKernel/core/ai_policy_safety.c}` +
  `?? {cgroup_subsys.h, samples/Kconfig, samples/Makefile}`（后三者 + 前者 core.c 见 §3）。

## 3. 三条 High 修复（拷贝树 ~/linux-k2，最小 diff，patch 留档）

拷贝法：`cp -a ~/linux-6.18.39 ~/linux-k2`（7.3G）→ 备份 .config（md5 `04973337…` =
repo/.config = K1a config-from62 三方一致）→ `make -C mrproper`（清 177 个被标注 .o 与
全部旧产物，7.3G→1.8G；只在拷贝树）→ .config 回填 → `KBUILD_BUILD_VERSION=63` 构建。

### 3.1 F1（P0）`kernel/sched/core.c:7026` 遥测块 — rev2 patch（`patches/k2a-F1-sched-core.patch`）

```diff
 		trace_sched_switch(preempt, prev, next, prev_state);
+#ifdef CONFIG_AIKERNEL_SCHED
+		/* AIKernel K2a (K1c-F1 fix, rev2): build the whole payload BEFORE
+		 * context_switch(). After switch_to() returns, this code executes
+		 * in the resumed task's stale frame: `prev` is rebound to `last`
+		 * (the task just switched away from), while `next`, `cpu` and
+		 * `prev_state` are that frame's own stale locals -- `next` may
+		 * point at a task_struct long since RCU-freed (KASAN
+		 * slab-use-after-free; rev1 kept the next_* reads after the
+		 * switch and still tripped on #63). Fill every prev/next field
+		 * here where both tasks are pinned; only the ring emit stays
+		 * after the switch, as before. */
+		struct ai_sched_switch_payload ai_sw;
+		ai_sw.type = AI_SCHED_CTX_SWITCH;
+		ai_sw.prev_pid = task_pid_nr(prev);
+		ai_sw.next_pid = task_pid_nr(next);
+		ai_sw.prev_prio = prev->prio;
+		ai_sw.next_prio = next->prio;
+		ai_sw.prev_state = (u32)prev_state;
+		ai_sw.cpu = cpu;
+		strscpy(ai_sw.prev_comm, prev->comm, TASK_COMM_LEN);
+		strscpy(ai_sw.next_comm, next->comm, TASK_COMM_LEN);
+#endif
 		/* Also unlocks the rq: */
 		rq = context_switch(rq, prev, next, &rf);
 #ifdef CONFIG_AIKERNEL_SCHED
-		{
-			struct ai_sched_switch_payload sw;
-			sw.type = AI_SCHED_CTX_SWITCH;
-			sw.prev_pid = task_pid_nr(prev);		/* 悬挂读 */
-			sw.next_pid = task_pid_nr(next);		/* 悬挂读 */
-			sw.prev_prio = prev->prio;			/* 悬挂读 */
-			sw.next_prio = next->prio;			/* 悬挂读 */
-			sw.prev_state = (u32)prev_state;		/* 陈值 */
-			sw.cpu = cpu;					/* 陈值 */
-			strscpy(sw.prev_comm, prev->comm, TASK_COMM_LEN);	/* 悬挂读 */
-			strscpy(sw.next_comm, next->comm, TASK_COMM_LEN);	/* 悬挂读 */
-			ai_telemetry_sched_switch(AI_SEV_NORMAL, &sw, sizeof(sw));
-		}
+		ai_telemetry_sched_switch(AI_SEV_NORMAL, &ai_sw, sizeof(ai_sw));
 #endif
```

**根因再认识（rev1→rev2，如实）**：K1CD 把 A 侧 `mov 0x6c(%rbx)` 归因为「切后读 prev->prio」。
B 侧 run2 在 rev1（prev 三字段已前置）上**仍复现** `slab-use-after-free in __schedule+0xb1c`，
addr2line=`core.c:7049 sw.next_pid = task_pid_nr(next)`、objdump=`mov 0x5d0(%rbx)`+`__asan_load4`。
真正的机制：`switch_to(prev,next,prev)` 返回后代码在**被唤醒任务的旧栈帧**继续，`prev` 已被
宏重绑为 `last`（鲜活），而 **`next`/`cpu`/`prev_state` 是旧帧自己的局部量——`next` 指向该任务
上次被切走时的 next，早已退出并被 RCU 释放**。A 侧 0x6c 命中实为 `next->prio`（与 prev->prio
同偏移）。rev2 = 全字段在**外切帧**（prev/next 均 pinned、语义正确）构建 payload，切后仅剩
ring 发射（发射点与原实现一致；记录内容从「last 与悬挂 next 的混合」变为**同一外切事件的
prev→next 对**——比原实现语义更正确）。已排查其余 post-switch 读：core.c:5367 hook 在
context_switch 入口只计数不解引用；sched/ext.c 钩子未编入（REDUCED 口径）；别处无。
rev1 证据归档 `~/aik-k2a/rev1-evidence/`（含 run2 KASAN 全文与 rev1 双 bzImage）。

### 3.2 F2（P0）`AIKernel/security/ai_lsm_telemetry.c:143` — patch（`k2a-F2-seccomp-gfp.patch`）

```diff
-	/* 过滤器安装为进程上下文低频路径，允许一次性分配（失败则只记头部） */
-	p = kmalloc(emit_len, GFP_KERNEL);
+	/* K2a 修复 K1c-F2：调用点在 do_seccomp 持 sighand 自旋锁+关中断的
+	 * 原子上下文，GFP_KERNEL 可睡眠（KASAN 矩阵实锤 3 引导 27 发
+	 * sleeping function 报警）；改 GFP_ATOMIC，分配失败仅丢本条遥测样本。 */
+	p = kmalloc(emit_len, GFP_ATOMIC);
```

方案选择：**单字 GFP_ATOMIC 为最小 diff**（预分配/栈拼 chunk 方案 diff 更大且失败路径语义
要重设计）；分配上限 233B、失败仅丢样本（遥测面允许），B 侧 systemd 全服务装过滤器窗口
0 发证有效。原注释「允许一次性分配」的错误假设已一并纠正。

### 3.3 K1B-23（P1）`AIKernel/core/ai_policy_safety.c` 两函数 — patch（`k2a-K1B23-rollback-lock.patch`）

```diff
 int ai_policy_safety_rollback_decision(...)
 {
 	unsigned long flags;
 	struct ai_safety_snapshot *s = NULL;
+	struct ai_safety_snapshot snap;
 	...
+	/* K2a 修复 K1B-23：临界区内只拷贝快照，restore 回调移出临界区执行 */
+	snap = *s;
 	s->decision_id = 0;
 	ai_safety_snap_count--;
 	spin_unlock_irqrestore(&ai_safety_lock, flags);
-
-	if (restore) {				/* 原实现：锁内执行任意 apply */
-		for (k = 0; k < s->n; k++)
-			restore(s->params[k].param_index, ...);
-	}
+	if (restore) {
+		for (k = 0; k < snap.n; k++)	/* 锁外执行 */
+			restore(snap.params[k].param_index, ...);
+	}
```
`rollback_all` 同修：锁内一次性取 `n/head` 定界 + **逐槽锁内浅拷贝（快照 ~152B 栈变量）→
解锁后 restore**（全环 64 槽栈拷 9.7KB 不可行故逐槽；逆序=最新先回滚、环窗口按拷贝时刻
定界、末段 memset 清环——语义全部保持；不引入分配失败路径）。结构依据：
`AI_SAFETY_SNAPSHOT_PARAMS=8`、`AI_SAFETY_SNAPSHOT_MAX=64`。
**为何安全**：原实现 restore 在锁内执行，任何 apply 若再取 ai_safety_lock 必死锁——即
apply 集从不依赖该锁，移出锁外只解除原子上下文约束，不改变锁序。

### 3.4 构建产物（双内核）

| 内核 | 源 | config | md5（bzImage） |
|---|---|---|---|
| **#63-plain** | ~/linux-k2（in-tree，增量） | #62 .config 原样（olddefconfig 无变化） | `7232788db77843584f35bc2a736f0c29` |
| **#63-kasan** | ~/linux-k2k（**tar 重解 + apply-overlays(172 含修复) + cp repo {AIKernel,agent}**=正典重建实证） | K1CD config-kasan 同口径（KASAN_GENERIC+OUTLINE+VMALLOC、DEBUG_ATOMIC_SLEEP、PROVE_LOCKING、DEBUG_INFO_REDUCED、AI 面 #62 全开），置于 O=/.config | `2f4946ab8508a21113353868159a94b4` |

System.map：plain `e7839325…` / kasan `6fdbfbf7…`；vmlinux.kasan63 留档（196M，后续定位用）。
两构建各仅 1 条 objtool `do_machine_check … .noinstr.text` 告警——上游既有噪声（#62 族构建
同在），与本三修无关。构建日志/olddef/config 留档 ~/aik-k2a/。
**正典同步**：修后 `kernel/sched/core.c`（rev2）→ overlays + MANIFEST 重算（core.c 哈希
`c867f12e→245c1efc`，172 仍全绿）；F2/K1B-23 两文件 → repo AIKernel/。终态三向一致：
overlays = linux-k2 = linux-k2k（构建时快照），AIKernel repo = 树（零源码漂移复核）。

## 4. A/B 验证矩阵（A 证据=K1CD 报告引用；B=本次全新跑，rev2 内核）

| 指标 | A 侧（#62-kasan，K1CD） | **B 侧（#63-kasan，本次）** | 判定 |
|---|---|---|---|
| **F1 slab-use-after-free in __schedule** | **14 引导 12 中**（kunit 2/2、fuzz 2/2、proc 3/3、c4 2/2、slub 3/5） | **8 引导 0 中**（kunit×2、fuzz、slub、c4、procsys、proc、abnice；串口全量流+k1c 同签名 grep） | **修复生效** |
| — 其中 abnice 同序列对照 | —（A 侧无此形态） | A 内核（K1CD bzImage.kasan）同测试 `__schedule+0xaf0` 照发（badcnt=1）；B 侧 0 | **同机同序列因果闭环** |
| **F2 sleeping in invalid context** | **3 systemd 引导 27 发**（journald/md-udevd/networkd 装过滤器各一发） | **0 发**；systemd 引导 ×2（procsys/proc）+ init=/bin/sh ×6；`ai_telemetry_seccomp_filter` 出现于任何栈 **0 次** | **修复生效** |
| KUnit | 7 套件 57/57 ×2 | **7 套件 57/57 测试 ×2**（0 fail 0 skip；dmesg ok 行 64=57+7 摘要；串口流有控制台交错丢行，以 dmesg pull 为准） | **无回归** |
| netlink fuzz-lite | 22,000 帧 0 解析面错误 | 22,000 帧 0（fuzz 引导；fuzzer=tools.vfat 注入，弃串口推二进制） | 无回归 |
| slub_debug=FZP | 6,600 帧 0 独立发现 | 6,600 帧 0 | 无回归 |
| /sense×1000 | 1000/1000（484s） | **1000/1000**（1009s） | 无回归 |
| LSM rules 七形态 | 全按 B-117 规格 | **判定逐一与 A 相同**（§5.1） | 无回归 |
| policy/rollback | rc=0、invalid-context 0→0 | **rc=0**（proc+c4 各一遍）+ dmesg `policy rollback 'all'`；invalid-context 全 0、rb_bugcnt/sleepcnt/kasancnt=0、DMESG-BAD=0 | **K1B-23 修复且无回归** |

**B 侧 boot 形态覆盖**（对齐原触发形态）：kunit.enable=1 ×2、fuzz 22k 帧、slub FZP 6.6k 帧、
c4（-smp 2 定向回滚）、**systemd 全启 ×2**（F2 触发窗口=服务装 SystemCallFilter）、abnice
（K1B-23 定向+对照）——共 8 次，串口全量日志在 `~/aik-k2a/matrix/run*/`。
lockdep 说明（沿 K1CD 口径）：PROVE_LOCKING 在场；因 B 侧无 taint（F1 已修），lockdep
不再被 `Disabling lock debugging due to kernel taint` 关闭，全引导窗口有效，锁序报告 0 条。

## 5. smoke 与功能面证据（B 侧 proc 引导为主）

### 5.1 /proc/ai 面（与 A 侧 K1CD take-2 判定对照）
- `/sense?what=status&limit=1500` ×1000 全 200；其余 what（telemetry/decisions/control/
  latency/hitrate/chains）全 200；:8000/:8091/:8761 health 全 200；/tools 计数 **230**（=出厂）。
- **LSM rules 七形态**：LEGAL rc=0（effective 2/64，规则原文回读一致）｜BADLINE rc=1 EIO｜
  BADPATH rc=1 EIO｜FILL64 rc=0（64/64）｜FILL65 rc=1 不截断｜17KB 行 rc=1 EINVAL（tr 4KB
  管线语义与 A 相同；单次 write(2)>16KB 的 E2BIG 精确复核仍留 K2，与 A 同）｜NOCOMMIT
  staged 丢弃（STATE2：rejected=6 **与 A 同值**、commits=2）｜CLEAR rc=0。
- think rc=0；decision/stats 挂点活着（sched_vruntime queries=102、oom_badness 7/6 等）。
- apic POST /act 401×5——**与 A 侧一致**（用户态 apic 既有行为，非内核面，维持 K1CD 结论）。

### 5.2 回滚功能（K1B-23 修复后必须不回归——三处证据）
1. proc 引导：12 条 netlink ACT（含 mm.swappiness 域扫、sched.affinity 快照）→ `echo all >
   rollback` → **rc=0** + dmesg `policy rollback 'all'`，DMESG-BAD=0。
2. c4 引导（-smp 2）：affinity+nice 快照（dmesg `policy act … executed=1 failed=0` ×2）→
   rollback rc=0 → post_rb_bad=0、rb_bugcnt=0、rb_sleepcnt=0、rb_kasancnt=0。
3. **abnice A/B 同序列对照**（判定「既有 vs 回归」）：nice 0→ACT 5→rollback rc=0→
   **nice2：A=5、B=5**；affinity 全程 0,1：A=B。回滚行为逐值一致=无回归；见 §7 新发现。

## 6. 回归与回滚演练

- **#63-plain 盘启**（-kernel bzImage.plain63 + alpha15 装机盘，systemd 全启，10.4min）：
  banner `Linux version 6.18.39 … #63 SMP PREEMPT_DYNAMIC`；cmdline 含 `lsm=ai,bpf`；
  AIKernel dmesg 54 行（init 序列正常）；/proc/ai/status 活（runtime_state=2、telemetry
  2CPU×256KB、drainer active、decide v1、emitted/dropped 计数流动）；F1/F2 签名 0。
- **grub 选 #62 演练**：不带 -kernel 让装机 grub 自选默认 → banner `#62 SMP`
  （`jack66g@⟨VM-1⟩` 构建=装机内核）→ 引导至用户态 ✓。
- **三 patch 逐个 revert 重编**（`revert-drill.log`）：
  `base(7232788d) → rev-F1(510bde21) → re-F1(dd8a4da4) → rev-F2(24fa8cb9) → re-F2(67a0074a)
  → rev-K1B23(274fbc40) → restored(bb403078)`，**每步 rc=0、bzImage ready、重编步骤=8**（md5
  各异=真重编）。第一轮演练曾全部 md5 不变——`cp -p` 保留旧 mtime 使 make 视为最新（假演练），
  识别后加 touch 重做；此坑登记运维教训。restored 与 7232788d 不逐位=本工具链非确定
  （K1a 元发现 A≠A2，BTF/pahole/build-id），语义等价口径下接受。

## 7. 新发现与诚实声明

1. **新发现（#62 既有，非本次修复引入）**：`rollback all` 后 sched.nice 未实际恢复
   （abnice A/B 均 nice2=5）。机制初判：快照 `pre = READ_ONCE(p->cur)` 是**参数表全局
   当前值**而非目标任务当前 nice（TASK 域参数跨 pid 语义本就近似，K1B Med-2 同族）+
   pid1 场景 apply/回读链路待细查；affinity 全程 0,1 与 A 侧 K1CD 观测一致（pid1 语义）。
   建议 K2 后续立项（含「pre 取目标任务实际值」方案评估）。
2. **F1 根因修正**：K1CD 对 A 侧 0x6c 读的 prev/next 归因方向有误（本报告 §3.1 已修正）；
   A 侧 12/14 计数与触发面结论不受影响。教训（与 K1-LOG「接续时先复核前棒数字」同族）：
   **符号级定位要同时给出寄存器-任务绑定证据，prio 偏移 0x6c 对 prev/next 同构不可区分**。
3. 仓库改动未 commit（8 个文件，git status 见 §2/§3.4），留用户验收；MANIFEST/README/
   overlays 三新文件 + core.c 修复 + AIKernel 两修复即正典新态。
4. 观测口径：KTAP 计数以 dmesg pull 为准（串口流有 printk 交错丢行，串口口径 45-49 行
   偏低系丢失非失败）；矩阵驱动 dmesg pull 偶发 base64 CRC 失败（printk 交错），fallback
   串口计数；`invalid context` 字样命中全部为自探测命令回显（逐条核过），内核真发 0。
5. 未覆盖（沿 K1）：sched_ext 钩子仍未进 KASAN 压测（REDUCED→BTF→SCHED_CLASS_EXT 关）；
   重载长稳留后续；真机未测。

## 8. 磁盘账（df -h / Avail）

| 时点 | Avail | 事件 |
|---|---|---|
| 开工 | 26G | — |
| 拷树后 | 18G | linux-k2 7.3G（后 mrproper→1.8G，回 24G） |
| plain+kasan 双构建中 | 14G | k2k 源树 1.7G + kasan-build 2.4G |
| 收工清理后 | **18G** | 删 linux-k2k + kasan-build + 矩阵 qcow2/tmp；留 vmlinux.kasan63 196M |

留存：`~/linux-k2`（plain 树含产物 7.2G，任务书要求保 plain 产物）+ `~/aik-k2a` 321M
（bzImage×2、System.map×2、vmlinux.kasan63、config×2、patches/、matrix/ 全串口、
rev1-evidence/、drill 日志）。

## 9. 复现要点

```bash
# 正典（已入册，可直接重建）
cd ~/aikernel-repo-alpha11/kernel-overlays && sha256sum -c MANIFEST.sha256   # 172 全绿
# #63-kasan 重建（本报告即此法构建）
tar -xJf ~/linux-6.18.39.tar.xz -C <新树> --strip-components=1
bash ~/aikernel-repo-alpha11/build/apply-overlays.sh <新树>
cp -a ~/aikernel-repo-alpha11/{AIKernel,agent} <新树>/
cp ~/aik-k2a/config-kasan <O>/.config && cd <新树>
. ~/aik-k1a/buildenv.sh && export KBUILD_BUILD_VERSION=63
make O=<O> olddefconfig && flock /tmp/aik-build.lock make O=<O> -j8 bzImage
# B 矩阵（阶段：kunit|proc|procsys|fuzz|slub|c4|abnice；K2A_KERN 覆盖内核）
python3 -Bu ~/aik-k2a/k2a_matrix.py <stage>
python3 -I ~/aik-k2a/k2a-aggregate.py        # 串口全量 F1/F2/KTAP 聚合
# 回滚演练
bash ~/aik-k2a/run-revert-drill2.sh && cat ~/aik-k2a/revert-drill.log
```

## 10. 收工自检

- [x] 正典 3 处入册 + MANIFEST 172 全绿 + README 计数修正；仓库改动未 commit 留验收
- [x] F1/F2/K1B-23 三修复（最小 diff、patch 留档、修复文件同步回正典两处）
- [x] B 侧 8 引导：F1 0 复发（A 12/14）、F2 0 发（A 27 发）；abnice A/B 同序列因果闭环
- [x] KUnit 57/57 ×2；/proc smoke 全过且判定与 A 一致；rollback rc=0 无功能回归
- [x] #63-plain 盘启回归 + grub #62 演练 + 三 patch 逐个 revert 重编全过
- [x] #62 树只读复核（bzImage md5 `a667e916…`、三修复位点源 md5 与开工一致）
- [x] 未碰 .138 / 未 git commit / 破坏性只在 qemu / 磁盘 ≥14G（收工 18G）
- [x] PROGRESS 全程滚动；rev1 打回与新发现（nice 回滚既有缺口）如实入册

---

## §2 K2B-REPORT.md（2026-11-05 · 原件全文逐字收录）

# K2B 报告：内核侧 Med/Low 批量处置（内核 #64）+ 行为 A/B 验证

> 2026-11-05 · K2b 内核侧 Med/Low 批量处置智能体 · 依据 K1B-REPORT 30 条发现 + K2-LOG nice 登记
> 红线遵守：**#62 树（~/linux-6.18.39）全程只读**（收工复核 bzImage md5=`a667e916…` 不变）；
> 修复全部落在拷贝树 `~/linux-k2`（K2a rev2 态之上）；破坏性只在 qemu（qcow2 overlay）；
> 未碰 .138；未 git commit（仓库 16 文件改动留验收）；L1 磁盘全程 ≥11G avail（收工 15G，
> 红线 8G 未触）。产物与证据：L1 `~/aik-k2a/`（bzImage×2 + System.map×2 + vmlinux.kasan64 +
> patches-k2b/ 13 patch + matrix-k2b/ 全部串口与输出）；进度台账 `K2B-PROGRESS.md`。

---

## 0. 一页结论

| 项 | 结果 |
|---|---|
| **处置面** | Med 4 条全处置（Med-5=K1B-28 已由 K2a 完成）+ nice 立项 + Low 13 条（任务书称 11，K1B §Low 实清点 13 条，以报告 ID 全覆盖）+ Info 13 条不在本棒范围 |
| **修了什么** | **14 个 patch**：Med-2/nice（双根因）/Med-3/Med-4 + Low 9 条；Med-1 实测 0 真坏不修（证伪 K1B 前提）；Low 3 条 + K1B-26 论证不改 |
| **nice 未恢复·根因修正** | K2a 归因（pre=全局 cur）**不完整**：真根因 = `ai_policy_execute` 的 `ctx->decision_id` 在 handler 之后才分配且 ctx 为 const → 快照 `snapshot_save(0)` 恒被拒 → **快照环恒空、rollback 恒空转（rc=0 假成功）**。修复 = id 预分配（handler 前就绪）+ Med-2 按任务取 pre，双管齐下 |
| **A/B 差分（同机同序列）** | nice：A(#63) sw2=35/nice2=5 全不回 → **B(#64) sw2=60/nice2=0 全回**；Med-2：A niceB=0/oomB=0（同值静默丢）→ B 各自生效且回滚按任务恢复；Med-3：root SENSE 两代一致，nobody A=ACK → **B=EPERM(-13)**；Med-4：1200 次失败写 A 泄 **1200×4KB** → **B 泄 0** |
| **KUnit** | 7 套件 **64/0（=57 测试+7 摘要，K2a #63 基线同值）×2 引导**（#64-kasan，dmesg 口径） |
| **KASAN 回归** | 3 引导（kunit×2 + systemd 全启）：**F1=0 / F2=0 / 新增 splat=0**（B 侧基线延续）；infer 错误形态 kasan 压测 0 splat |
| **用户态回归** | apic 构建 ✅（-Werror）；`replay_aikapi_http.py` **ALL GREEN**（273 http）；`run_all.sh` **58/59**——唯一 FAIL 为环境条件性（audit_capabilities 覆盖率检查需工厂 VM 形态；L1 宿主确定性复现 ×2；与内核 diff 因果隔离，基线 59/59 参照 ~/⟨VM-2⟩/regress-runall.log） |
| **正典保真** | repo AIKernel/ **16 文件**同步与树零漂移；**overlays 零变化**（MANIFEST 172/172 全绿、自哈希 `1c2bd304…` 与 K2a 终态逐字节一致）；#64-kasan 即「tar+正典+repo AIKernel」重建（端到端二验正典可复现修复内核） |

## 1. 逐 ID 处置表（K1B 发现清单 + nice 立项）

### Med 批

| ID | 处置 | 内容与理由 | patch / 证据 |
|---|---|---|---|
| **Med-1**=K1B-01 | **实测不修（0 真坏）** | 实测：samples/ai 3 模块在出厂 config（`SAMPLE_AI_*=m` 本就开启，.config md5 `04973337` 全程一致）下 `make samples/ai/` **RC=0**；.cmd 依赖实证 samples 经 `-I./include` 回退落 `include/../AIKernel/…`（树根，目标正确），mm 类经 `-I./include/uapi` 落 `include/uapi/../../AIKernel/…`（同 K1B 记录）。**K1B「samples/ai 必坏」前提证伪**；干净重建 0 文件真坏 → 0 处路径修改。整类（152 文件 quoted 深度归一为 `-I$(srctree)` 风格）登记**待正典化重构**——任务书明示 168 文件全量归一属大动作本棒不做 | 编译日志 + .cmd 依赖串（本报告 §5.4）；风险面（树旁同名目录影子包含）维持 K1B 登记 |
| **Med-2**=K1B-02 | **修** | `struct ai_control_param` 增 `read` 回调（可 NULL 退化）；统一处理器对 TASK 域参数以**目标任务实际值**做同值跳过判定与快照 pre；读回调覆盖 sched.nice（task_nice）/sched.affinity（仅单 CPU 掩码可忠实表出，多 CPU 退回原语义）/sched.oom_score（signal->oom_score_adj）/proc.freeze（TASK_STOPPED）/io.priority（仅 BE 类）。无 read/读不出（任务退出等）→ 退回全局表 cur 语义（与 #63 逐位一致，不引入新差分）。proc.signal、sec.ws_label 为 EVENT 型无同值跳过；proc.rlimit 需 data[2] 资源号无法单值读——**登记残留**（跨 pid 同值仍短路，多用户/全参数正典化再议） | `patches-k2b/k2b-Med2-K1B02-taskcur.patch`（4 文件）；A/B §4.2 |
| **Med-3**=K1B-13 | **修（凭据闸）** | `ai_nl_sense` 在 enabled 检查后补 `netlink_net_capable(skb, CAP_SYS_ADMIN)`（与 ACT/REG 同法同位）。出厂单用户 root 无行为变化（root 恒过）；非特权本地用户读取全系统遥测流被阻断。**遥测字段级脱敏代价高，登记「多用户形态上线前再议」**（凭据闸为本次必须项）；/proc/ai/telemetry 0644 读口同属脱敏议题随同一登记 | `k2b-Med3-K1B13-sense-cap.patch`；A/B §4.3（root ACK 两侧一致 + nobody A=ACK/B=EPERM；ACT 既有闸两侧均 -13 未被波及）；replay ALL GREEN |
| **Med-4**=K1B-17 | **修** | model_infer 4 条早退（空名/首 hex 坏/次 hex 坏/零长度）改 `goto err_free` 统一释放 | `k2b-Med4-K1B17-infer-leak.patch`；A/B §4.4（A 泄 1200×4KB / B 泄 0；kasan 压测 0 splat） |
| **nice 未恢复**（K2-LOG 立项） | **修（双根因）** | ①`ai_policy_execute`：进入 handler 前将 ctx 拷贝到栈副本并**预分配 decision_id**（原实现 id 在全部 handler 后才分配、ctx 为 const 无法回填 → `snapshot_save(ctx->decision_id=0)` 被 `if (!decision_id) return -EINVAL` **静默拒绝** → 快照环恒空 → rollback all 恒空转 rc=0——abnice A/B「nice2=5、aff 原样、rc=0」全证据吻合；KUnit `policy_rollback_test` 断言恒真从未覆盖）。②Med-2 按任务取 pre（回滚恢复目标任务自身旧值，非全局表值）。id 预分配后 `rec.decision_id` 沿用同源计数器，序列形态不变、签名与全部调用方不变 | `k2b-nice-decisionid.patch` + taskcur patch；A/B §4.1 |

### Low 批（K1B §Low 全 13 条）

| ID | 处置 | 内容 | patch |
|---|---|---|---|
| K1B-03 prlimit TOCTOU | **不改** | 单次化需复制上游 do_prlimit 安全检查（含 security_task_prlimit/降 max 的 CAP 判定）进 overlay 副本=分叉风险 > 收益；窗口=并发 prlimit 同 resource 时第三方 rlim_max 提升被旧值覆盖（**值回退非提权**），cur>max 由第二次 do_prlimit 内部拒绝。语义与窗口本表登记 | — |
| K1B-04 bdi ra_pages 全写 | **不改** | 「写全部 bdi（含 !dev 内部 bdi）」为 ARCHITECTURE 已声明的设计语义（对照 max_ratio 有过滤属两参数各自的既定行为）；noop/内部 bdi 无实际 readahead I/O 面；收紧反而与文档分叉且引入行为变化 | — |
| K1B-05 max_ratio 非原子 | **不改** | best-effort 部分失败语义（返回首个错误码、已改不回滚）注释已如实声明；两遍式 set/verify 引入新窗口与双倍写放大 | — |
| K1B-06 计数非原子 | **修** | ai_hook_stats 5 计数器 + fallback_pad + ai_safety_rejected 换 `atomic64_t`（布局不变）；写侧 6 处 + 安全层 1 处 atomic64_inc；读侧 sysfs 格式化与 stats 导出改 atomic64_read；KUnit 算术断言同步（12 处） | `k2b-K1B06-atomic-stats.patch`（5 文件） |
| K1B-10 syscall 名越界 | **修** | `nr < 0 \|\| nr >= NR_syscalls \|\| !KALLSYMS` → fallback（NR_syscalls 经 asm/unistd.h 可见；现有调用方值域安全，纵深防御） | `k2b-K1B10-syscall-bounds.patch` |
| K1B-14 snprintf 链下溢 | **修** | human 行拼接三段累计后钳制 `ln >= sizeof(line) → ln = sizeof(line)-1`，循环加 `ln < sizeof(line)-1` 上界；当前输出逐字节不变（最大 ~169<192 不触发），新增字段即踩雷的防御先行 | `k2b-K1B14-snprintf-clamp.patch` |
| K1B-18 format= 无 CAP | **修** | telemetry 写口 format= 分支前补 `capable(CAP_SYS_ADMIN)`（与 rate=/reset= 对称；节点 0644 root 属主，非 root 本就被 VFS 拦在 open——本闸为对称性与纵深防御，出厂 root 无变化） | `k2b-K1B18-format-cap.patch` |
| K1B-19 classify 写无 CAP | **修** | sched/classify 写口同法补 CAP（同上：0644 已挡非 root，纵深防御） | `k2b-K1B19-classify-cap.patch` |
| K1B-20 557KB kmalloc | **修** | decisions/chains 两处 `kmalloc→kvmalloc`、`kfree→kvfree`（高阶分配碎片下退 vmalloc） | `k2b-K1B20-kvmalloc.patch` |
| K1B-21 读侧锁型不对称 | **修** | `ai_policy_stats_get` 与 `ai_policy_decision_read` 读侧 `spin_lock→spin_lock_irqsave` 与写侧对齐（拆除未来 hardirq 写者死锁埋雷）；decisions 读临界区 ~557KB memcpy 在 proc 稀读路径可接受 | `k2b-K1B21-lock-type.patch` |
| K1B-24 slot gen 错槽 | **修** | out 前记录实际写入槽 `target`（探测位移时 victim≠哈希桶位，原恒取 idx → 新槽 gen 恒 0 永远优先被逐，LRU 反转）；补 victim<0 理论不可达守卫 | `k2b-K1B24-slot-gen.patch` |
| K1B-25 model_load 名穿越 | **修** | 模型名白名单 `[A-Za-z0-9._-]` 字符集校验（'/' 及 ".." 穿越分量被构造性排除；CAP_SYS_ADMIN+AIKWMDL magic 双兜底在场，属纵深防御，仅畸形名被拒） | `k2b-K1B25-name-whitelist.patch` |
| K1B-26 NMI UAF 残留 | **不改（接受残留）** | 改造需 NMI 埋点改 per-CPU 便签+排空线程搬运，成本高风险大；窗口仅 ai_telemetry_exit（KUnit destroy/运行期 destroy）与 NMI 埋点同时发生；生产运行期 exit 不被调用。同 K1B 处置建议：接受并文档化（本表即为登记） | — |

> Info 13 条（K1B-07/08/09/11/12/15/16/22/27/29/30/31/32）不在本棒任务范围（任务书=Med/Low+nice）。

## 2. 修复实现要点（最小 diff 原则）

- **decision_id 预分配**（ai_policy.c）：`ctx_v = *ctx; if (!ctx_v.decision_id) ctx_v.decision_id = ai_policy_next_decision_id(); ctx = &ctx_v;`——副本传 handler，接口签名/调用方/计数器序列形态全不变；`rec.decision_id` 直接取就绪值。
- **TASK 域按任务取值**（ai_control.c 统一处理器）：read 回调成功则 `cur_val = pre = task_cur`（同值跳过与限幅基准随之按任务）；失败/无回调退回全局表 cur（#63 行为）。**TASK 读回调登记面**：nice/affinity/oom_score（ai_control.c）、proc.freeze（ai_proc_sampler.c）、io.priority（ai_block.c，仅 BE 类）。
- **SENSE 闸**：与 ACT/REG 完全同型的 `netlink_net_capable` 位置（enabled 检查后、载荷解析前——无解析侧信息泄漏）。
- 13 个 patch 全部**精确串替换 × assert 唯一命中**（K2a 方法沿袭），pristine/ 备份在侧；
  同文件多 ID（ai_policy.c / ai_sysfs.c / ai_netlink.c / ai_procfs.c）按步序生成，patch 互不重叠。

## 3. #64 产物账（KBUILD_BUILD_VERSION=64）

| 产物 | md5 | 说明 |
|---|---|---|
| bzImage.plain64 | `15a49029d04cc8a5a8f16488da3054a8` | ~/linux-k2 in-tree 增量；config=#62 原样（`04973337…`，olddefconfig 无变化）；唯一 warning=objtool do_machine_check .noinstr（上游既有噪声，#62/#63 族同在） |
| System.map.plain64 | `9f46c38c12903b14d6944a7c07fad912` | |
| bzImage.kasan64 | `84ba6f636b470fd4eb3f91f6f17e4e13` | **正典重建二验**：tar 重解 + apply-overlays（172，含 K2a 修复）+ cp repo {AIKernel(含本棒 16 文件修复), agent} + config-kasan63-final；rc=0，"error" 9 命中全为文件名 |
| System.map.kasan64 | `427177073b30dfb042d1ebed253c5a58` | |
| vmlinux.kasan64 | 205,273,656 B | 留档（后续符号定位） |
| patches-k2b/ | 13 patch + pristine/ | 见 §1 表 |

构建插曲（如实）：第一次 plain 构建失败——K1B-06 测试文件算术只改了 fallback_test，漏 accounting/hook 粒度 8 处（grep head 截断漏看）；补齐后 rc=0。

## 4. A/B 行为验证矩阵（A=#63-plain 未修复 / B=#64-plain 修复；同机同序列；14 次 qemu 引导）

| # | 阶段 | A 侧（#63） | B 侧（#64） | 判定 |
|---|---|---|---|---|
| 1 | **nice/swappiness 回滚**（k2bnice） | ACT 35/5 均生效（sw1=35 nice1=5）→ rollback rc=0 → **sw2=35 nice2=5 全不回** | 同序列 → **sw2=60 nice2=0 全回**；两侧 badcnt=0 | **修复生效**（快照真实落账 + per-task pre） |
| 2 | **Med-2 跨 pid 同值**（k2bmed2，两 sleep 任务） | niceA=5 **niceB=0**；oomA=100 **oomB=0**（B 被同值跳过=K1B-02 实锤）；rollback 全不回 | **niceB=5、oomB=100**；rollback → **两任务各回自身 0/0** | **修复生效** |
| 2b | 同上 bonus（io.priority/freeze，修正 domain 后） | iopA=BE prio2 **iopB=none prio0** | **iopB=BE prio2** | ioprio 读回调生效；freeze 两代一致（[0,1] 域在默认 max_impact 50% 下被 clamp-skip=既有设计，KUnit 注释自证；无回归） |
| 3 | **Med-3 SENSE 闸**（k2bsense，setpriv nobody） | root ACK / **nobody ACK records=4**（无闸暴露） | root ACK（同 A）/**nobody NLMSG_ERROR err=-13 EPERM** | **闸生效且出厂 root 无变化**；nobody ACT（既有闸）两代均 -13、swappiness 不动=SENSE 修复未波及 ACT |
| 4 | **Med-4 泄漏**（k2binfer，1200 次失败写） | kmalloc-4k active 48→1248，**delta=1200**（恰每失败泄 1×4KB） | **delta=0**；两侧 badcnt=0 | **修复生效**；#64-kasan 引导同压测：0 splat（KASAN quarantine 使 active 计数不可作泄漏仪表，泄漏判定以 plain 口径为准——如实声明） |
| 5 | KUnit ×2（#64-kasan，kunit.enable=1） | —（K2a #63 基线 64/0） | **64/0 ×2**（57 测试+7 摘要，dmesg 口径；r2 归档 kunit64-r2/） | **无回归** |
| 6 | systemd 全启（#64-kasan，procsys） | —（K2a B 侧 0/0） | **F1=0 F2=0 F2ai=0**，全流零 BUG/sleeping/KASAN | **无回归**（seccomp 装过滤器窗口覆盖） |

F1/F2 签名全 14 引导零命中（B 侧基线延续）。

## 5. 用户态回归与正典保真

1. `make -C agent/ai/apic` ✅（-Wall -Wextra -Werror 全过）。
2. `~/aikernel-longterm/parity/replay_aikapi_http.py` **ALL GREEN**（http 273 / file 16 / fn_probe 40 / probe 2，RC=0）——SENSE 闸未破 apic 既有行为（apic 仅用 NETLINK ACT）。
3. `bash agent/ai/tests/run_all.sh` **58/59**：FAIL 仅 `audit_capabilities --check`（read coverage 91.8% < 92.0%）。**环境条件性失败、非回归**：该检查探测运行环境读路径（工厂 HTTP API/文件），L1 宿主形态确定性复现 ×2；本棒 16 文件 diff 全部位于 AIKernel/（零 agent/ 文件）、L1 宿主运行的是自家常规内核（非 #64）——因果隔离成立；59/59 基线为工厂 VM 形态实测（`~/⟨VM-2⟩/regress-runall.log`，历史同机）。**如实报告，不以宿主形态硬凑 59。**
4. 正典同步：repo `AIKernel/` 16 文件 = 树（`diff -rq` 零源码差异，仅树内构建产物 Only-in-tree）；**overlays 零变化**（本棒修复全部落在 AIKernel/；sys.c/backing-dev.c/samples 按处置决定未动）→ `MANIFEST.sha256` 172/172 全绿、自哈希 `1c2bd304…` 与 K2a 终态逐位一致；git 状态 = 16 M（AIKernel）+ 0 ??（apic 构建产物已清）。
5. #62 树只读复核：bzImage md5 `a667e916…` 不变（本棒全程未向该树写入）。

## 6. 覆盖与限制（诚实声明）

- **Med-2 残留**：proc.rlimit（需 data[2] 资源号）无单值读回调，跨 pid 同值仍短路——登记待正典化；proc.signal/sec.ws_label 为 EVENT 型不受同值跳过影响。
- **Med-1 残留**：152 文件 quoted include 深度归一（含影子包含风险面）整体待正典化重构（本棒实测 0 真坏，无行为修复需求）。
- **Med-3 残留**：遥测字段级脱敏（/proc/ai/telemetry 0644 读口同议题）登记「多用户形态上线前再议」。
- KUnit r1 的 KTAP 证据以拉取时点计数留痕（r2 完整归档）；串口 KTAP 口径因 printk 交错不可靠（K2a 已登记口径，沿袭 dmesg pull 为准）。
- #64-kasan 构建配置 = config-kasan63-final + olddefconfig（构建目录已按磁盘纪律清理，配方确定性可复现）。
- freeze 探针在默认 max_impact=50% 下被 [0,1] 域 clamp-skip（两代一致，既有设计）——freeze 读回调由机制同路径（nice/oom/ioprio 已差分）+ 编译与 KUnit 覆盖背书，未单独做放宽 impact 的差分（如实声明）。
- 真机（非 qemu）未测；重载长稳留后续（沿 K1/K2 口径）。

## 7. 运维账

- 磁盘：开工 18G → 最低 **11G**（kasan 双树+构建期）→ 收工 **15G**（清理 linux-k2k/kasan64-build 后；8G 红线未触；期间另一路智能体 ISO 工作共存，构建 flock 排队未见冲突）。
- 14 次 qemu 引导全串行、收工进程清零；qcow2 overlay 基底盘零接触。
- 踩坑登记（详见 PROGRESS）：①qemu `-serial server,nowait` 在 CPU 争用下早启输出被丢（banner 误判）→ k2b/k2a matrix 均改等待式 `server`；②pkill -f 自匹配 ssh 会话（K2a 坑重现，按 PID/括号法规避）；③slabinfo 探针须锚定 `^kmalloc-4k `（排除 -4k-acct 等同名前缀缓存）；④远端 nohup 必 `< /dev/null` 否则 ssh 挂起。

## 8. 复现要点

```bash
# 修复应用（幂等脚本 + 唯一命中断言）
python3 -Bu ~/aik-k2a/k2b-fixes.py && python3 -Bu ~/aik-k2a/k2b-fix13.py && python3 -Bu ~/aik-k2a/k2b-fix13b.py
# #64 构建（plain in-tree / kasan 正典重建）
cd ~/linux-k2 && . ~/aik-k1a/buildenv.sh && export KBUILD_BUILD_VERSION=64 && flock /tmp/aik-build.lock make -j8 bzImage
bash ~/aik-k2a/kasan64-fresh.sh        # tar+overlays(172)+repo{AIKernel,agent}+kasan config
# A/B 行为矩阵（A=#63-plain / B=#64-plain；K2A_KERN 覆盖内核）
K2A_KERN=~/aik-k2a/bzImage.plain64 python3 -Bu ~/aik-k2a/k2b_matrix.py k2bnice|k2bmed2|k2bsense|k2binfer
# KUnit/KASAN（k2a 基建）
K2A_KERN=~/aik-k2a/bzImage.kasan64 python3 -Bu ~/aik-k2a/k2a_matrix.py kunit|procsys
# 用户态
make -C ~/aikernel-repo-alpha11/agent/ai/apic
python3 -I ~/aikernel-longterm/parity/replay_aikapi_http.py
bash ~/aikernel-repo-alpha11/agent/ai/tests/run_all.sh   # 宿主形态 58/59（audit 检查需工厂 VM 形态）
```

## 9. 收工自检

- [x] Med 4 条 + nice 立项全处置（修或论证，含 K1B-01/K1B-13 前提修正与残留登记）
- [x] Low 13 条清零（9 修 + 4 论证不改；无悬案）
- [x] 13 patch 留档 patches-k2b/（pristine 备份）；repo AIKernel 16 文件同步；overlays 零变化（MANIFEST 172 全绿）
- [x] #64 plain+kasan 双构建 rc=0；A/B 四组差分决定性；KUnit 64/0 ×2；KASAN 3 引导 F1=F2=0
- [x] 用户态：apic ✅ / replay 全绿 / run_all 58/59（环境条件性失败如实报告）
- [x] #62 树只读复核；未碰 .138 / 未 git commit；磁盘 ≥11G；qemu 清零
- [x] PROGRESS 全程滚动；根因修正（K2a nice 归因补全）如实入册

---

## §3 K2C-REPORT.md（2026-11-05 · 原件全文逐字收录）

# K2C 报告：#63 出厂整合 —— ISO alpha.15.1 + qsmoke 换代 + 四阶段全矩阵 + 护城河门固化

> 2026-11-05 · K2c 实现智能体（棒号 K2c）· 依据 K2A-REPORT（#63 产物）/ K1A-REPORT §判定
> （护城河双构建法）/ T7E-CHECKLIST + t7e-src（出厂脚本）/ t7f release（qsmoke 派生模板）
> 红线遵守：**#62 树（~/linux-6.18.39）只读**（收工复核 bzImage md5=`a667e916…` 不变）；
> 不碰 .138；磁盘全程 ≥11G avail（收工 15G，红线 8G 未触）；构建/脚本无锁竞争（本棒无
> 内核重编译）；ssh 全程带 known_hosts 选项、一次一条；>30s 全部 nohup+轮询；未 git commit。
> 产物：L1 `~/kernels/63/`（稳定内核位）+ `~/aik-k2a/rel151/`（ISO 构建日志×2 + 四阶段
> 日志×4 + 模块台账 + 派生器输出）；宿主 `AIKernel_rescue/AIKernel-0.1.0-alpha.15.1-x86_64.iso`
> + `work/refactor/t7c-src/`（六件套）+ `work/refactor/qsmoke-alpha15_1.py`；
> 台账 `K2C-PROGRESS.md`。

---

## 0. 一页结论

| 项 | 结果 |
|---|---|
| **#63 入位** | ✅ `~/kernels/63/`：bzImage `7232788d…`（=K2A 验证件，19,489,792B）+ System.map `e7839325…` + config-63 `04973337…`（=#62 .config 三方一致值）+ moat-symbols-63.txt + moat-baseline.json；iso 脚本不再指向 #62 树 |
| **出厂脚本换代** | ✅ t7c-src 六件套（iso/refresh/moat-gate/make-moat/strip-modules/qsmoke 派生器）；版本 15.0→15.1（grub-iso.cfg ×2 / motd / README，bump 由 refresh 自动完成）；rootfs 用户态零变化 |
| **护城河门固化** | ✅ `moat-gate.sh` 挂进 iso 脚本 TAR_GATES_OK 之后，**轻量静态版**（M1-M5，全绿两轮）；口径与取舍如实声明（§3） |
| **qsmoke 换代** | ✅ `t7_make_qsmoke_alpha15_1.py` → `qsmoke-alpha15_1.py`：count-lock 防呆全过；EXPECT 除 md5_vmlinuz（a667e916→7232788d）与 softdog_ko_size（331728→331424）外逐字节同；新增 deskcheck `k63_banner` 启动串断言 |
| **新 ISO** | ✅ `AIKernel-0.1.0-alpha.15.1-x86_64.iso` **330,049,536B / md5 `d187b1c8879d3f56961d0e12c979aa7b`**（宿主副本逐位一致）；factory tar md5 `68bc6e6c…` |
| **四阶段全矩阵** | ✅ **install 6/6 + diskboot 12/12 + contentcheck 72/72 + deskcheck 23/23 全绿**（T7F 原序 install→diskboot→contentcheck→deskcheck） |
| **新发现（本棒实证）** | ⚠️ **#63 拒载 #62 代出厂模块**：K1A 元发现「BTF 非确定」在出厂面的直接后果——重编 vmlinux 的 .BTF 编号漂移使 #62 代 .ko 的 split-BTF 校验 `-22` 拒载（`MODULE_ALLOW_BTF_MISMATCH` 未开）。处置=16 出厂模块 objcopy 去 `.BTF` 段（发行版标准实践；vermagic/符号面零变化），iso 门新增 softdog md5+size 双锁。**第一轮 diskboot 11/12、contentcheck 71/72 的红即此因，未粉饰，第二轮全绿** |
| 事故（如实） | ①t7c refresh 首跑沿用 T7e install 流程，repo 构建产物已被清理致 install() 先删后装中断——rootfs aikd 一度丢失，立即从 t7a-artifacts/aikd.new（md5 同）恢复 + 全表 24 项 EXPECT 复验全绿；refresh 改「纯断言+bump」。②qsmoke 依赖的 aik-sudo.sh 密码提取路径失效（rc=1 空输出），改用 sudo -n（NOPASSWD 已开）。③deskcheck 顺序误排（须在 contentcheck 后），一轮全红后按 T7F 时间戳亲验原序重跑全绿 |

## 1. #63 入位账（工作项 1）

- 源核验：`~/aik-k2a/bzImage.plain63` md5 `7232788db77843584f35bc2a736f0c29`（=K2A-REPORT
  §3.4 的 rev2 出厂候选）、size 19,489,792B（#62 19,497,984B，−8,192B）；System.map.plain63
  `e7839325a44766a600bd356424ddf5bd`。banner 证据：`strings bzImage` 含 `#63 SMP PREEMPT_DYNAMIC`
  ×2；K2a matrix/ 10 份串口/dmesg 同串（run1-run6、abnice-B 等）。
- 稳定位：`~/kernels/63/{bzImage, System.map, config-63, moat-symbols-63.txt,
  moat-baseline.json}`；iso 脚本 `BZ=~/kernels/63/bzImage`（不再指向 #62 树）。
- config-63 md5 `04973337…` 与 K2A 报告「#62 .config = repo/.config = K1a config-from62
  三方一致」逐位同——#63 用 #62 config 原样构建的独立复核。

## 2. 出厂脚本换代（工作项 2，t7e-src → t7c-src）

双端同步：宿主 `work/refactor/t7c-src/` ↔ L1 `~/aikernel-longterm/t7c-src/`（scp 上传后
逐件执行）。开工前基线核对：宿主与 L1 的 t7e-src 四件 md5 逐位同（190b8dac/bd1cb20c/
202b6c49/78796428）。

diff 摘要（vs t7e-src 原件）：

| 文件 | 改动 |
|---|---|
| `t7-build-iso-alpha15_1.sh` | 派生自 t7-build-iso-alpha15.sh：VERSION=15.1；BZ→~/kernels/63/bzImage；内核门 md5 `7232788d`/size `19489792`/strings `#63 SMP PREEMPT_DYNAMIC`；grub 门 15.1×2+无 15.0 残留；motd 门 15.1；tar/ELF/python 反向门全沿用；**新增 softdog.ko md5 `aa71da00`+size `331424` 双锁**（BTF-strip 代）；**TAR_GATES_OK 后挂 `moat-gate.sh`**；rootfs hygiene 步骤原样 |
| `t7c_factory_refresh.py` | 派生自 t7_factory_refresh.py：VERSION_OLD/NEW=15.0→15.1；**install 段（原 §1-4）整体移除**（首跑事故整改，见 §0/§5；改纯断言+bump）；EXPECT md5 全表 24 键**零变化**；docstring 注明 K2c 代与事故整改 |
| `moat-gate.sh` | **新写**（护城河门，见 §3） |
| `k2c-make-moat.py` | **新写**（baseline 一次性物化） |
| `k2c-strip-module-btf.sh` | **新写**（16 模块 .BTF 剥离，含备份/vermagic 校验/台账） |
| `t7_make_qsmoke_alpha15_1.py` | **新写**（qsmoke 派生器，见 §4） |

refresh 执行账：FACTORY_REFRESH_OK（REGISTRY_OK 230 工具/9 域/247 seed/names_sha
92431396…、TOOLS_CONSISTENT 三方 8e495e67、MODULES_OK ko=16、DESKTOP_OK 69、
PYTHON_FREE、INTERPRETER_GATE ELF7+sh×7、WANTS_OK、STATE_OK 0700:998）；
motd/README/grub-iso.cfg 均 15.1（grub ×2 无 15.0 残留）。

## 3. 护城河门：实现与口径声明（工作项 2 核心，如实取舍）

**K1A 结论回顾**：双构建法（A/A2 纯源 vs B=overlays+AI 全关）证明——B 镜像 **零 AI 机器码/
零 AI 符号**，A2/B 的 System.map 差异=一个 BPF 符号 hunk 地址滑移（+0x20，字符串池 30B=
`bpf_ai_query/bpf_ai_telemetry` UAPI 无闸泄漏）+ 352↔352 符号改名；「逐位一致」在本工具链
不可达（BTF/pahole 非确定，A≠A2）。

**K2c 固化口径 = 轻量静态版**（不做全量双构建复跑——两次全量构建约 2×20min+5.4G 盘，
违背「构建门轻量」初衷；K1A 已跑过并留封存证据，本门改为**核验证据未动+结论重算**）：

| 门 | 断言 | 实测 |
|---|---|---|
| M1 内核产物冻结 | bzImage md5/size + `#63 SMP PREEMPT_DYNAMIC` banner | `7232788d` / 19,489,792 / ×2 ✓ |
| M2 System.map 冻结 | map md5 `e7839325` + **AI 符号面**（模式 `^(__)?ai_\|^aikernel_\|^aiguard\|^bpf_ai_`）与冻结清单逐符号 diff 为空 | 1008 符号 ✓ |
| M3 关闸零 AI（护城河本体） | 对 K1a 封存 B 图重算 AI 面=0 **且** 证据 md5 未动（A2 `79a50089`/B `7d1264ef`） | B=0 ✓ 证据封存 ✓ |
| M4 三修复位点 | `__schedule`/`ai_telemetry_seccomp_filter`/`ai_policy_safety_rollback_{decision,all}` 在图 | 4/4（地址见下）✓ |
| M5 baseline 档案 | moat-baseline.json 内 A/A2/B/k63 图 md5 与实测一致 + 计数一致 + 清单 sha256 一致 | ✓ |

关键物化（`~/kernels/63/`）：
- `moat-symbols-63.txt`：#63 AI 面 **1008 unique 符号**，sha256 `1513e4ec9911f44ad0212936da7eae9ca4b0daf132563de7e6f49fe9cc0f995a`。
  模式纯净性实证：A2（纯源）=0、B（关闸）=0、#62=1008 且 **#62 与 #63 AI 面逐符号一致**
  （三修复零符号面变化——修复只动函数体）。
- `moat-baseline.json`：A/A2/B/k62/k63 五图 md5 + 计数 + A2↔B 名字差分账（352/352=
  **265 BTF 改名 + 87 `__initcall__kmod_*` 行号位移**，后者是 overlays 插行致 __LINE__ 漂移，
  与 K1A __bug_table 行号差同族——本棒勘察新发现，已如实分账）+ #63−B 裸差集（+3602/−78，
  **注明仅审计用不进门**：混入 `__BTF_ID__` 重编号与编译器 `.part.N/arg.N` 形态噪声，裸差集
  不可作精确门）+ honest_scope 三条。

**如实取舍声明（不许被误读为全量双构建在跑）**：
1. 本门**不**复跑 AI=n 关闸构建（K1A 已跑；门以「封存证据 md5 未动 + AI 面重算=0」固化其结论）。
2. 本门**不**做 objdump UAF 形态检查（静态不可判；F1/F2 修复的动态证据=K2a B 侧 8 引导
   KASAN 0 复发——本门只锁修复位点符号在位）。
3. 非前缀 AI 符号（如 KUnit `audit_gate_test`）无法用前缀枚举，由 M1/M2 产物级 md5 冻结兜底。
4. F1 发射点 `ai_telemetry_sched_switch` 被内联无独立符号（#62 同），F1 域断言用 `__schedule`
   @`ffffffff8254b580`（F2 @`ffffffff812b6040`、K1B-23 @`8129ab20`/`8129ade0`）。
5. 「重算差集 ⊆ baseline」的强形态（每次构建重跑关闸比对）未实现——因它需全量重建；
   baseline 已物化为档案（json），供未来需要时比对。

**门的挂载**：iso 脚本 `TAR_GATES_OK` 之后、ISO tree 之前硬门（`bash moat-gate.sh`，失败
exit 1 不出 ISO）；两轮正式构建 + dry-run 均过 `MOAT_GATE_OK`。

## 4. qsmoke 换代（工作项 3）

`t7_make_qsmoke_alpha15_1.py`（源=L1 `evidence/t7f/release/qsmoke-alpha15.py`，只读）→
`~/aik-k2a/rel151/qsmoke-alpha15_1.py`（宿主副本 `work/refactor/`）。count-lock 防呆输出
（deriver-out.txt 留档）：

```
alpha.15.0→alpha.15.1 ×6 | alpha15→alpha15_1 ×4（WRK/pkill×2/用法）| #62→#63 ×8
'k62'→'k63' ×1 | a667e916→7232788d ×2 | aik-sudo.sh→sudo -n ×1（适配失效的密码提取路径）
'softdog_ko_size': '331728'→'331424' ×1（模块 BTF-strip 代）| 新增 deskcheck 'k63_banner' ×1
```

- **断言集不变的机器验证**：派生件 EXPECT 与源 EXPECT 除 `md5_vmlinuz`（内核换代）与
  `softdog_ko_size`（模块换代）外**逐字节一致**（程序化比对 True）。
- 新增内核代断言（任务书要求）：diskboot `k63`（原有 key 换代）+ deskcheck
  `k63_banner: b'#63 SMP PREEMPT_DYNAMIC' in body`（**新**，启动串字面）。
- sanity：旧串（a667e916/alpha.15.0/#62/'k62'/alpha15-qemu/qsmoke-alpha15.py）零残留；
  用户态 md5 白名单（14eec3aa/8e495e67/1cf5979c/5b8710f7/8dad985b/0dfa53cd/6aae460f/
  05e60998/60403616）全在。

## 5. 新发现：#63 拒载 #62 代模块（BTF），处置与证据

- **现象（第一轮，未粉饰的红旗）**：diskboot `softdog_loaded`=False（11/12）、contentcheck
  `softdog_modprobe`=False（71/72）；串口实锤 `[14.658162] failed to validate module
  [softdog] BTF: -22`；contentcheck chroot modprobe 后 /proc/modules 无 softdog=**真实加载
  失败**（非 banner 丢失）。
- **根因**：`CONFIG_DEBUG_INFO_BTF_MODULES=y` 且 `MODULE_ALLOW_BTF_MISMATCH` 未开（config
  `04973337`）；btf.c:8207 在模块 split-BTF 校验失败时 err 中止。#63 重建的 vmlinux .BTF
  类型编号与 #62 代 .ko 的 split-BTF 必然错位——**K1A 元发现（BTF 非确定，A≠A2）的出厂面
  直接后果**。alpha15.0（#62 内核+#62 代模块）无此问题。
- **方案权衡（如实）**：X=全量重编 bzImage+modules 同源构建→出厂内核 md5 必变（树内现存
  bzImage 亦是 K2a drill 后重建件 `15a49029d`≠`7232788d`），**弱化 K2a A/B 证据链，弃**；
  W=**objcopy --remove-section .BTF**（btf.c:8190 `btf_data_size==0 → goto out` 完全跳过
  校验；发行版标准实践；vermagic `6.18.39 SMP preempt mod_unload` 不含 build #、符号 CRC
  面零变化、MODULE_SIG 未开无签名问题）——**采 W**。
- **执行**：`k2c-strip-module-btf.sh` 对出厂 16 模块（softdog/x86_pkg_temp/netfilter×10/
  samples/ai×3）剥离，逐件校验「.BTF 消失 + vermagic 不变」，旧件备份
  `~/w73-backup/k2c-modules-pre-63/`，台账 `rel151/modules-btf-strip.txt`（softdog
  `27f29ece→aa71da00`、331728→331424）。iso tar 门新增 softdog md5+size 双锁；qsmoke
  EXPECT 的 softdog_ko_size 同步换代。
- **代价声明**：16 模块失去 BTF 调试信息（出厂无 BPF-on-module 用例；内核自身 .BTF 不受影响）。
  此为内核代际更新（#62→#63）在本工具链上的必要配套，**不属于用户态变化**。

## 6. 出包与四阶段全矩阵（工作项 4）

- **ISO（第二轮=交付件）**：`AIKernel-0.1.0-alpha.15.1-x86_64.iso`，330,049,536B（15.0 为
  330,057,728B，−8,192B=内核差；模块 −7KB 被 ISO 对齐吸收，尺寸与第一轮同但内容 md5 已变），
  md5 `d187b1c8879d3f56961d0e12c979aa7b`；宿主 `AIKernel_rescue/` 根副本逐位一致。
  factory tar md5 `68bc6e6c1f00ef0ed1a085f82b60f3ee`。构建日志 rel151/build-iso2.log
  （内核门/grub 门/全部 tar 门/softdog 新门/python 反向门/ELF 门/MOAT_GATE_OK/ISO_BUILT）。
- **四阶段（T7F 原序 install→diskboot→contentcheck→deskcheck；deskcheck 须在 contentcheck
  后——contentcheck 对基盘写 `onboarded=1` 并禁 .profile 自启 exec，deskcheck 才能直接拿
  bash；T7F 日志时间戳亲验此序，我第一轮误排致 deskcheck 一轮全红，如实记录）**：

| 阶段 | 判定 | 关键证据 |
|---|---|---|
| install（install2.log） | **6/6 绿** | installer_banner/softdog_summary/install_done/BIOS/UEFI/Power down |
| diskboot（diskboot2.log） | **12/12 绿** | **k63** `#63 SMP PREEMPT_DYNAMIC`、motd `AIKernel 0.1.0-alpha.15.1`、onboarding、`/sys/kernel/security/lsm=capability,ai,bpf`、cmdline `lsm=ai,bpf`、**softdog_loaded=True（模块修复实证）** |
| contentcheck（contentcheck2.log） | **72/72 绿** | **softdog_modprobe=True**、md5_vmlinuz=`7232788d`（装机内核=#63）、softdog_ko_size=331424、motd/readme 15.1、EXPECT 全 59 键（md5 类 20）、注册表 230/9 域/247 seed/names_sha、三方 tools.json、python 反向门（.py=0/dpkg=0/ELF7=7）、挂盘 JSON 面（names_sha_self 等） |
| deskcheck（deskcheck3.log） | **23/23 绿** | **k63_banner（新增内核代断言）**、aikd 活体（active/health 200/NRestarts 0）、api 活体（8761 health 200/tools 230、token）、desktopd 活体（active/enabled/loopback 127.0.0.1:8091/screenshot 503/power 501/disable→reenable/state 700:aikdesk:998）、ss established rtt |

- **抽验结论（任务书）**：deskcheck 里 aikd/api/desktopd 活体全过=「rootfs 未变应全过」
  达成（refresh EXPECT 24 键零改动；qsmoke EXPECT 59 键仅内核/模块两锚换代）。vm 差分不做（本轮无 dtvm
  改动，任务书明示）。
- 第一轮记录（存档 rel151/）：install 6/6、diskboot 11/12、contentcheck 71/72——两个红
  均为 §5 的 BTF 模块问题（当时未修），保留原始红旗不删除。

## 7. 事故与诚实声明

1. **refresh 首跑删件事故（我方失误，如实）**：t7c refresh 首跑沿用 T7e install 流程，而
   repo 构建产物已被清理（aikd 在 .gitignore、apic/desktopd 未构建）——install()「先
   unlink 后 copy」在源缺失时删掉 rootfs `/usr/local/sbin/aikd` 后中断。**立即恢复**：
   从 `t7a-artifacts/aikd.new`（md5 逐位同 `0dfa53cd`）装回；全表 24 项 EXPECT md5 复验
   全绿（rootfs 用户态零损失）。整改=refresh 移除全部 install 段（本棒用户态零变化，
   重装无必要），事故写入脚本注释。教训：install 型脚本跑前必须预检全部源存在。
2. **aik-sudo.sh 失效（环境漂移）**：qsmoke 的 ISO 提取步骤经 aik-sudo.sh（从 build-iso.sh
   正则提密码）——今日返回 rc=1 空输出；L1 `sudo -n` 已 NOPASSWD，派生器加 count=1 防呆
   替换为 `sudo -n sh -c`。
3. **deskcheck 顺序误排**：第一轮 deskcheck 在 contentcheck 前跑，首启 AI console 占 ttyS0
   致 22/23 红（k63_banner 反而绿）——按 T7F 时间戳亲验原序（contentcheck 先）重跑全绿。
   该依赖是 qsmoke 的既有隐式设计（contentcheck 的 onboarded=1 副作用），非本棒引入。
4. **护城河门是轻量静态版**（§3 声明）；「重算差集⊆baseline」强形态未实现（需全量重建）。
5. 观测口径：diskboot 的 `softdog_loaded` 在模块加载成功后依赖 `softdog: initialized`
   banner 或 systemd watchdog 行（串口可能丢其一，qsmoke 注释既有口径）。

## 8. 交付物清单

| 位置 | 内容 |
|---|---|
| L1 `~/kernels/63/` | bzImage（7232788d）/System.map（e7839325）/config-63（04973337）/moat-symbols-63.txt（1008，sha 1513e4ec）/moat-baseline.json |
| L1 `~/aik-k2a/rel151/` | build-iso{,2}.log、install{,2}.log、diskboot{,2}.log、contentcheck{,2}.log、deskcheck{2,3}.log、deriver-out.txt、modules-btf-strip.txt、qsmoke-alpha15_1.py |
| L1 `~/aikernel-longterm/t7c-src/` | 六件套（与宿主 work/refactor/t7c-src/ 同步） |
| L1 `~/w73-backup/k2c-modules-pre-63/` | 16 个 BTF 剥离前原模块（回滚位） |
| 宿主 `AIKernel_rescue/AIKernel-0.1.0-alpha.15.1-x86_64.iso` | 330,049,536B，md5 d187b1c8…（与 L1 逐位一致） |
| 宿主 `work/refactor/` | t7c-src/ 六件套、qsmoke-alpha15_1.py（5a548149）、K2C-PROGRESS.md、本报告 |

## 9. 复现要点

```bash
# 护城河门（独立可跑）
bash ~/aikernel-longterm/t7c-src/moat-gate.sh          # M1-M5 → MOAT_GATE_OK
# refresh（纯断言 + 版本 bump）
sudo -n python3 -B ~/aikernel-longterm/t7c-src/t7c_factory_refresh.py
# 模块 BTF 剥离（幂等，旧件备份）
sudo -n bash ~/aikernel-longterm/t7c-src/k2c-strip-module-btf.sh
# 出厂 ISO（全门 + moat gate）
sudo -n bash ~/aikernel-longterm/t7c-src/t7-build-iso-alpha15_1.sh [--dry-run-iso]
# qsmoke 派生（源只读）
python3 -B ~/aikernel-longterm/t7c-src/t7_make_qsmoke_alpha15_1.py
# 四阶段（T7F 原序：deskcheck 必须在 contentcheck 之后）
cd ~/aik-k2a/rel151 && python3 -B qsmoke-alpha15_1.py install
python3 -B qsmoke-alpha15_1.py diskboot
python3 -B qsmoke-alpha15_1.py contentcheck
python3 -B qsmoke-alpha15_1.py deskcheck
```

## 10. 收工自检

- [x] #63 入位 ~/kernels/63/（md5/size/banner 三核验）；iso 脚本脱离 #62 树
- [x] 版本串 15.1（grub ×2/motd/README，自动 bump）；rootfs 用户态零变化（refresh 24 键白名单零改）
- [x] 护城河门固化（moat-gate.sh M1-M5 挂进 iso 门；轻量版口径如实声明；两轮 MOAT_GATE_OK）
- [x] qsmoke-alpha15_1 派生（count-lock 全过；EXPECT 两锚换代机器验证；k63_banner 新断言）
- [x] ISO `d187b1c8…`/330,049,536B 出包 + 宿主副本逐位一致
- [x] 四阶段全绿：install 6/6 + diskboot 12/12 + contentcheck 72/72 + deskcheck 23/23
- [x] 新发现（#63 拒载 #62 代模块，BTF）实证-处置-复验闭环；第一轮红旗原始保留
- [x] 事故三条如实入册（refresh 删件+恢复+整改 / aik-sudo 失效 / deskcheck 顺序）
- [x] #62 树只读复核（bzImage a667e916 不变）；未碰 .138；未 git commit；磁盘 15G（最低 11G）

---

## §4 K2-LOG.md（2026-11-04→06 · 原件全文逐字收录）

# K2 执行日志（内核处置）

## 2026-11-04 — K2 开工：口径拍板 + K2a 派发

- **决策 D-K2-1（用户拍板）**：护城河口径 = 「**语义等价 + 零 AI 机器码/符号/
  可调用面**」；UAPI 声明层（枚举值/字符串/BTF 类型信息，~46B）**豁免并文档化**
  ——不修 CONFIG 闸（BTF 归零不可达，ifdeffery 得不偿失）。此口径今天即满足
  （helper 未注册、调用即拒），后续回归以 K1a 双构建法+符号比对守护
  （System.map 零 AI 符号 + .text 零 AI 指令）。
- K2a 已派（单路）：①正典 3 处入册（cgroup_subsys.h/samples×2 + README 计数
  漂移了结 + MANIFEST 重算）；②拷贝树 ~/linux-k2 三修复——F1（sched 遥测前置
  采集）/F2（GFP_ATOMIC）/K1B-23（restore 回调移出临界区）；③#63 plain+kasan
  双构建；④A/B 矩阵（B 侧 ≥6 引导断言 F1=0/F2=0，A 侧引用 12/14 与 27 发；
  KUnit 57/57 不回归；回滚演练含 patch 逐 revert 重编）；⑤AIKernel 仓库收编
  状态侦察（提案不自行收编）。
- 红线：#62 树只读、修复在拷贝树、破坏性只在 qemu、仓库改动不 commit 留验收。

## 2026-11-04 — K2a 亲验 + K2 收口

- **K2a 亲验通过**：仓库 8 文件与申报一致（AIKernel 镜像修复同步：repo 有
  AIKernel/ 镜像且与树零漂移——**无需收编**，K1 摸底漏了这点）；MANIFEST 172/172
  （RC=0）；#62 树 bzImage md5 复核未动；B 侧 F1=0/F2=0 我逐条归因核验
  （串口里的 "sleeping function" 命中全是探针命令回显，计数器实际
  badcnt=0/rb_sleepcnt=0；A 对照组同机因果闭环）；KUnit 57/57×2；现场清零。
- **K2a 亮点**：rev1 被 A/B 当场打回并**修正 K1CD 归因方向**（真因=switch_to
  返回后旧帧 `next` 悬挂，非 prev——偏移同构不可分），rev2 全量前置采集归零；
  回滚演练第一轮识破 cp -p 保 mtime 的假演练并重做。
- **新登记**：`rollback all` 后 sched.nice 实际未恢复（**#62 既有行为**，A 侧
  同序列同样 =5，非本次回归）——快照 pre=参数表全局 cur 语义，立项 K2 后续。
- **K2 收口**：commit `18911ed`（10 文件 +550/−44，无 Bin）+ tag
  **`k2-kernel-fixes`**；快照 `aikernel-src-20261104-k2.tar.gz`（85,105,416 B，
  md5 `bd804da7…`）双份；GitHub main `18911ed` 已推、宿主镜像 ff。
- **收口坑**：防呆白名单漏无扩展名 `Kconfig`（拦下后补）；L1 中文 locale 会让
  `sha256sum -c` 输出「成功」而非 OK——校验一律 `LC_ALL=C` 或看 RC。

## 2026-11-05 — K2b+K2c 双路亲验 + K2 终收口

- **K2b（内核 Med/Low）亲验实锤**：nice/swappiness A `sw2=35 nice2=5`→B
  **`sw2=60 nice2=0` 全回**（真根因=decision_id 在 handler 后才分配→快照环恒空、
  rollback 假成功——**K2a 归因再次被修正为次级**）；infer 泄漏同配置
  **1200×4KB→0**（kasan 版 1104 系 KASAN 分配器口径噪声）；SENSE nobody
  **rc=1 EPERM**（root 两侧一致）；KUnit 64/0×2；KASAN 3 引导 F1=F2=0。
  Med-1 **实测证伪不修**（samples 在出厂 config 下 RC=0，K1B 前提不成立）；
  Low 9 修 4 论证；run_all 58/59（唯一失败=环境条件性覆盖率检查，因果隔离已注明）。
- **K2c（#63 出厂 alpha.15.1）亲验要点**：ISO `d187b1c8`（330,049,536B）双份
  逐位一致；四阶段 **6/6+12/12+72/72+23/23 全绿**；护城河门 **M1-M5** 固化进
  iso 脚本（AI 符号面 1008 冻结逐符号同 + 关闸零 AI 基线封存）；**新发现**：
  #63 拒载 #62 代出厂模块（BTF 非确定的出厂面后果）→ 16 模块 objcopy 去 .BTF
  （发行版标准实践，备份+台账+softdog 新门）；事故三条如实（refresh 误删
  rootfs aikd 即刻恢复+改纯断言、deskcheck 顺序误排重跑）。
- **K2 终收口**：commit `a7be37d`（18 文件 +338/−75，无 Bin）+ tag
  **`k2b-hardening`**；快照 `aikernel-src-20261105-k2b.tar.gz`
  （md5 `a246e6f2…`）双份；GitHub main `a7be37d` 已推、镜像 ff。
- **登记**：#64（K2b 内核）未出厂——下一轮 ISO（alpha.15.2 或随 K3）再整合；
  aikd 镜像 refresh 事故暴露「refresh 应纯断言」已改；run_all 环境条件项待
  工厂 VM 形态复核。

## 踩坑（本阶段）

## 2026-11-06 — 追记纠错（W-RUNALL 复核结论，主会话亲验）

- **历史「run_all 59/59」归因纠错**：K2B 曾引用 `~/⟨VM-2⟩/regress-runall.log`
  （04:01）作 59/59 证据——W-RUNALL 查明该轮实为 **L1 宿主形态**瞬态绿
  （T7F 桌面差分遗留 desktopd 活在 8091 + L1 恰有 cron spool → 90/97=92.8%），
  「90/97=92.8%」校准注释系跨环境拼合，任何单一自然形态不达标。日志
  `pass=59 fail=0` 亲验在案。T2–T5 时期的 59/59 在当时形态下真实，T7d
  摘 python3 后审计读路径结构性消失，口径不再成立。
- **工厂形态实测（qemu，alpha.15.2 盘）**：89/97=91.8% 仍败；absent 集
  换血：DT-09 翻绿（唯一真环境条件项，desktopd 活体双端点 200）、
  TIME-02 翻红（工厂 rootfs 无 cron spool，白名单 alpha.13 已摘）。
  6 项 by-design（T7d python3 摘除致读路径恒零）+ DISK-03（smartctl
  白名单在 tools.json:3020 但镜像无二进制——注册表↔镜像不一致）。
- **拍板（主会话，随 alpha.15.3 落地）**：①audit_capabilities 校准——
  6 by-design + TIME-02 标 n/a 并注明出处（T7d/alpha.13 设计性摘除，
  非凑数）；②smartctl **出厂补 smartmontools**（能力真实原则：白名单
  已承诺、磁盘健康是自管系统核心观测，二选一取补件不取摘除）；
  ③重校准后单形态达标线与 59/59 新口径写进 T8 后的台账。

