/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_FILE_BROWSER_TEST_H
#define AIK_DESKTOP_FILE_BROWSER_TEST_H

/* The test-only fault injection of the "Files" engine (file_browser.c).
 * A failure in the middle of the destructive paths (a tree removal that
 * dies halfway, a rename that is refused) cannot be arranged on a healthy
 * filesystem, so the unit tests arm one of these faults to make the matching
 * step fail once with EIO, as if the syscall had said so. Production never
 * arms any of them, and an unarmed fault costs a single array read. The
 * engine implements the hook and includes this header for its prototype;
 * no other production code includes it. */
enum {
	FILE_TEST_FAULT_REMOVE_NTH = 1,	/* the n-th unlink/rmdir of a tree removal */
	FILE_TEST_FAULT_EXCHANGE,	/* the atomic exchange of the two entries */
	FILE_TEST_FAULT_SWAP_OLD,	/* the rename that moves the old entry aside */
	FILE_TEST_FAULT_PLACE,		/* the rename that puts the new entry in place */
	FILE_TEST_FAULT_STAGE,		/* the copy that stages the new content under a fresh name */
	FILE_TEST_FAULT_RACE_TWIN,	/* the undecided pour's test twin: a same-name entry
					 * the pre-scan did not see appears at the destination */
};
/* Arm (nth > 0) or disarm (nth == 0) one kind of fault; REMOVE_NTH counts
 * the removal operations since that fault was armed. */
void file_browser_test_arm_fault(int kind, int nth);

#endif
