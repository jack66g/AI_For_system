/* SPDX-License-Identifier: GPL-2.0 */
/*
 * ai_test_env.h - KUnit 测试环境判定（B6-B1）
 *
 * QEMU/TCG 台架无法判定 HW 性能预算：KERNEL-K9-DESIGN 明言“tcg 直测
 * HW 界无意义”。L1 无 /dev/kvm（无 vmx/svm），record_write 实测
 * p50≈1.75µs / p99 5.0–6.6µs / p999 90–120µs；真机 K1c 为 ~1µs。
 * 故 perf 断言只在裸机执行；DMI vendor/product 含 QEMU/KVM 即判台架，
 * 只打印观测值并 SKIP（不是放水：真机门原样保留）。
 */
#ifndef _AIK_TEST_ENV_H
#define _AIK_TEST_ENV_H

#include <linux/dmi.h>
#include <linux/string.h>
#include <linux/types.h>

static inline bool ai_test_on_qemu(void)
{
	const char *v = dmi_get_system_info(DMI_SYS_VENDOR);
	const char *p = dmi_get_system_info(DMI_PRODUCT_NAME);

	if (v && (strstr(v, "QEMU") || strstr(v, "KVM")))
		return true;
	if (p && (strstr(p, "QEMU") || strstr(p, "KVM")))
		return true;
	return false;
}

#endif /* _AIK_TEST_ENV_H */
