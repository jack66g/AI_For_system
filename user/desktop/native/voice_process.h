/* SPDX-License-Identifier: GPL-2.0 */
#ifndef AIK_DESKTOP_VOICE_PROCESS_H
#define AIK_DESKTOP_VOICE_PROCESS_H

#include "desktop/occ_chat.h"

#include <stdint.h>
#include <sys/types.h>

enum voice_phase { VOICE_IDLE, VOICE_RECORDING, VOICE_STOPPING, VOICE_RECORDED, VOICE_TRANSCRIBING, VOICE_SPEAKING };
enum voice_result { VOICE_PENDING, VOICE_DRAFT, VOICE_PLAYED, VOICE_FAILED };

struct voice_config {
	const char *recorder, *recognizer, *model;
};

struct voice_process {
	enum voice_phase phase;
	int ready_fd, audio_fd, text_fd;
	pid_t pid;
	int64_t deadline;
	char text[AIK_CHAT_PROMPT_BYTES + 1];
};

int voice_process_start(struct voice_process *, const struct voice_config *);
int voice_process_release(struct voice_process *, const struct voice_config *);
int voice_process_speak(struct voice_process *, const char *speaker, const char *text);
enum voice_result voice_process_update(struct voice_process *, const struct voice_config *);
void voice_process_cancel(struct voice_process *);

#endif
