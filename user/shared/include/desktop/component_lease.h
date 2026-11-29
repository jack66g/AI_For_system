/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_COMPONENT_LEASE_H
#define AIK_DESKTOP_COMPONENT_LEASE_H

#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

/* Installed processes hold a shared lease until exit. CAS on the executable
 * identity closes the gap between exec and opening the lease during removal. */
static inline int desktop_named_lease(const char *component, const char *binary)
{
	const char *formats[] = {
		"/usr/local/libexec/aikernel/%s/%s",
		"/usr/local/libexec/aikernel/.%s.installing/%s",
		"/usr/local/libexec/aikernel/.%s.removing/%s",
	};
	const char deleted[] = " (deleted)";
	char self[PATH_MAX], path[PATH_MAX], suffix[160];
	struct stat executing, current;
	ssize_t length = readlink("/proc/self/exe", self, sizeof(self) - 1);
	size_t tail, prefix;
	int fd;

	if (length <= 0 || length == (ssize_t)sizeof(self) - 1)
		return 0;
	self[length] = 0;
	tail = strlen(deleted);
	if ((size_t)length >= tail && !strcmp(self + length - tail, deleted)) {
		length -= (ssize_t)tail;
		self[length] = 0;
	}
	for (size_t i = 0; i < sizeof(formats) / sizeof(formats[0]); ++i) {
		int count = snprintf(suffix, sizeof(suffix), formats[i], component, binary);
		if (count <= 0 || (size_t)count >= sizeof(suffix))
			return -1;
		if (length < count || strcmp(self + length - count, suffix))
			continue;
		if (i != 0)
			return -1;
		prefix = (size_t)(length - count);
		count = snprintf(path, sizeof(path), "%.*s/var/lib/aikernel/components/%s.lock",
				 (int)prefix, self, component);
		if (count <= 0 || (size_t)count >= sizeof(path))
			return -1;
		fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
		if (fd < 0)
			return -1;
		if (flock(fd, LOCK_SH | LOCK_NB) ||
		    stat("/proc/self/exe", &executing) || lstat(self, &current) ||
		    executing.st_dev != current.st_dev || executing.st_ino != current.st_ino) {
			close(fd);
			return -1;
		}
		return 0; /* closed by the kernel when this process exits */
	}
	return 0;
}

static inline int desktop_component_lease(const char *binary)
{
	return desktop_named_lease("desktop", binary);
}

#endif
