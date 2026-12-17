#!/bin/sh
# Fault prevented: planning records left uncommitted or unpushed while the
# check of them passes.
# usage: planning_control.sh PLANNING_SH WORKDIR
set -eu
unset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE GIT_PREFIX
planning=$1
work=$2
rm -rf "$work"
mkdir -p "$work"
cd "$work"
git init -q --bare -b main origin.git
# planning.sh acts on the repository it is run in, so the fixture needs its own
# or the maintainer's clone above the build tree would be checked.
git init -q outer
cd outer

fail() {
  echo "planning_control: $1" >&2
  cat ../err >&2
  exit 1
}
passes() {
  sh "$planning" check 2> ../err || fail "$1: check failed"
}
refuses() {
  if sh "$planning" check 2> ../err; then
    fail "$1: check passed"
  fi
  grep -q "$2" ../err || fail "$1: no '$2' on stderr"
}
unchanged() {
  before="$(git -C .planning rev-parse HEAD) $(git -C ../origin.git rev-parse main)"
  refuses "$1" "$2"
  after="$(git -C .planning rev-parse HEAD) $(git -C ../origin.git rev-parse main)"
  [ "$before" = "$after" ] || fail "$1: check moved a ref"
}

refuses 'no clone' 'no clone'
# git would take an empty .git for the repository above it.
mkdir -p .planning/.git
refuses 'empty .git directory' 'no clone'
rm -rf .planning

git clone -q ../origin.git .planning 2> /dev/null
git -C .planning config user.name fixture
git -C .planning config user.email fixture@users.noreply.github.com
git -C .planning config commit.gpgsign false
git -C .planning config core.hooksPath /dev/null
echo one > .planning/STATE.md
git -C .planning add STATE.md
git -C .planning commit -q -m one
refuses 'no origin/main' 'origin/main'
git -C .planning push -q origin HEAD:main
passes 'clean clone'

echo note > .planning/note.md
unchanged 'untracked file' 'uncommitted changes'
rm .planning/note.md

echo two >> .planning/STATE.md
unchanged 'modified file' 'uncommitted changes'

git -C .planning stash -q
unchanged 'stashed change' 'stashed changes'
git -C .planning stash pop -q

git -C .planning commit -q -a -m two
unchanged 'unpushed commit' 'not on origin/main'
git -C .planning push -q origin HEAD:main
passes 'pushed commit'

git -C .planning checkout -q --detach
git -C .planning commit -q --allow-empty -m detached
unchanged 'commit on a detached HEAD' 'not on origin/main'
git -C .planning checkout -q main

git -C .planning config status.showUntrackedFiles no
echo note > .planning/note.md
unchanged 'untracked file hidden by config' 'uncommitted changes'
sh "$planning" sync 2> ../err || fail 'sync of a hidden untracked file: sync failed'
passes 'sync of a hidden untracked file'
git -C .planning config --unset status.showUntrackedFiles

git -C .planning checkout -q -b side
echo three >> .planning/STATE.md
git -C .planning commit -q -a -m three
git -C .planning checkout -q main
unchanged 'commit on another branch' 'not on origin/main'
git -C .planning push -q origin side:main
git -C .planning merge -q --ff-only side
passes 'everything pushed'
echo "planning_control: pass"
