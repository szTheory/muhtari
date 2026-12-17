#!/bin/sh
# Planning records live in a private repository cloned at .planning/, which this
# repository ignores, so the owner's notes never enter a public commit.
# Maintainer only; building, testing and CI do not use it.
#
#   scripts/planning.sh init             clone it, or fast-forward the clone
#   scripts/planning.sh sync [message]   commit and push planning changes
#   scripts/planning.sh commit [message] commit them without pushing
set -eu

cd "$(git rev-parse --show-toplevel)"

# A hook exports GIT_DIR and GIT_INDEX_FILE for this repository. Clear them so
# these commands act on the planning repository.
plan() {
  env -u GIT_DIR -u GIT_WORK_TREE -u GIT_INDEX_FILE -u GIT_PREFIX git -C .planning "$@"
}

require() {
  [ -d .planning/.git ] || {
    echo "planning: no clone at .planning; run scripts/planning.sh init" >&2
    exit 1
  }
}

commit() {
  [ -n "$(plan status --porcelain)" ] || return 0
  plan add -A
  plan commit -q -m "${1:-planning: sync}"
}

case ${1:-} in
  init)
    if [ -d .planning/.git ]; then
      plan pull -q --ff-only
    else
      git clone -q https://github.com/szTheory/muhtari-planning.git .planning
    fi
    ;;
  commit)
    require
    commit "${2:-}"
    ;;
  sync)
    require
    commit "${2:-}"
    plan push -q origin HEAD:main
    ;;
  *)
    echo "usage: $0 init|commit|sync" >&2
    exit 2
    ;;
esac
