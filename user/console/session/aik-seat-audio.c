/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <limits.h>
#include <linux/vt.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define DIRECTORY "/run/aikernel/seat-audio"
#define RECORDER "/usr/local/libexec/aikernel/desktop-voice/arecord"
#define ALSA_CONFIG "/usr/local/libexec/aikernel/desktop-voice/alsa.conf"

enum { PCM_MAX = 30 * 16000 * 2, CHECK_MS = 50 };
static volatile sig_atomic_t stopping;

static void stop(int sig)
{
	(void)sig;
	stopping = 1;
}

static int64_t clock_ms(void)
{
	struct timespec ts;

	if (clock_gettime(CLOCK_MONOTONIC, &ts))
		return -1;
	return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static int terminal_number(const char *tty)
{
	if (!tty || strlen(tty) != sizeof("/dev/tty1") - 1 || strncmp(tty, "/dev/tty", 8) ||
	    tty[8] < '1' || tty[8] > '3')
		return -1;
	return tty[8] - '0';
}

static struct sockaddr_un endpoint(int vt)
{
	struct sockaddr_un address = { .sun_family = AF_UNIX };

	snprintf(address.sun_path, sizeof(address.sun_path), DIRECTORY "/tty%d.sock", vt);
	return address;
}

static int foreground(int fd, int vt)
{
	struct vt_stat state;

	return !stopping && !ioctl(fd, VT_GETSTATE, &state) && state.v_active == vt;
}

static pid_t process_parent(pid_t peer)
{
	char name[48], buffer[1024], *tail;
	int parent;
	ssize_t size;

	snprintf(name, sizeof(name), "/proc/%ld/stat", (long)peer);
	int fd = open(name, O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return -1;
	size = read(fd, buffer, sizeof(buffer) - 1);
	close(fd);
	if (size <= 0)
		return -1;
	buffer[size] = 0;
	tail = strrchr(buffer, ')');
	if (!tail || sscanf(tail + 1, " %*c %d", &parent) != 1 || parent < 1 || parent >= INT_MAX)
		return -1;
	return parent;
}

/* A second login of the same UID must not inherit the local seat. */
static int from_session(int socket_fd, uid_t uid, pid_t owner)
{
	struct ucred peer;
	socklen_t length = sizeof(peer);

	if (getsockopt(socket_fd, SOL_SOCKET, SO_PEERCRED, &peer, &length) ||
	    length != sizeof(peer) || peer.uid != uid)
		return 0;
	for (int depth = 0; peer.pid > 1 && depth < 64; ++depth) {
		if (peer.pid == owner)
			return 1;
		peer.pid = process_parent(peer.pid);
	}
	return 0;
}

static int capture_device(unsigned *card, unsigned *device)
{
	glob_t devices;
	struct stat info;
	int result = -1;

	if (glob("/dev/snd/pcmC*D*c", 0, NULL, &devices))
		return -1;
	for (size_t i = 0; i < devices.gl_pathc; ++i) {
		const char *name = devices.gl_pathv[i];
		int end = -1;

		if (sscanf(name, "/dev/snd/pcmC%uD%uc%n", card, device, &end) == 2 &&
		    end >= 0 && !name[end] && !stat(name, &info) && S_ISCHR(info.st_mode)) {
			result = 0;
			break;
		}
	}
	globfree(&devices);
	return result;
}

static void start_recorder(int output, pid_t parent, unsigned card, unsigned device)
{
	char card_env[64], device_env[64];
	char *const argv[] = { "/usr/bin/setpriv", "--no-new-privs", "--bounding-set=-all",
	                       "--inh-caps=-all", "--ambient-caps=-all", RECORDER,
	                       "-q", "-t", "raw", "-f", "S16_LE", "-r", "16000",
	                       "-c", "1", "-d", "30", NULL };
	char *const env[] = { "HOME=/", "PATH=/usr/bin:/bin", "LC_ALL=C",
	                      "ALSA_CONFIG_PATH=" ALSA_CONFIG, card_env, device_env, NULL };
	int input = open("/dev/null", O_RDONLY | O_CLOEXEC);

	if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent || input < 0 || chdir("/") ||
	    dup2(input, STDIN_FILENO) < 0 || dup2(output, STDOUT_FILENO) < 0)
		_exit(1);
	snprintf(card_env, sizeof(card_env), "AIK_CAPTURE_CARD=%u", card);
	snprintf(device_env, sizeof(device_env), "AIK_CAPTURE_DEVICE=%u", device);
	execve(argv[0], argv, env);
	_exit(1);
}

/* The client receives PCM, and never receives a device file descriptor. */
static void stream(int conn, int tty, int vt)
{
	unsigned card, device;
	int channels[2];
	pid_t parent = getpid(), child;
	size_t sent = 0;
	int64_t start = clock_ms();

	if (start < 0 || capture_device(&card, &device) || pipe2(channels, O_CLOEXEC))
		return;
	child = fork();
	if (!child)
		start_recorder(channels[1], parent, card, device);
	close(channels[1]);
	if (child < 0) {
		close(channels[0]);
		return;
	}
	struct pollfd fds[] = {{channels[0], POLLIN, 0}, {conn, POLLIN | POLLRDHUP, 0}};
	while (sent < PCM_MAX && foreground(tty, vt)) {
		int64_t now = clock_ms();
		if (now < 0 || now - start >= 30000)
			break;
		int result = poll(fds, 2, CHECK_MS);

		if (result < 0 || fds[1].revents || !foreground(tty, vt))
			break;
		if (fds[0].revents & POLLIN) {
			char buf[8192];
			size_t limit = PCM_MAX - sent;
			ssize_t count = read(channels[0], buf, limit < sizeof(buf) ? limit : sizeof(buf));

			if (count <= 0 || send(conn, buf, count, MSG_DONTWAIT | MSG_NOSIGNAL) != count)
				break;
			sent += count;
		} else if (fds[0].revents)
			break;
	}
	close(channels[0]);
	kill(child, SIGKILL);
	while (waitpid(child, NULL, 0) < 0 && errno == EINTR)
		;
}

static int start_listener(int vt, uid_t uid, int *lock)
{
	struct sockaddr_un address = endpoint(vt);
	struct stat info;
	char path[64];
	int listener;

	if (lstat("/run/aikernel", &info) || !S_ISDIR(info.st_mode) || info.st_uid ||
	    (info.st_mode & 022))
		return -1;
	umask(022);
	if (mkdir(DIRECTORY, 0755) && errno != EEXIST)
		return -1;
	if (lstat(DIRECTORY, &info) || !S_ISDIR(info.st_mode) || info.st_uid ||
	    (info.st_mode & 0777) != 0755)
		return -1;
	umask(077);
	snprintf(path, sizeof(path), DIRECTORY "/tty%d.lock", vt);
	*lock = open(path, O_CREAT | O_RDONLY | O_CLOEXEC | O_NOFOLLOW, 0600);
	if (*lock < 0 || fstat(*lock, &info) || !S_ISREG(info.st_mode) || info.st_uid ||
	    flock(*lock, LOCK_EX | LOCK_NB))
		return -1;
	listener = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
	if (listener < 0)
		return -1;
	if (!lstat(address.sun_path, &info) && (!S_ISSOCK(info.st_mode) || unlink(address.sun_path))) {
		close(listener);
		return -1;
	}
	if (bind(listener, (struct sockaddr *)&address, sizeof(address)) ||
	    chown(address.sun_path, uid, (gid_t)-1) || listen(listener, 4)) {
		close(listener);
		unlink(address.sun_path);
		return -1;
	}
	return listener;
}

static int server(const char *name, const char *account)
{
	pid_t owner = getppid();
	int vt = terminal_number(name), lock = -1, listener, tty;
	char *end;
	struct sigaction action = { .sa_handler = stop };
	unsigned long account_id;

	errno = 0;
	account_id = strtoul(account, &end, 10);
	if (getuid() || geteuid() || owner < 2 || vt < 0 || !*account ||
	    account[0] < '1' || account[0] > '9' || *end || errno || !account_id ||
	    account_id >= (uid_t)-1 || access(RECORDER, X_OK))
		return 2;
	tty = open(name, O_RDONLY | O_NOCTTY | O_CLOEXEC | O_NOFOLLOW);
	if (tty < 0 || tcgetsid(tty) != getsid(0))
		return 2;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGTERM, &action, NULL) || sigaction(SIGHUP, &action, NULL) ||
	    sigaction(SIGINT, &action, NULL) || prctl(PR_SET_PDEATHSIG, SIGTERM) ||
	    getppid() != owner)
		return 2;
	listener = start_listener(vt, (uid_t)account_id, &lock);
	if (listener < 0)
		return 2;
	struct pollfd incoming = { listener, POLLIN, 0 };
	while (!stopping) {
		int result = poll(&incoming, 1, -1);

		if (result < 0)
			break;
		int client = accept4(listener, NULL, NULL, SOCK_CLOEXEC);
		if (client < 0) {
			if (errno == EAGAIN || errno == EINTR)
				continue;
			break;
		}
		if (foreground(tty, vt) && from_session(client, (uid_t)account_id, owner))
			stream(client, tty, vt);
		close(client);
	}
	struct sockaddr_un address = endpoint(vt);
	unlink(address.sun_path);
	close(listener);
	close(lock);
	close(tty);
	return 0;
}

static int client(void)
{
	int vt = terminal_number(getenv("AIK_SEAT_AUDIO_TTY"));

	if (!getuid() || vt < 0)
		return 2;
	struct sockaddr_un address = endpoint(vt);
	int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	size_t received = 0;

	if (fd < 0 || connect(fd, (struct sockaddr *)&address, sizeof(address)))
		return 2;
	for (;;) {
		char buf[8192];
		ssize_t size = read(fd, buf, sizeof(buf));
		if (size <= 0)
			return size < 0 || !received;
		received += size;
		for (ssize_t offset = 0; offset < size;) {
			ssize_t count = write(STDOUT_FILENO, buf + offset, size - offset);
			if (count <= 0)
				return 1;
			offset += count;
		}
	}
}

int main(int argc, char **argv)
{
	if (argc == 4 && !strcmp(argv[1], "--serve"))
		return server(argv[2], argv[3]);
	if ((argc == 2 && !strcmp(argv[1], "--record")) || (argc == 12 && !strcmp(argv[1], "-q")))
		return client();
	return 2;
}
