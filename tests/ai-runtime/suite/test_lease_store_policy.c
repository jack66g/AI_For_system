// SPDX-License-Identifier: GPL-2.0
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>

#include "policy/ai_lease.h"

int main(void)
{
	const char *fixture = "/unused-store-policy-path";
	const int privileged = getuid() == 0 && geteuid() == 0;
	char lease[256], confirm[256];
	char expected_lease[256], expected_confirm[256];

	if (setenv("AIKERNEL_LEASE_DIR", fixture, 1) != 0 ||
	    setenv("AIKERNEL_CONFIRM_DIR", fixture, 1) != 0)
		return 1;
	ai_lease_store_dir(lease, sizeof(lease));
	ai_lease_confirm_dir(confirm, sizeof(confirm));
	if (privileged) {
		snprintf(expected_lease, sizeof(expected_lease), "%s", fixture);
		snprintf(expected_confirm, sizeof(expected_confirm), "%s", fixture);
	} else {
		snprintf(expected_lease, sizeof(expected_lease), "%s.d/%u",
			 AI_LEASE_DIR_DEFAULT, (unsigned)getuid());
		snprintf(expected_confirm, sizeof(expected_confirm), "%s.d/%u",
			 AI_LEASE_CONFIRM_DEFAULT, (unsigned)getuid());
	}
	if (strcmp(lease, expected_lease) || strcmp(confirm, expected_confirm)) {
		fputs("authorization stores selected an unexpected policy path\n", stderr);
		return 1;
	}
	printf("lease and confirmation production store policy: %s PASS\n",
	       privileged ? "root deployment" : "ordinary user");
	return 0;
}
