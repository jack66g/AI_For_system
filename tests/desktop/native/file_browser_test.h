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

/* The mount table the device list reads: the factory opens
 * /proc/self/mountinfo, which no test can arrange mounts in; a test hands
 * its own table over as text (the lines of /proc/self/mountinfo) and the
 * engine parses it like the kernel's. NULL lifts the text and the factory's
 * table comes back. */
void file_browser_test_mountinfo(const char *text);

/* The call into the eject helper, as the Files window makes it: the helper
 * to run (the factory's own absolute path), the mount point's bare name
 * (no slash in it - that is the helper's contract), and where the helper's
 * one stdout line lands. *timed_out says the window's wait limit passed and
 * the helper was killed; the return is what the spawn itself said (0 when
 * the helper was started). The factory spawns with posix_spawn; the
 * frameless test arms a recorder (fn) that writes the code the test wants
 * and keeps the arguments it was asked to spawn. */
typedef int (*files_eject_call_fn)(const char *helper, const char *mount_name,
				   char *code, size_t cap, int *timed_out);
/* Arm (fn != NULL) or lift (fn == NULL) the recorder. */
void files_ui_test_eject_call(files_eject_call_fn fn);

#endif
