#!/bin/bash
# W78 pre-commit secret scan
cd /home/<user>/aikernel-repo-alpha11 || exit 1
echo "=== staged file count ==="
git diff --cached --name-only | wc -l
# 口令模式改为运行时从环境读取（2026-11-30 清洗）
git grep -n -e '<redacted>' -- . ; echo "scan1_rc=$?"
echo "=== scan2: PRIVATE KEY locations ==="
git grep -l 'PRIVATE KEY' -- . ; echo "scan2_rc=$?"
# 口令模式改为运行时从环境读取（2026-11-30 清洗）
# 口令模式改为运行时从环境读取（2026-11-30 清洗）
git diff --cached | grep -inE 'api_key *[:=] *"[A-Za-z0-9_-]{16,}"' | head -5
git diff --cached | grep -inE 'token *[:=] *"[A-Za-z0-9_-]{16,}"' | head -5
git diff --cached | grep -inE 'sk-[A-Za-z0-9]{20,}' | head -5
git diff --cached | grep -inE 'Bearer [A-Za-z0-9._-]{20,}' | head -5
echo "scan3 done"
echo "=== scan4: forbidden staged paths ==="
git diff --cached --name-only | grep -iE '\.(pem|key|iso|tar|log|o|a|ko)$|model\.toml|api-token|known_hosts|__pycache__' ; echo "scan4_rc=$?"
echo "=== scan5: new-file sanity (staged new files) ==="
git diff --cached --diff-filter=A --name-only | wc -l
echo "ALL_SCANS_DONE"
