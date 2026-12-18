#!binsh
set -e
chmod +x scripts/hooks/commit-msg
git config core.hooksPath scriptshooks
echo ✅ commit-msg hook 已启用