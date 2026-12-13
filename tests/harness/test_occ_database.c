/* SPDX-License-Identifier: GPL-2.0 */
#include "occ_core/task.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
	char error[160] = "";
	occ_db *db;
	occ_session_row session;
	int rc;

	if (argc < 3 || argc > 5)
		return 2;
	db = !strcmp(argv[1], "readonly")
		? occ_db_open_readonly(argv[2], error, sizeof(error))
		: occ_db_open(argv[2], error, sizeof(error));
	if (!db) {
		fprintf(stderr, "%s\n", error);
		return 1;
	}
	if (argc == 3 && !strcmp(argv[1], "create")) {
		rc = occ_session_create(db, "fixture-model", &session, error, sizeof(error));
		if (!rc)
			rc = occ_session_set_title(db, session.id, "真实会话·桌面测试",
						   error, sizeof(error));
		if (!rc)
			puts(session.id);
	} else if (argc == 5 && !strcmp(argv[1], "title")) {
		rc = occ_session_set_title(db, argv[3], argv[4], error, sizeof(error));
	} else if (argc == 5 && !strcmp(argv[1], "user")) {
		char id[OCC_ID_LEN];

		rc = occ_msg_add_user(db, argv[3], argv[4], id, sizeof(id), error, sizeof(error));
		if (!rc)
			puts(id);
	} else if (argc == 5 && !strcmp(argv[1], "answer")) {
		char id[OCC_ID_LEN];

		rc = occ_msg_add_assistant(db, argv[3], argv[4], "fixture-reasoning-hidden",
					  NULL, 0, NULL, 0, "stop", id, sizeof(id),
					  error, sizeof(error));
		if (!rc)
			puts(id);
	} else if (argc >= 4 && !strcmp(argv[1], "task")) {
		occ_task_row task;
		const char *title = argc == 5 ? argv[4] : "桌面任务·测试";

		rc = occ_task_create(db, argv[3], title, "{\"goal\":\"fixture-brief-hidden\"}",
				     0, &task, error, sizeof(error));
		if (!rc) {
			puts(task.id);
			occ_task_row_free(&task);
		}
	} else if (argc == 4 && !strcmp(argv[1], "dispatch")) {
		rc = occ_task_dispatch(db, argv[3], NULL, error, sizeof(error));
	} else if (argc == 4 && !strcmp(argv[1], "review")) {
		rc = occ_task_review(db, argv[3], "{\"text\":\"fixture-result-hidden\"}", error, sizeof(error));
	} else if (argc == 4 && !strcmp(argv[1], "done")) {
		rc = occ_task_verdict(db, argv[3], 1, "{\"text\":\"fixture-verdict-hidden\"}", error, sizeof(error));
	} else if (argc == 4 && !strcmp(argv[1], "notes")) {
		rc = 0;
		for (int i = 0; i < 70 && !rc; ++i)
			rc = occ_task_note(db, argv[3], "{\"text\":\"fixture-note-hidden\"}",
					   error, sizeof(error));
	} else if (argc == 4 && !strcmp(argv[1], "running")) {
		rc = occ_session_set_status(db, argv[3], OCC_ST_RUNNING, error, sizeof(error));
	} else if (argc == 4 && !strcmp(argv[1], "readonly")) {
		rc = (occ_session_set_status(db, argv[3], OCC_ST_RUNNING, error, sizeof(error)) != 0 &&
		      occ_session_get(db, argv[3], &session, error, sizeof(error)) == 1 &&
		      !strcmp(session.status, OCC_ST_ACTIVE)) ? 0 : -1;
	} else {
		rc = -1;
	}
	occ_db_close(db);
	if (rc)
		fprintf(stderr, "%s\n", error);
	return rc ? 1 : 0;
}
