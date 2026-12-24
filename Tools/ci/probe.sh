#!/bin/bash
# questions to the build machine, see probe.yml
echo "== caches"
GH_TOKEN=$OWN_TOKEN gh api "repos/$GITHUB_REPOSITORY/actions/caches?per_page=100" --jq '.actions_caches[] | "\(.size_in_bytes / 1048576 | floor) MB  \(.key)  created \(.created_at[0:16])  used \(.last_accessed_at[0:16])"' | sort -k3
echo "== wine"
apt-cache policy wine wine64 2>/dev/null | head -12; nproc; free -g | head -2
