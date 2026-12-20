#!/bin/sh
# Hosted runners can fail DNS for every Ubuntu-owned mirror while kernel.org
# remains reachable. Keep the image's signed sources and original fallbacks.
set -eu
[ "$#" -gt 0 ] || { echo 'usage: ubuntu-apt.sh PACKAGE...' >&2; exit 2; }

sudo sh -eu -c '
  mirror=$1
  temporary=$(mktemp)
  trap '\''rm -f "$temporary"'\'' EXIT HUP INT TERM
  printf "https://mirrors.edge.kernel.org/ubuntu/\tpriority:0\n" > "$temporary"
  cat "$mirror" >> "$temporary"
  cat "$temporary" > "$mirror"
' sh /etc/apt/apt-mirrors.txt

# Retry transient mirror fetch failures, but fail if any index remains stale.
# A transfer that hangs without failing is never retried, so cap each
# connection: a stalled fetch aborts after 30 s and the next retry takes over.
# Measured on hosted runs: two 10-minute valgrind fetches stalled mid-download
# (runs 50672327942, 50678853468) and one index fetch hit a mirror mid-sync
# (run 50679249513), each failing the job that needed it.
sudo apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=30 -o Acquire::https::Timeout=30 \
  update --error-on=any
sudo apt-get -o Acquire::Retries=3 -o Acquire::http::Timeout=30 -o Acquire::https::Timeout=30 \
  install -y --no-install-recommends "$@"
