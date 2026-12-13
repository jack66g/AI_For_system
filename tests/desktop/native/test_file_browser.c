/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "file_browser.h"
#include "file_browser_test.h"
#include "desktop_lang.h"
#include "ui_lang.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int key_for(const struct file_browser *b, const char *name)
{
	for (size_t i = 0; i < b->count; ++i)
		if (!strcmp(b->rows[i].name, name))
			return '1' + (int)i;
	return 0;
}

static void create_file(int dir, const char *name)
{
	int fd = openat(dir, name, O_WRONLY | O_CREAT | O_EXCL, 0600);

	assert(fd >= 0);
	assert(write(fd, "book example\n", 13) == 13);
	assert(!close(fd));
}

int main(int argc, char **argv)
{
	struct file_browser browser = {0};
	int root, project, group;
	char path[4096];

	assert(argc == 2);
	root = open(argv[1], O_RDONLY | O_DIRECTORY);
	assert(root >= 0);
	assert(!mkdirat(root, "项目", 0700));
	assert(!mkdirat(root, "备用", 0700));
	assert(!symlinkat("/", root, "outside"));
	create_file(root, ".private");
	create_file(root, "notes.txt");
	project = openat(root, "项目", O_RDONLY | O_DIRECTORY);
	assert(project >= 0);
	for (int i = 0; i < 12; ++i) {
		char name[24];

		snprintf(name, sizeof(name), "sample-%02d.txt", i);
		create_file(project, name);
	}
	assert(!mkdirat(project, "分组", 0700));
	group = openat(project, "分组", O_RDONLY | O_DIRECTORY);
	assert(group >= 0 && !mkdirat(group, "空目录", 0700));
	assert(!close(group));
	assert(!file_browser_open(&browser, argv[1]));
	assert(browser.depth == 1 && browser.count == 3 && !browser.more);
	assert(!key_for(&browser, ".private") && !key_for(&browser, "outside"));
	assert(key_for(&browser, "notes.txt"));
	file_browser_key(&browser, key_for(&browser, "notes.txt"));
	assert(browser.details && browser.rows[browser.selected].info.st_size == 13);

	int selected = key_for(&browser, "备用");

	assert(selected);
	assert(!renameat(root, "备用", root, "renamed"));
	assert(!symlinkat("/", root, "备用"));
	file_browser_key(&browser, selected);
	assert(browser.error && browser.depth == 1);
	file_browser_key(&browser, 'r');
	assert(!browser.error && !key_for(&browser, "备用"));
	file_browser_key(&browser, key_for(&browser, "项目"));
	assert(!browser.error && browser.depth == 2);
	assert(browser.count == FILE_PAGE && browser.more);
	for (size_t i = 0; i < FILE_PAGE; ++i)
		file_browser_key(&browser, 'j');
	assert(browser.offset == FILE_PAGE && browser.count == 5 && !browser.more);
	file_browser_key(&browser, 'k');
	assert(browser.offset == 0 && browser.selected == FILE_PAGE - 1 && browser.more);
	if (!key_for(&browser, "分组"))
		file_browser_key(&browser, ']');
	size_t page = browser.offset;
	int folder = key_for(&browser, "分组");

	assert(folder);
	file_browser_key(&browser, folder);
	assert(browser.depth == 3);
	file_browser_key(&browser, key_for(&browser, "空目录"));
	assert(browser.depth == 4 && !browser.count);
	file_browser_level(&browser, 1);
	assert(browser.depth == 2 && browser.offset == page);
	assert(!strcmp(browser.rows[browser.selected].name, "分组"));
	file_browser_key(&browser, 'r');
	assert(browser.offset == page && !strcmp(browser.rows[browser.selected].name, "分组"));
	file_browser_key(&browser, 127);
	assert(browser.depth == 1 && !strcmp(browser.rows[browser.selected].name, "项目"));
	file_browser_key(&browser, 'u');
	assert(browser.depth == 1);
	file_browser_close(&browser);
	assert(browser.depth == 0);
	assert(snprintf(path, sizeof(path), "%s/outside", argv[1]) > 0);
	assert(file_browser_open(&browser, path) != 0);
	assert(browser.depth == 0);
	assert(!close(root) && !close(project));
	/* The words for an eject result: the helper answers with a code, never a
	 * sentence (it runs as root and would read root's language, not the
	 * user's); the desktop picks the sentence in its own language. */
	{
		static const char *const codes[] = {
			"OK",
			"E_BUSY",
			"E_UID_MISMATCH",
			"E_USAGE",
			"E_NOT_SETUID",
			"E_REGISTRY",
			"E_NO_RECORD",
			"E_MEDIA_DIR",
			"E_NO_MOUNTPOINT",
			"E_NOT_DIR",
			"E_DEVICE_MISMATCH",
			"E_NOT_MOUNTED",
			"E_UMOUNT_FAILED",
			"E_DIR_STUCK",
			"E_IDENTITY_CHANGED",
		};
		static const char *const english[] = {
			"Safely ejected. You can unplug the device now.",
			"The device is in use. Close its open files, then eject it.",
			"This device was not mounted for the current seat and cannot be ejected.",
			"Invalid eject argument.",
			"The eject helper is not installed with administrator rights. Contact the administrator.",
			"The removable-media registry is unavailable; nothing was ejected.",
			"This is not a device the system mounted, so it cannot be ejected.",
			"The media folder cannot be opened; nothing was ejected.",
			"The mount folder is already gone; its record was cleaned up.",
			"The mount point is not a folder; eject was refused.",
			"The device mounted there is not the one on record; eject was refused.",
			"The device is no longer mounted, so there is nothing to eject.",
			"The unmount failed and the device is still mounted.",
			"The device was unmounted, but its mount folder could not be removed.",
			"The device was unmounted; its mount folder had been replaced and was left as is.",
		};
		enum { N_EJECT = (int)(sizeof(codes) / sizeof(codes[0])) };
		static char zh[N_EJECT][240];
		char err[512];
		size_t i, j;
		const unsigned char *p;

		assert(sizeof(english) == sizeof(codes));
		/* an isolated language setting: no env override, no real user or
		 * system file */
		unsetenv("OCC_LANG");
		snprintf(path, sizeof(path), "%s/lang-home/.aikernel/lang.conf",
			 argv[1]);
		assert(!setenv("UI_LANG_USER_CONF", path, 1));
		snprintf(path, sizeof(path), "%s/no-system-lang.conf", argv[1]);
		assert(!setenv("UI_LANG_CONF", path, 1));
		ui_lang_test_reset();
		assert(!desktop_lang_is_en());
		for (i = 0; i < N_EJECT; ++i) {
			const char *s = file_eject_result_text(codes[i]);

			assert(s && s[0]);
			assert(!strstr(s, codes[i]));    /* the raw code is never shown */
			snprintf(zh[i], sizeof(zh[i]), "%s", s);
		}
		for (i = 0; i < N_EJECT; ++i)        /* one code, one sentence */
			for (j = 0; j < i; ++j)
				assert(strcmp(zh[i], zh[j]) != 0);
		assert(!strcmp(file_eject_result_text("E_INTERNAL"), "弹出失败。"));
		assert(!strcmp(file_eject_result_text("E_NO_SUCH_CODE"), "弹出失败。"));
		assert(!strcmp(file_eject_result_text(""), "弹出失败。"));
		assert(!strcmp(file_eject_result_text(NULL), "弹出失败。"));
		/* the switch the Settings page has: English */
		assert(desktop_lang_set("en", err, sizeof(err)) == 0 && !err[0]);
		assert(desktop_lang_is_en());
		for (i = 0; i < N_EJECT; ++i) {
			const char *s = file_eject_result_text(codes[i]);
			const unsigned char *p;

			assert(!strcmp(s, english[i]));  /* translated, exactly */
			assert(strcmp(s, zh[i]) != 0);   /* not the Chinese fallback */
			for (p = (const unsigned char *)s; *p; ++p)
				assert(*p < 0x80);   /* no Chinese on the English desktop */
		}
		assert(!strcmp(file_eject_result_text("E_INTERNAL"), "Eject failed."));
		assert(!strcmp(file_eject_result_text("E_NO_SUCH_CODE"), "Eject failed."));
		assert(!strcmp(file_eject_result_text(""), "Eject failed."));
		assert(!strcmp(file_eject_result_text(NULL), "Eject failed."));
		/* and back */
		assert(desktop_lang_set("zh", err, sizeof(err)) == 0);
		assert(!strcmp(file_eject_result_text("OK"), "已安全弹出，可拔出设备。"));
		/* the kind of device splits the success sentence: a disc drive
		 * takes the disc out (nothing to unplug); every other code, and
		 * every non-optical device, reads exactly like the table above */
		assert(!strcmp(file_eject_result_text_for("OK", 1), "已安全弹出，可以取出光盘了。"));
		assert(!strcmp(file_eject_result_text_for("OK", 0), "已安全弹出，可拔出设备。"));
		assert(!strcmp(file_eject_result_text_for("E_BUSY", 1),
			       "设备正在使用，请先关闭其中打开的文件再弹出。"));
		assert(!strcmp(file_eject_result_text_for("E_NO_SUCH_CODE", 1), "弹出失败。"));
		assert(!strcmp(file_eject_result_text_for(NULL, 1), "弹出失败。"));
		/* the disc sentence translates too */
		assert(desktop_lang_set("en", err, sizeof(err)) == 0);
		assert(!strcmp(file_eject_result_text_for("OK", 1),
			       "Safely ejected. You can take the disc out now."));
		assert(!strcmp(file_eject_result_text_for("OK", 0),
			       "Safely ejected. You can unplug the device now."));
		assert(!strcmp(file_eject_result_text_for("E_BUSY", 1),
			       "The device is in use. Close its open files, then eject it."));
		assert(!strcmp(file_eject_result_text_for(NULL, 1), "Eject failed."));
		for (p = (const unsigned char *)file_eject_result_text_for("OK", 1); *p; ++p)
			assert(*p < 0x80);   /* no Chinese on the English desktop */
		/* and back again */
		assert(desktop_lang_set("zh", err, sizeof(err)) == 0);
		assert(!strcmp(file_eject_result_text_for("OK", 1), "已安全弹出，可以取出光盘了。"));
	}
	puts("Eject result text: the helper's codes become Chinese or English sentences (15 codes + fallback); no raw code, and no Chinese on the English desktop. The success sentence follows the kind of device: a disc drive takes the disc out.");

	/* The devices of the sidebar, out of the text of a mount table. Nothing
	 * is mounted here and the kernel's table is never opened: the parse is
	 * fed the lines of /proc/self/mountinfo and asked for the devices of
	 * the sidebar. A device hangs at /media/<name>, one level under /media;
	 * the name is the mount point's own, its octal escapes decoded; the
	 * rows go out by name; a mount held read-only - by the kernel's own
	 * mount options or by the superblock's - carries the read-only mark. */
	{
		static const char *const one =
			"36 35 0:22 / /media/b-disk rw,relatime shared:1 - vfat /dev/sdb1 rw,uid=1000\n";
		static const char *const two =
			"36 35 0:22 / /media/b-disk rw,relatime shared:1 - vfat /dev/sdb1 rw,uid=1000\n"
			"37 35 0:23 / /media/a-disk ro,relatime shared:2 - iso9660 /dev/sr0 ro\n";
		static const char *const strangers =
			"36 35 0:22 / / rw,relatime - ext4 /dev/sda1 rw\n"
			"37 35 0:23 / /media rw,relatime - ext4 /dev/sda1 rw\n"
			"38 35 0:24 / /media/usb/deep rw,relatime - vfat /dev/sdc1 rw\n"
			"39 35 0:25 / /mnt/stick rw,relatime - vfat /dev/sdd1 rw\n"
			"40 35 0:26 / /media/ rw,relatime - vfat /dev/sde1 rw\n";
		static const char *const escaped =
			"41 35 0:27 / /media/my\\040disk rw,relatime - vfat /dev/sdf1 rw\n";
		static const char *const escaped_slash =
			"42 35 0:28 / /media/back\\134slash rw,relatime - vfat /dev/sdg1 rw\n";
		static const char *const escaped_tab =
			"47 35 0:33 / /media/with\\011tab rw,relatime - vfat /dev/sdk1 rw\n";
		static const char *const escaped_nl =
			"48 35 0:34 / /media/line\\012break rw,relatime - vfat /dev/sdl1 rw\n";
		static const char *const super_ro =
			"43 35 0:29 / /media/ro-super rw,relatime - vfat /dev/sdh1 rw,ro\n";
		static const char *const twin =
			"44 35 0:30 / /media/twin rw,relatime - vfat /dev/sdi1 rw\n"
			"45 35 0:31 / /media/twin rw,relatime - vfat /dev/sdi1 rw\n";
		static const char *const broken =
			"this line is not a mount\n"
			"46 35 0:32 / /media/kept rw,relatime - vfat /dev/sdj1 rw\n"
			"\n";
		struct file_device_info devices[8];
		struct file_browser w = {0};
		char locked[4096];

		assert(file_browser_device_list_from(NULL, devices, 8) == 0);
		assert(file_browser_device_list_from("", devices, 8) == 0);
		assert(file_browser_device_list_from(strangers, devices, 8) == 0);

		assert(file_browser_device_list_from(one, devices, 8) == 1);
		assert(!strcmp(devices[0].label, "b-disk") && !strcmp(devices[0].path, "/media/b-disk"));
		assert(!strcmp(devices[0].fstype, "vfat") && !devices[0].readonly);

		assert(file_browser_device_list_from(two, devices, 8) == 2);
		assert(!strcmp(devices[0].label, "a-disk") && !strcmp(devices[1].label, "b-disk"));
		assert(!strcmp(devices[0].fstype, "iso9660") && devices[0].readonly);
		assert(!devices[1].readonly);

		assert(file_browser_device_list_from(two, NULL, 8) == 2);
		assert(file_browser_device_list_from(two, devices, 1) == 2);
		/* a table smaller than the list keeps the first ones the table
		 * names (here b-disk) */
		assert(!strcmp(devices[0].label, "b-disk"));

		assert(file_browser_device_list_from(escaped, devices, 8) == 1);
		assert(!strcmp(devices[0].label, "my disk"));
		assert(file_browser_device_list_from(escaped_slash, devices, 8) == 1);
		assert(!strcmp(devices[0].label, "back\\slash"));
		assert(file_browser_device_list_from(escaped_tab, devices, 8) == 1);
		assert(!strcmp(devices[0].label, "with\ttab"));
		assert(file_browser_device_list_from(escaped_nl, devices, 8) == 1);
		assert(!strcmp(devices[0].label, "line\nbreak"));
		assert(file_browser_device_list_from(super_ro, devices, 8) == 1);
		assert(devices[0].readonly);
		assert(file_browser_device_list_from(twin, devices, 8) == 1);
		assert(file_browser_device_list_from(broken, devices, 8) == 1);
		assert(!strcmp(devices[0].label, "kept"));

		/* The factory's list, with the table a test hands over in its
		 * place; NULL hands the kernel's table back. */
		file_browser_test_mountinfo(one);
		assert(file_browser_device_list(devices, 8) == 1);
		assert(!strcmp(devices[0].label, "b-disk"));
		file_browser_test_mountinfo(NULL);
		assert(file_browser_device_list(devices, 8) <= 8);

		/* Whether the open folder takes the user's writes: the tree of
		 * the test does, a folder held read-only here does not. */
		snprintf(locked, sizeof(locked), "%s/locked", argv[1]);
		assert(mkdir(locked, 0700) == 0);
		assert(chmod(locked, 0500) == 0);
		assert(!file_browser_open(&w, argv[1]));
		assert(file_browser_dir_writable(&w));
		assert(!file_browser_navigate(&w, locked));
		assert(!file_browser_dir_writable(&w));
		assert(chmod(locked, 0700) == 0);
		assert(rmdir(locked) == 0);
		file_browser_close(&w);
	}

	puts("File browser: metadata, keyboard paging, ancestor navigation, focus restoration and symlink replacement passed.");
	return 0;
}
