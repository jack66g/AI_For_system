#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Render one version's entry in the factory release history."""

import re


NOTE_HEADING = re.compile(r"(?m)^\d+(?:\.\d+)+:")


def update_history(history, version, notes):
    short_version = version.removeprefix("0.1.0-alpha.")
    headings = list(NOTE_HEADING.finditer(notes))
    selected = notes
    if headings:
        selected = ""
        for index, heading in enumerate(headings):
            if heading.group() == f"{short_version}:":
                end = headings[index + 1].start() if index + 1 < len(headings) else len(notes)
                selected = notes[heading.start():end]
                break

    suffix = f" version={version}"
    summary = " ".join(selected.split()) or "No release note recorded."
    entry = summary + suffix

    # Migrate the exact multi-release block emitted by the old renderer.
    # History for any other version stays untouched.
    if "\n" in notes:
        legacy = re.compile(r"(?m)^" + re.escape(notes + suffix) + r"$")
        history = legacy.sub(lambda _: entry, history)

    lines = history.splitlines()
    existing = [line for line in lines if line.endswith(suffix)]
    if existing == [entry]:
        return history
    keep = [line for line in lines if not line.endswith(suffix)]
    at = lines.index(existing[0]) if existing else len(keep)
    keep.insert(at, entry)
    return "\n".join(keep) + "\n"
