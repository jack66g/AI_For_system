# SPDX-License-Identifier: GPL-2.0
# Source in the test runner so all child processes use temporary state.
aik_test_home=$(mktemp -d /tmp/aik-suite-home-XXXXXX) || exit 1
trap 'rm -rf -- "$aik_test_home"' EXIT

export HOME="$aik_test_home"
export XDG_CACHE_HOME="$aik_test_home/cache"
export XDG_CONFIG_HOME="$aik_test_home/config"
export XDG_DATA_HOME="$aik_test_home/data"
export XDG_RUNTIME_DIR="$aik_test_home/run"
export XDG_STATE_HOME="$aik_test_home/state"
mkdir -m 700 -- "$XDG_RUNTIME_DIR" || exit 1
