#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0
"""Trim a downloaded models.dev catalog into the OCC model snapshot (format /2).

The snapshot is the data file occ, the text UI and the desktop read model
facts from (user/ai-runtime/occ/models.dev.snapshot.json).  It keeps the
top-level shape of format /1 (`_meta` + `providers` -> `name`/`models`) and
the model keys the committed readers already take from the top level (id,
canonical_id, name, type, status, release_date, context_limit, max_output,
the four cost_* prices, tools), and adds the capability fields:

  reasoning         capabilities.reasoning as the catalog spells it
                    (supported, default, effort, toggle, budget)
  input             modalities.input folded to text / image / audio / video /
                    pdf; a value that folds to none of them is kept as it is
  api               base_url of the chat-completions / messages / responses
                    styles the model is served through, keyed by style
  recommended_api   the style the catalog recommends
  compat            the compatibility notes of those styles
                    (reasoning_field, max_tokens_field, ...)
  limit             context / output / input as the catalog gives them

A key the catalog does not give is not written; readers must tolerate a
missing key.  Only the chat and decision types are kept.  The `reasoning` key
of format /1 (a bool) is replaced by the object above; `supported` carries
the same fact.

Where the keys come from, checked against the published schema of models.dev
(packages/core/src/schema-v2.ts) and against the format /1 file:

  context_limit        limit.context (the same number as limit.context)
  max_output           limit.output
  cost_input_per_m     cost.text.input.price
  cost_output_per_m    cost.text.output.price
  cost_cache_read      cost.text.input.cache.read
  cost_cache_write     cost.text.input.cache.write.  When the catalog prices
                       it per cache lifetime ({5m,1h} or {30m,12h}), the
                       snapshot keeps the first of 5m, 30m, 1h, 12h that it
                       gives; format /1 took the 5m tier.
  tools                capabilities.tools.supported
  reasoning            capabilities.reasoning (format /1 wrote only `supported`)
  status               status: alpha / beta / deprecated, as before

Two facts about the catalog that are easy to read wrong:

  api.<style>.compatibility.reasoning_field names the field of the RESPONSE
  that carries the reasoning text (reasoning, reasoning_content,
  reasoning_text, reasoning_details).  It is allowed on chat-completions only
  and says nothing about how a request sets the effort.  How a request spells
  the effort is not in the catalog at all; occ_catalog.h keeps that table
  with the source of every row.
  recommended_api is the catalog's opinion for clients that support that
  style; the order of the api tables is what a client falls back to.

The input is downloaded data: it is only parsed here.  Run the script from
outside the directory that holds the download and pass the path:

  python3 -I build/gen_catalog_snapshot.py <api.json> --fetched-utc <UTC>
                    [--expect-sha256 <sha256 of the download>]

The output is one line of UTF-8 JSON with no trailing newline, like format
/1.  The same input and arguments always give the same bytes: providers and
models are sorted by id, keys are written in a fixed order and nothing is
taken from the clock (the time of the download is an argument).  Other modes:

  python3 -I build/gen_catalog_snapshot.py <api.json> --fetched-utc <UTC> --check
                    compare with the snapshot on disk, write nothing
  python3 -I build/gen_catalog_snapshot.py --selftest
                    small fixture: golden bytes and determinism
"""
import argparse
import datetime
import hashlib
import io
import json
import math
import os
import re
import shutil
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SNAPSHOT = os.path.join(ROOT, "user/ai-runtime/occ", "models.dev.snapshot.json")
FORMAT = "occ-catalog-snapshot/2"
SOURCE = "https://models.opencode.ai/experimental/v2.0/api.json"
NOTE = ("trimmed by build/gen_catalog_snapshot.py from the downloaded catalog; parsed by "
        "occ_llm/catalog.c and by the desktop's chat_process.c. A key the catalog does not "
        "give is not written. Values are the catalog's own words (effort levels are not "
        "translated).")
KEPT_TYPES = ("chat", "decision")
API_STYLES = ("chat-completions", "messages", "responses")
INPUT_KINDS = ("text", "image", "audio", "video", "pdf")
# cost.text.input.cache.write is one price, or prices by cache lifetime.  The
# snapshot keeps one: the first of these the catalog gives (format /1 took 5m).
CACHE_TTL = ("5m", "30m", "1h", "12h")
LIMIT_KEYS = ("context", "output", "input")
INPUT_LIMIT = 256 * 1024 * 1024
SIZE_LIMIT = 8 * 1024 * 1024
UTC_RE = re.compile(r"[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z")
SHA_RE = re.compile(r"[0-9a-f]{64}")
TYPE_NAME = re.compile(r"[a-z]{1,24}")
KEPT_FIELDS = {
    "id": "id",
    "canonical_id": "canonical_id",
    "name": "name",
    "type": "type",
    "status": "status",
    "release_date": "release_date",
    "context_limit": "limit.context",
    "max_output": "limit.output",
    "cost_input_per_m": "cost.text.input.price",
    "cost_output_per_m": "cost.text.output.price",
    "cost_cache_read": "cost.text.input.cache.read",
    "cost_cache_write": "cost.text.input.cache.write (first of %s when priced per cache lifetime)"
                        % "/".join(CACHE_TTL),
    "tools": "capabilities.tools.supported",
    "reasoning": "capabilities.reasoning (supported/default/effort/toggle/budget as in the catalog)",
    "input": "modalities.input folded to " + "/".join(INPUT_KINDS),
    "api": "api.<style>.base_url for " + "/".join(API_STYLES) + ", keyed by style",
    "recommended_api": "recommended_api",
    "compat": "api.<style>.compatibility for the same styles",
    "limit": "limit.context/output/input",
}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def number(value):
    """A finite JSON number (a bool is not one), else None."""
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return None
    return value if math.isfinite(value) else None


def text(value):
    """A non-empty string a C reader can hold, else None."""
    if not isinstance(value, str) or not value:
        return None
    require("\x00" not in value, "NUL in a kept string: %r" % value[:40])
    try:
        value.encode("utf-8")
    except UnicodeEncodeError:
        raise ValueError("unpaired surrogate in a kept string: %r" % value[:40])
    return value


def scalar(value):
    """True for a string, bool or finite number that is kept as it is."""
    return bool(text(value)) or isinstance(value, bool) or number(value) is not None


def object_at(container, key):
    """The object stored under `key`, or an empty one when there is none."""
    value = container.get(key) if isinstance(container, dict) else None
    return value if isinstance(value, dict) else {}


def bump(stats, key):
    stats[key] = stats.get(key, 0) + 1


def fold_input(values, stats):
    """modalities.input -> the kinds a reader knows, in a fixed order."""
    if not isinstance(values, list):
        return None
    kinds, extra = set(), set()
    for value in values:
        if not isinstance(value, str) or not value:
            continue
        kind = "pdf" if value == "application/pdf" else value.split("/", 1)[0]
        if kind in INPUT_KINDS:
            kinds.add(kind)
        else:
            extra.add(value)
            bump(stats, "input_unmapped")
    folded = [kind for kind in INPUT_KINDS if kind in kinds] + sorted(extra)
    return folded or None


def cache_price(side, name, stats):
    """cost.text.input.cache.<name>: one number, or none."""
    cache = object_at(side, "cache")
    value = cache.get(name)
    if name == "write" and isinstance(value, dict):
        for ttl in CACHE_TTL:
            price = number(value.get(ttl))
            if price is not None:
                bump(stats, "cache_write_by_ttl")
                return price
        bump(stats, "cache_write_without_ttl")
        return None
    return number(value)


def reasoning_of(capabilities):
    """capabilities.reasoning with the keys the catalog gives, else None."""
    reasoning = capabilities.get("reasoning")
    if not isinstance(reasoning, dict) or not isinstance(reasoning.get("supported"), bool):
        return None
    out = {"supported": reasoning["supported"]}
    default = reasoning.get("default")
    if isinstance(default, dict) and text(default.get("type")) and scalar(default.get("value")):
        out["default"] = {"type": default["type"], "value": default["value"]}
    effort = reasoning.get("effort")
    if isinstance(effort, list):
        levels = [level for level in (text(item) for item in effort) if level]
        if levels:
            out["effort"] = levels
    if isinstance(reasoning.get("toggle"), bool):
        out["toggle"] = reasoning["toggle"]
    budget = reasoning.get("budget")
    if isinstance(budget, dict):
        out["budget"] = {key: budget[key] for key in ("min", "max")
                         if number(budget.get(key)) is not None}
    return out


def compat_of(api, style):
    """The compatibility notes of one style: scalar values only, keys sorted."""
    notes = object_at(object_at(api, style), "compatibility")
    return {key: notes[key] for key in sorted(notes) if scalar(notes[key])} or None


def model_entry(key, model, stats):
    """One catalog model -> its snapshot entry, or None when it is not kept."""
    if not isinstance(model, dict):
        bump(stats, "skipped_not_object")
        return None
    model_id = text(model.get("id"))
    if model_id is None:
        bump(stats, "skipped_without_id")
        return None
    kind = model.get("type")
    if kind not in KEPT_TYPES:
        name = kind if isinstance(kind, str) and TYPE_NAME.fullmatch(kind) else "other"
        bump(stats, "dropped_" + name)
        return None
    bump(stats, "kept")
    capabilities = object_at(model, "capabilities")
    limit = object_at(model, "limit")
    text_cost = object_at(object_at(model, "cost"), "text")
    side_in = object_at(text_cost, "input")
    side_out = object_at(text_cost, "output")
    api = object_at(model, "api")
    entry = {"id": model_id}

    def put(name, value):
        if value is not None and value != {}:
            entry[name] = value

    put("canonical_id", text(model.get("canonical_id")))
    put("name", text(model.get("name")))
    entry["type"] = kind
    put("status", text(model.get("status")))
    put("release_date", text(model.get("release_date")))
    put("context_limit", number(limit.get("context")))
    put("max_output", number(limit.get("output")))
    put("cost_input_per_m", number(side_in.get("price")))
    put("cost_output_per_m", number(side_out.get("price")))
    put("cost_cache_read", cache_price(side_in, "read", stats))
    put("cost_cache_write", cache_price(side_in, "write", stats))
    tools = object_at(capabilities, "tools")
    if isinstance(tools.get("supported"), bool):
        entry["tools"] = tools["supported"]
    put("reasoning", reasoning_of(capabilities))
    put("input", fold_input(object_at(model, "modalities").get("input"), stats))
    styles, notes = {}, {}
    for style in API_STYLES:
        base_url = text(object_at(api, style).get("base_url"))
        if base_url:
            styles[style] = base_url
        compat = compat_of(api, style)
        if compat:
            notes[style] = compat
    put("api", styles)
    put("recommended_api", text(model.get("recommended_api")))
    put("compat", notes)
    put("limit", {name: limit[name] for name in LIMIT_KEYS if number(limit.get(name)) is not None})
    for name in ("reasoning", "input", "api", "compat", "limit"):
        if name in entry:
            bump(stats, "has_" + name)
    return entry


def build(raw, fetched_utc, source, max_bytes):
    """The snapshot bytes for a catalog file.  `raw` is the file's exact bytes."""
    require(len(raw) <= INPUT_LIMIT, "catalog is larger than %d bytes" % INPUT_LIMIT)
    try:
        catalog = json.loads(raw.decode("utf-8"))
    except (UnicodeDecodeError, ValueError) as exc:
        raise ValueError("catalog is not UTF-8 JSON: %s" % exc)
    require(isinstance(catalog, dict), "catalog top level is not an object")
    # The experimental v2 file is the provider map itself; a file that nests
    # it under "providers" is read through that key.
    nested = object_at(catalog, "providers")
    source_map = nested if nested and "models" not in nested else catalog
    stats, providers, seen = {}, {}, set()
    for provider_id in sorted(source_map):
        provider = source_map[provider_id]
        if not isinstance(provider, dict) or not isinstance(provider.get("models"), dict):
            bump(stats, "skipped_provider")
            continue
        entries = {}
        for key in sorted(provider["models"]):
            entry = model_entry(key, provider["models"][key], stats)
            if entry is None:
                continue
            require((provider_id, entry["id"]) not in seen,
                    "duplicate model id %s/%s" % (provider_id, entry["id"]))
            seen.add((provider_id, entry["id"]))
            entries[entry["id"]] = entry
        if not entries:
            continue
        out = {}
        name = text(provider.get("name"))
        if name:
            out["name"] = name
        out["models"] = dict(sorted(entries.items()))
        providers[provider_id] = out
    require(seen, "catalog has no chat or decision model")
    meta = {
        "format": FORMAT,
        "source": source,
        "fetched_utc": fetched_utc,
        "original_sha256": hashlib.sha256(raw).hexdigest(),
        "original_bytes": len(raw),
        "kept_types": list(KEPT_TYPES),
        "providers": len(providers),
        "models": len(seen),
        "kept_fields": KEPT_FIELDS,
        "note": NOTE,
    }
    data = json.dumps({"_meta": meta, "providers": providers},
                      ensure_ascii=False, separators=(",", ":"), allow_nan=False).encode("utf-8")
    require(len(data) <= max_bytes,
            "snapshot is %d bytes, over the limit of %d (--max-bytes)" % (len(data), max_bytes))
    return data, stats


def report(stats, data):
    dropped = sorted((name[8:], count) for name, count in stats.items() if name.startswith("dropped_"))
    skipped = sum(count for name, count in stats.items() if name.startswith("skipped_"))
    print("catalog: %d models kept, %d dropped by type (%s), %d skipped" %
          (stats.get("kept", 0), sum(count for _, count in dropped),
           ", ".join("%s %d" % item for item in dropped) or "none", skipped), file=sys.stderr)
    notes = []
    if stats.get("cache_write_by_ttl"):
        notes.append("%d cache-write prices taken by cache lifetime" % stats["cache_write_by_ttl"])
    if stats.get("input_unmapped"):
        notes.append("%d input values fold to no known kind and are kept as they are"
                     % stats["input_unmapped"])
    print("snapshot: %d bytes; models with reasoning %d, input %d, api %d, compat %d, limit %d%s" %
          (len(data), stats.get("has_reasoning", 0), stats.get("has_input", 0), stats.get("has_api", 0),
           stats.get("has_compat", 0), stats.get("has_limit", 0),
           "; " + "; ".join(notes) if notes else ""), file=sys.stderr)


def write(path, data):
    """Replace the snapshot through a staged file, keeping the mode it has."""
    try:
        mode = os.stat(path).st_mode & 0o777
    except OSError:
        mode = 0o644
    temporary = None
    try:
        descriptor, temporary = tempfile.mkstemp(dir=os.path.dirname(os.path.abspath(path)),
                                                 prefix=".models.dev.snapshot.")
        with os.fdopen(descriptor, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        os.chmod(temporary, mode)
        os.replace(temporary, path)
        temporary = None
    finally:
        if temporary is not None:
            try:
                os.unlink(temporary)
            except OSError:
                pass


def check(path, data, fetched):
    """0 when the snapshot on disk is the one this input gives."""
    try:
        with open(path, "rb") as stream:
            current = stream.read()
    except OSError as exc:
        print("catalog snapshot: MISSING %s (%s)" % (path, exc.strerror), file=sys.stderr)
        return 1
    if current != data:
        print("catalog snapshot: DRIFT; regenerate with --fetched-utc %s "
              "(or the time of the newer download)" % fetched, file=sys.stderr)
        return 1
    print("catalog snapshot: OK (%d bytes)" % len(data))
    return 0


def check_utc(value):
    require(value is not None, "--fetched-utc is required (YYYY-MM-DDTHH:MM:SSZ)")
    valid = isinstance(value, str) and UTC_RE.fullmatch(value) is not None
    if valid:
        try:
            datetime.datetime.strptime(value, "%Y-%m-%dT%H:%M:%SZ")
        except ValueError:
            valid = False
    require(valid, "--fetched-utc must be a real UTC time, YYYY-MM-DDTHH:MM:SSZ")
    return value


FIXTURE = {
    "zeta": {
        "name": "Zeta 云", "env": ["ZETA_KEY"], "doc": "https://zeta.example/docs",
        "models": {
            "z-2": {
                "id": "z-2", "name": "Z 2", "canonical_id": "lab/z-2", "type": "chat", "status": "beta",
                "release_date": "2026-01", "last_updated": "2026-02-03", "family": "z",
                "modalities": {"input": ["video/mp4", "application/pdf", "text", "image/png", "audio/wav",
                                         "model/x-odd"], "output": ["text"]},
                "capabilities": {"tools": {"supported": True},
                                 "reasoning": {"supported": True, "toggle": True,
                                               "effort": ["low", "high", "max"],
                                               "default": {"type": "effort", "value": "high"},
                                               "budget": {"min": 1024, "max": 63999}}},
                "limit": {"context": 1000000, "input": 900000, "output": 32768},
                "cost": {"text": {"input": {"price": 0.27, "cache": {"read": 0.05,
                                                                     "write": {"1h": 1.5, "5m": 0.5}}},
                                  "output": {"price": 1.1}},
                         "image": {"input": {"price": 9}}},
                "api": {"messages": {"base_url": "https://zeta.example/anthropic"},
                        "converse": {"base_url": "https://converse.example",
                                     "compatibility": {"media_input": "root"}},
                        "chat-completions": {"base_url": "https://${ZETA_HOST}/v1",
                                             "compatibility": {"max_tokens_field": "max_tokens",
                                                               "reasoning_field": "reasoning_content"},
                                             "capabilities": {"tools": {"choice": ["auto"]}}}},
                "recommended_api": "messages",
            },
            "z-1": {
                "id": "z-1", "name": "Z 1", "type": "decision", "release_date": "2025-12-31",
                "modalities": {"input": ["text"], "output": ["decision"]},
                "capabilities": {"tools": {"supported": False}, "reasoning": {"supported": False}},
                "limit": {"context": 32000},
                "api": {"systemone": {"base_url": "https://zeta.example"}},
                "recommended_api": "systemone",
            },
            "z-embed": {"id": "z-embed", "name": "Z Embed", "type": "embedding"},
            "ghost": {"name": "Ghost", "type": "chat"},
            "junk": "oops",
        },
    },
    "alpha-lab": {
        "name": "Alpha Lab", "env": [], "doc": "https://alpha.example",
        "models": {
            "a1": {
                "id": "a1", "name": "A1", "canonical_id": None, "type": "chat",
                "release_date": "2026-02-03",
                "modalities": {"input": ["text/plain", "image/jpeg"], "output": ["text"]},
                "capabilities": {"tools": {"supported": True},
                                 "reasoning": {"supported": True, "effort": ["none", "low", "high"],
                                               "default": {"type": "toggle", "value": False}}},
                "limit": {"context": 200000, "output": 0},
                "cost": {"text": {"input": {"price": 2}, "output": {"price": 8}}},
                "api": {"chat-completions": {"base_url": "https://api.alpha.example/v1"}},
                "recommended_api": "chat-completions",
            },
        },
    },
    "empty": {"name": "Empty", "models": {}},
}


def flipped(value, key=None):
    """The same data with every object's keys in the opposite order."""
    if isinstance(value, dict):
        return {name: flipped(value[name], name) for name in reversed(list(value))}
    if isinstance(value, list) and key == "input":
        return list(reversed(value))
    return value


def expected_document(raw, fetched):
    """What the fixture must give, written out by hand."""
    return {
        "_meta": {
            "format": FORMAT, "source": SOURCE, "fetched_utc": fetched,
            "original_sha256": hashlib.sha256(raw).hexdigest(), "original_bytes": len(raw),
            "kept_types": ["chat", "decision"], "providers": 2, "models": 3,
            "kept_fields": KEPT_FIELDS, "note": NOTE,
        },
        "providers": {
            "alpha-lab": {"name": "Alpha Lab", "models": {
                "a1": {"id": "a1", "name": "A1", "type": "chat", "release_date": "2026-02-03",
                       "context_limit": 200000, "max_output": 0, "cost_input_per_m": 2,
                       "cost_output_per_m": 8, "tools": True,
                       "reasoning": {"supported": True,
                                     "default": {"type": "toggle", "value": False},
                                     "effort": ["none", "low", "high"]},
                       "input": ["text", "image"],
                       "api": {"chat-completions": "https://api.alpha.example/v1"},
                       "recommended_api": "chat-completions",
                       "limit": {"context": 200000, "output": 0}},
            }},
            "zeta": {"name": "Zeta 云", "models": {
                "z-1": {"id": "z-1", "name": "Z 1", "type": "decision",
                        "release_date": "2025-12-31", "context_limit": 32000, "tools": False,
                        "reasoning": {"supported": False}, "input": ["text"],
                        "recommended_api": "systemone", "limit": {"context": 32000}},
                "z-2": {"id": "z-2", "canonical_id": "lab/z-2", "name": "Z 2", "type": "chat",
                        "status": "beta", "release_date": "2026-01", "context_limit": 1000000,
                        "max_output": 32768, "cost_input_per_m": 0.27, "cost_output_per_m": 1.1,
                        "cost_cache_read": 0.05, "cost_cache_write": 0.5, "tools": True,
                        "reasoning": {"supported": True,
                                      "default": {"type": "effort", "value": "high"},
                                      "effort": ["low", "high", "max"], "toggle": True,
                                      "budget": {"min": 1024, "max": 63999}},
                        "input": ["text", "image", "audio", "video", "pdf", "model/x-odd"],
                        "api": {"chat-completions": "https://${ZETA_HOST}/v1",
                                "messages": "https://zeta.example/anthropic"},
                        "recommended_api": "messages",
                        "compat": {"chat-completions": {"max_tokens_field": "max_tokens",
                                                        "reasoning_field": "reasoning_content"}},
                        "limit": {"context": 1000000, "output": 32768, "input": 900000}},
            }},
        },
    }


def selftest():
    fetched = "2026-01-02T03:04:05Z"
    raw = json.dumps(FIXTURE, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
    data, stats = build(raw, fetched, SOURCE, SIZE_LIMIT)

    def refuses(fragment, call):
        try:
            call()
        except ValueError as exc:
            require(fragment in str(exc), "wrong error for %r: %s" % (fragment, exc))
        else:
            raise ValueError("accepted input that must be refused: %s" % fragment)

    golden = json.dumps(expected_document(raw, fetched), ensure_ascii=False,
                        separators=(",", ":")).encode("utf-8")
    if data != golden:
        at = next((i for i, pair in enumerate(zip(data, golden)) if pair[0] != pair[1]),
                  min(len(data), len(golden)))
        raise ValueError("fixture does not give the golden bytes; first difference at byte %d:\n"
                         "  got:    %s\n  golden: %s" % (at, data[at:at + 70], golden[at:at + 70]))
    require(not data.endswith(b"\n"), "written as one line with no trailing newline, like format /1")
    require("云".encode("utf-8") in data, "non-ASCII text is kept as UTF-8, not escaped")
    require(b'"cost_input_per_m":0.27,"cost_output_per_m":1.1,"cost_cache_read":0.05,'
            b'"cost_cache_write":0.5,"tools":true' in data, "numbers keep the catalog's spelling")
    require((stats.get("kept"), stats.get("dropped_embedding"), stats.get("skipped_without_id"),
             stats.get("skipped_not_object")) == (3, 1, 1, 1), "drop and skip accounting")
    require((stats.get("has_reasoning"), stats.get("has_input"), stats.get("has_api"),
             stats.get("has_compat"), stats.get("has_limit")) == (3, 3, 2, 1, 3), "field accounting")
    require((stats.get("cache_write_by_ttl"), stats.get("input_unmapped")) == (1, 1),
            "cache lifetime and unmapped input accounting")
    require(build(raw, fetched, SOURCE, SIZE_LIMIT)[0] == data,
            "the same input does not give the same bytes")
    other = json.dumps(flipped(FIXTURE), ensure_ascii=False, indent=1).encode("utf-8")
    other_data = build(other, fetched, SOURCE, SIZE_LIMIT)[0]
    marker = b',"providers":{'
    require(other_data[other_data.index(marker):] == data[data.index(marker):],
            "output depends on the order of the catalog's keys")

    refuses("catalog top level is not an object", lambda: build(b"[1]", fetched, SOURCE, SIZE_LIMIT))
    refuses("catalog is not UTF-8 JSON", lambda: build(b"{", fetched, SOURCE, SIZE_LIMIT))
    refuses("catalog is not UTF-8 JSON", lambda: build(b"\xff{}", fetched, SOURCE, SIZE_LIMIT))
    refuses("duplicate model id p/x",
            lambda: build(b'{"p":{"models":{"a":{"id":"x","type":"chat"},'
                              b'"b":{"id":"x","type":"chat"}}}}', fetched, SOURCE, SIZE_LIMIT))
    refuses("NUL in a kept string",
            lambda: build(b'{"p":{"models":{"a":{"id":"a","type":"chat","name":"a\\u0000b"}}}}',
                          fetched, SOURCE, SIZE_LIMIT))
    refuses("has no chat or decision model",
            lambda: build(b'{"p":{"models":{"a":{"id":"a","type":"image"}}}}',
                          fetched, SOURCE, SIZE_LIMIT))
    refuses("over the limit", lambda: build(raw, fetched, SOURCE, 64))
    refuses("--fetched-utc is required", lambda: check_utc(None))
    refuses("real UTC time", lambda: check_utc("2026-02-30T00:00:00Z"))
    refuses("real UTC time", lambda: check_utc("2026-03-04 05:06:07"))

    directory = tempfile.mkdtemp(prefix="catalog-snapshot-selftest-")
    saved = sys.argv, sys.stdout, sys.stderr
    try:
        catalog_path = os.path.join(directory, "api.json")
        output_path = os.path.join(directory, "snapshot.json")
        with open(catalog_path, "wb") as stream:
            stream.write(raw)

        def run(*arguments):
            """main() with these arguments; what it prints is swallowed."""
            sys.argv = ["gen_catalog_snapshot.py"] + list(arguments)
            sys.stdout, sys.stderr = io.StringIO(), io.StringIO()
            try:
                return main()
            except SystemExit as exc:
                return exc.code

        written = (catalog_path, "--output", output_path, "--fetched-utc", fetched)
        require(run(*written, "--expect-sha256", hashlib.sha256(raw).hexdigest()) == 0 and
                open(output_path, "rb").read() == data, "write mode")
        require(run(*written, "--check") == 0, "check mode against the snapshot just written")
        require(run(catalog_path, "--output", output_path, "--fetched-utc", "2026-01-02T03:04:06Z",
                    "--check") == 1, "check mode does not report drift")
        require(run(*written, "--output", os.path.join(directory, "missing", "snapshot.json"),
                    "--check") == 1, "check mode does not report a missing snapshot")
        require(run(*written, "--expect-sha256", "0" * 64) == 1,
                "a catalog that is not the expected download is refused")
        require(run(catalog_path, "--output", output_path) == 2,
                "a missing --fetched-utc is a usage error")
    finally:
        sys.argv, sys.stdout, sys.stderr = saved
        shutil.rmtree(directory, ignore_errors=True)
    print("catalog snapshot selftest: OK (%d fixture bytes -> %d snapshot bytes)" % (len(raw), len(data)))
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("catalog", nargs="?", help="the downloaded api.json; it is only parsed")
    parser.add_argument("--output", default=SNAPSHOT,
                        help="snapshot to write or check (default: the committed one)")
    parser.add_argument("--fetched-utc", help="when the download was taken: YYYY-MM-DDTHH:MM:SSZ")
    parser.add_argument("--source", default=SOURCE, help="URL the catalog was downloaded from")
    parser.add_argument("--expect-sha256", help="refuse a catalog whose sha256 is not this")
    parser.add_argument("--max-bytes", type=int, default=SIZE_LIMIT,
                        help="largest snapshot accepted (default: 8 MiB)")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true",
                      help="compare with the snapshot on disk, write nothing")
    mode.add_argument("--selftest", action="store_true",
                      help="small fixture: golden bytes and determinism")
    args = parser.parse_args()
    if args.selftest:
        try:
            return selftest()
        except ValueError as exc:
            print("catalog snapshot selftest: FAIL (%s)" % exc, file=sys.stderr)
            return 1
    if not args.catalog:
        parser.error("a catalog file is required unless --selftest is given")
    try:
        fetched = check_utc(args.fetched_utc)
    except ValueError as exc:
        parser.error(str(exc))
    try:
        if args.expect_sha256 is not None:
            require(SHA_RE.fullmatch(args.expect_sha256) is not None,
                    "--expect-sha256 must be 64 lowercase hex digits")
        require(os.stat(args.catalog).st_size <= INPUT_LIMIT,
                "catalog is larger than %d bytes" % INPUT_LIMIT)
        with open(args.catalog, "rb") as stream:
            raw = stream.read()
        if args.expect_sha256 is not None:
            require(hashlib.sha256(raw).hexdigest() == args.expect_sha256,
                    "catalog sha256 is not the expected download (--expect-sha256)")
        data, stats = build(raw, fetched, args.source, args.max_bytes)
    except (OSError, ValueError) as exc:
        print("catalog snapshot: %s" % exc, file=sys.stderr)
        return 1
    report(stats, data)
    if args.check:
        return check(args.output, data, fetched)
    try:
        write(args.output, data)
    except OSError as exc:
        print("catalog snapshot: cannot write %s (%s)" % (args.output, exc), file=sys.stderr)
        return 1
    print("%s  %s" % (hashlib.sha256(data).hexdigest(), args.output))
    return 0


if __name__ == "__main__":
    sys.exit(main())
