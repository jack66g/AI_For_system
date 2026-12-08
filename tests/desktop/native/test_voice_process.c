/* SPDX-License-Identifier: GPL-2.0 */
#define _POSIX_C_SOURCE 200809L
#include "voice_process.h"

#include <assert.h>
#include <errno.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static volatile sig_atomic_t finished;

static void finish_capture(int sig)
{
	(void)sig;
	finished = 1;
}

static int fixture_record(void)
{
	struct sigaction action = { .sa_handler = finish_capture };
	unsigned char sample[6400];

	sigemptyset(&action.sa_mask);
	assert(!sigaction(SIGINT, &action, NULL));
	memset(sample, 27, sizeof(sample));
	assert(fwrite(sample, 1, sizeof(sample), stdout) == sizeof(sample));
	assert(!fflush(stdout));
	while (!finished)
		(void)nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
	return 0;
}

static int fixture_recognize(void)
{
	unsigned char header[44], sample[6400];

	assert(fread(header, 1, sizeof(header), stdin) == sizeof(header));
	assert(!memcmp(header, "RIFF", 4) && !memcmp(header + 8, "WAVEfmt ", 8));
	assert(header[22] == 1 && header[24] == 128 && header[25] == 62 && header[34] == 16);
	assert(header[40] == 0 && header[41] == 25);
	assert(fread(sample, 1, sizeof(sample), stdin) == sizeof(sample) && getchar() == EOF);
	assert(sample[0] == 27 && sample[sizeof(sample) - 1] == 27);
	if (getenv("AIK_VOICE_TEST_FAILURE"))
		return 1;
	puts("  听写测试\n 下一行  ");
	return 0;
}

static void wait_recording(const struct voice_process *p)
{
	for (size_t retries = 0; retries < 300; ++retries) {
		if (lseek(p->audio_fd, 0, SEEK_CUR) >= 6444)
			return;
		(void)nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
	}
	assert(!"recorder produced no fixture audio");
}

static enum voice_result until_exit(struct voice_process *p, const struct voice_config *config)
{
	for (;;) {
		struct pollfd ready = { .fd = p->ready_fd, .events = POLLIN };
		assert(poll(&ready, 1, 5000) == 1);
		enum voice_result result = voice_process_update(p, config);
		if (result != VOICE_PENDING)
			return result;
	}
}

static void test_recorder_stops_when_seat_exits(const struct voice_config *config)
{
	int link[2], status;
	pid_t recorder;

	assert(!prctl(PR_SET_CHILD_SUBREAPER, 1));
	assert(!pipe(link));
	pid_t stage = fork();
	assert(stage >= 0);
	if (stage == 0) {
		struct voice_process p = { .ready_fd = -1, .audio_fd = -1, .text_fd = -1, .pid = -1 };

		close(link[0]);
		assert(!voice_process_start(&p, config));
		wait_recording(&p);
		assert(write(link[1], &p.pid, sizeof(p.pid)) == sizeof(p.pid));
		_exit(0);
	}
	close(link[1]);
	assert(read(link[0], &recorder, sizeof(recorder)) == sizeof(recorder));
	close(link[0]);
	assert(waitpid(stage, &status, 0) == stage && WIFEXITED(status) && WEXITSTATUS(status) == 0);
	for (size_t attempt = 0; attempt < 300; ++attempt) {
		if (waitpid(recorder, &status, WNOHANG) == recorder) {
			assert(WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL);
			return;
		}
		(void)nanosleep(&(struct timespec){ .tv_nsec = 10000000 }, NULL);
	}
	kill(recorder, SIGKILL);
	waitpid(recorder, NULL, 0);
	assert(!"recorder survived loss of its desktop process");
}

int main(int argc, char **argv)
{
	if (argc > 1 && !strcmp(argv[1], "-q"))
		return fixture_record();
	if (argc > 1 && !strcmp(argv[1], "-m")) {
		assert(argc == 11 && !strcmp(argv[8], "-ac") && !strcmp(argv[9], "400"));
		return fixture_recognize();
	}
	if (argc > 1 && !strcmp(argv[1], "--stdin")) {
		char text[64];

		assert(fgets(text, sizeof(text), stdin) && !strcmp(text, "语音回复测试") && getchar() == EOF);
		return 0;
	}
	assert(argc == 1 && argv[0][0] == '/');
	struct voice_config config = { argv[0], argv[0], argv[0] };
	struct voice_process p = { .ready_fd = -1, .audio_fd = -1, .text_fd = -1, .pid = -1 };

	assert(!voice_process_start(&p, &config) && p.phase == VOICE_RECORDING);
	wait_recording(&p);
	assert(!voice_process_release(&p, &config) && p.phase == VOICE_STOPPING);
	assert(until_exit(&p, &config) == VOICE_DRAFT);
	assert(p.phase == VOICE_IDLE && !strcmp(p.text, "听写测试 下一行"));
	assert(p.audio_fd == -1 && p.text_fd == -1 && p.ready_fd == -1 && p.pid == -1);
	voice_process_cancel(&p);
	assert(!voice_process_start(&p, &config));
	wait_recording(&p);
	pid_t recorder = p.pid;
	voice_process_cancel(&p);
	assert(kill(recorder, 0) < 0 && errno == ESRCH && !p.text[0]);
	test_recorder_stops_when_seat_exits(&config);
	assert(!setenv("AIK_VOICE_TEST_FAILURE", "1", 1));
	assert(!voice_process_start(&p, &config));
	wait_recording(&p);
	assert(!voice_process_release(&p, &config));
	assert(until_exit(&p, &config) == VOICE_FAILED && !p.text[0]);
	config.model = "/dev/null";
	assert(voice_process_start(&p, &config) && p.phase == VOICE_IDLE);
	assert(!voice_process_speak(&p, argv[0], "语音回复测试") && p.phase == VOICE_SPEAKING);
	assert(until_exit(&p, &config) == VOICE_PLAYED && p.phase == VOICE_IDLE);
	assert(voice_process_speak(&p, argv[0], "") && p.phase == VOICE_IDLE);
	puts("Voice process: bounded WAV, explicit release, transcript, cancellation, seat death and missing model passed.");
	return 0;
}
