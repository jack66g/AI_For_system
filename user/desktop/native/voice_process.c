/* SPDX-License-Identifier: GPL-2.0 */
#define _GNU_SOURCE
#include "voice_process.h"
#include "wire.h"

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

enum {
	PCM_RATE = 16000, PCM_BYTES = 2, WAV_HEADER = 44, RECORD_SECONDS = 30,
	PCM_LIMIT = PCM_RATE * PCM_BYTES * RECORD_SECONDS, PCM_MINIMUM = PCM_RATE * PCM_BYTES / 10,
	WHISPER_CONTEXT_HZ = 50, WHISPER_TAIL_SECONDS = 4, WHISPER_MIN_CONTEXT_SECONDS = 8,
};

static int voice_buffer(const char *label, off_t maximum)
{
	int fd = memfd_create(label, MFD_CLOEXEC | MFD_ALLOW_SEALING);

	if (fd < 0)
		return -1;
	if (fd < 3 || ftruncate(fd, maximum) || fcntl(fd, F_ADD_SEALS, F_SEAL_GROW)) {
		close(fd);
		return -1;
	}
	return fd;
}

static int voice_spawn(struct voice_process *p, int input, int output, char *const argv[])
{
	pid_t parent = getpid();
	pid_t child = fork();

	if (child < 0)
		return -1;
	if (child == 0) {
		struct sigaction action = { .sa_handler = SIG_DFL };
		sigset_t empty;
		int quiet = open("/dev/null", O_RDWR | O_CLOEXEC);

		sigemptyset(&empty);
		sigemptyset(&action.sa_mask);
		if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent || quiet < 3 ||
		    sigaction(SIGINT, &action, NULL) || sigaction(SIGTERM, &action, NULL) ||
		    sigprocmask(SIG_SETMASK, &empty, NULL) ||
		    dup2(input >= 0 ? input : quiet, STDIN_FILENO) < 0 || dup2(output, STDOUT_FILENO) < 0 ||
		    dup2(quiet, STDERR_FILENO) < 0)
			_exit(127);
		close(quiet);
		execv(argv[0], argv);
		_exit(127);
	}
	p->pid = child;
	p->ready_fd = (int)syscall(SYS_pidfd_open, child, 0);
	return p->ready_fd >= 0 ? 0 : -1;
}

static void close_buffer(int *fd)
{
	if (*fd >= 0)
		close(*fd);
	*fd = -1;
}

void voice_process_cancel(struct voice_process *p)
{
	if (p->pid > 0) {
		(void)kill(p->pid, SIGKILL);
		while (waitpid(p->pid, NULL, 0) < 0 && errno == EINTR)
			;
		p->pid = -1;
	}
	close_buffer(&p->ready_fd);
	close_buffer(&p->audio_fd);
	close_buffer(&p->text_fd);
	p->phase = VOICE_IDLE;
	p->deadline = 0;
	explicit_bzero(p->text, sizeof(p->text));
}

int voice_process_start(struct voice_process *p, const struct voice_config *config)
{
	char duration[12];
	char *const argv[] = {
		(char *)config->recorder, "-q", "-t", "raw", "-f", "S16_LE", "-r", "16000",
		"-c", "1", "-d", duration, NULL,
	};
	struct stat model;
	int64_t now = dsk_wire_monotonic_ms();

	if (p->phase != VOICE_IDLE || now < 0 || !config->recorder || !config->recognizer ||
	    !config->model || access(config->recognizer, X_OK) || stat(config->model, &model) ||
	    !S_ISREG(model.st_mode) || !model.st_size || access(config->model, R_OK))
		return -1;
	snprintf(duration, sizeof(duration), "%u", RECORD_SECONDS);
	p->audio_fd = voice_buffer("aik-dictation-audio", WAV_HEADER + PCM_LIMIT);
	if (p->audio_fd < 0 || lseek(p->audio_fd, WAV_HEADER, SEEK_SET) != WAV_HEADER ||
	    voice_spawn(p, -1, p->audio_fd, argv)) {
		voice_process_cancel(p);
		return -1;
	}
	p->phase = VOICE_RECORDING;
	p->deadline = now + (RECORD_SECONDS + 5) * 1000;
	return 0;
}

static void little_u32(unsigned char *field, uint32_t value)
{
	for (size_t i = 0; i < 4; ++i)
		field[i] = (unsigned char)(value >> (8 * i));
}

static int start_transcript(struct voice_process *p, const struct voice_config *config)
{
	unsigned char wav[WAV_HEADER] = {
		[0] = 'R', 'I', 'F', 'F', [8] = 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ',
		[16] = 16, [20] = 1, [22] = 1, [32] = PCM_BYTES, [34] = 16,
		[36] = 'd', 'a', 't', 'a',
	};
	/* A file input keeps segment output on the inherited stdout descriptor. */
	char audio_context[12];
	char *const argv[] = {
		(char *)config->recognizer, "-m", (char *)config->model, "-l", "auto", "-np", "-nt", "-ng",
		"-ac", audio_context,
		"/proc/self/fd/0", NULL,
	};
	off_t end = lseek(p->audio_fd, 0, SEEK_CUR);
	int64_t now = dsk_wire_monotonic_ms();

	if (now < 0 || end < WAV_HEADER + PCM_MINIMUM || end > WAV_HEADER + PCM_LIMIT || end % PCM_BYTES)
		goto fail;
	/* Whisper consumes one audio context frame per 20 ms. Allow a silent
	 * tail for short utterances and keep the full window for long audio. */
	unsigned pcm_bytes = (unsigned)(end - WAV_HEADER);
	const unsigned frame_bytes = PCM_RATE * PCM_BYTES / WHISPER_CONTEXT_HZ;
	unsigned context = (pcm_bytes + frame_bytes - 1) / frame_bytes +
		WHISPER_TAIL_SECONDS * WHISPER_CONTEXT_HZ;
	if (context < WHISPER_MIN_CONTEXT_SECONDS * WHISPER_CONTEXT_HZ)
		context = WHISPER_MIN_CONTEXT_SECONDS * WHISPER_CONTEXT_HZ;
	if (context >= RECORD_SECONDS * WHISPER_CONTEXT_HZ)
		context = 0;
	snprintf(audio_context, sizeof(audio_context), "%u", context);
	little_u32(wav + 4, (uint32_t)(end - 8));
	little_u32(wav + 24, PCM_RATE);
	little_u32(wav + 28, PCM_RATE * PCM_BYTES);
	little_u32(wav + 40, pcm_bytes);
	if (pwrite(p->audio_fd, wav, sizeof(wav), 0) != sizeof(wav) || ftruncate(p->audio_fd, end) ||
	    fcntl(p->audio_fd, F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_WRITE) || lseek(p->audio_fd, 0, SEEK_SET) < 0)
		goto fail;
	p->text_fd = voice_buffer("aik-dictation-text", AIK_CHAT_PROMPT_BYTES + 1);
	if (p->text_fd < 0 || voice_spawn(p, p->audio_fd, p->text_fd, argv))
		goto fail;
	close_buffer(&p->audio_fd);
	p->phase = VOICE_TRANSCRIBING;
	p->deadline = now + 120000;
	return 0;
fail:
	voice_process_cancel(p);
	return -1;
}

int voice_process_release(struct voice_process *p, const struct voice_config *config)
{
	if (p->phase == VOICE_RECORDED)
		return start_transcript(p, config);
	int64_t now = dsk_wire_monotonic_ms();

	if (p->phase != VOICE_RECORDING || now < 0 || (kill(p->pid, SIGINT) && errno != ESRCH)) {
		voice_process_cancel(p);
		return -1;
	}
	p->phase = VOICE_STOPPING;
	p->deadline = now + 3000;
	return 0;
}

static int collect_transcript(struct voice_process *p)
{
	off_t end = lseek(p->text_fd, 0, SEEK_CUR);

	if (end <= 0 || end > AIK_CHAT_PROMPT_BYTES || pread(p->text_fd, p->text, end, 0) != end ||
	    memchr(p->text, 0, end))
		return -1;
	size_t used = 0;
	int gap = 0;

	for (size_t i = 0; i < (size_t)end; ++i) {
		char c = p->text[i];
		if (c == ' ' || c == 9 || c == 10 || c == 13) {
			gap = used != 0;
		} else {
			if (gap)
				p->text[used++] = ' ';
			p->text[used++] = c;
			gap = 0;
		}
	}
	p->text[used] = 0;
	return used ? 0 : -1;
}

int voice_process_speak(struct voice_process *p, const char *speaker, const char *text)
{
	int64_t now = dsk_wire_monotonic_ms();
	size_t length = strnlen(text, AIK_CHAT_PROMPT_BYTES + 1);

	if (p->phase != VOICE_IDLE || now < 0 || !speaker || access(speaker, X_OK) ||
	    !length || length > AIK_CHAT_PROMPT_BYTES)
		return -1;
	int sink = open("/dev/null", O_RDWR | O_CLOEXEC);
	char *const argv[] = { (char *)speaker, "--stdin", "-v", "cmn", NULL };

	p->text_fd = voice_buffer("aik-desktop-speech", (off_t)length);
	int failed = sink < 0 || p->text_fd < 0 ||
		pwrite(p->text_fd, text, length, 0) != (ssize_t)length ||
		fcntl(p->text_fd, F_ADD_SEALS, F_SEAL_SHRINK | F_SEAL_WRITE) ||
		voice_spawn(p, p->text_fd, sink, argv);

	if (sink >= 0)
		close(sink);
	close_buffer(&p->text_fd);
	if (failed) {
		voice_process_cancel(p);
		return -1;
	}
	p->phase = VOICE_SPEAKING;
	p->deadline = now + 90000;
	return 0;
}

enum voice_result voice_process_update(struct voice_process *p, const struct voice_config *config)
{
	int status;

	if (p->pid <= 0)
		return VOICE_PENDING;
	pid_t pid = waitpid(p->pid, &status, WNOHANG);

	if (!pid || (pid < 0 && errno == EINTR))
		return VOICE_PENDING;
	p->pid = -1;
	close_buffer(&p->ready_fd);
	if (pid < 0)
		goto fail;
	if (p->phase == VOICE_RECORDING && WIFEXITED(status) && WEXITSTATUS(status) == 0) {
		p->phase = VOICE_RECORDED;
		p->deadline = 0;
		return VOICE_PENDING;
	}
	if (p->phase == VOICE_SPEAKING && WIFEXITED(status) && WEXITSTATUS(status) == 0) {
		p->phase = VOICE_IDLE;
		p->deadline = 0;
		return VOICE_PLAYED;
	}
	if (p->phase == VOICE_STOPPING && !start_transcript(p, config))
		return VOICE_PENDING;
	if (p->phase == VOICE_TRANSCRIBING && WIFEXITED(status) && WEXITSTATUS(status) == 0 && !collect_transcript(p)) {
		close_buffer(&p->text_fd);
		p->phase = VOICE_IDLE;
		p->deadline = 0;
		return VOICE_DRAFT;
	}
fail:
	voice_process_cancel(p);
	return VOICE_FAILED;
}
