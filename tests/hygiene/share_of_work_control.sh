#!/bin/sh
# Fault prevented: a share-of-work report that passes while dropping a bucket,
# printing shares that do not total 100.0%, ignoring a supplied planning range,
# or answering from an empty or unreadable change set.
# usage: share_of_work_control.sh SHARE_OF_WORK_SH WORKDIR
set -eu
unset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE GIT_PREFIX
script=$1
work=$2
case "$script" in
  /*) ;;
  *) script=$(CDPATH= cd -- "$(dirname -- "$script")" && pwd)/$(basename -- "$script") ;;
esac
rm -rf "$work"
mkdir -p "$work"
cd "$work"

fail() {
  echo "share_of_work_control: $1" >&2
  cat err >&2 2>/dev/null || true
  exit 1
}

git init -q -b main code
cd code
git config user.name fixture
git config user.email fixture@users.noreply.github.com
git config commit.gpgsign false
git config tag.gpgsign false
git config core.hooksPath /dev/null
echo seed > seed.txt
git add seed.txt
git commit -q -m base
base=$(git rev-parse HEAD)

mkdir -p src tests docs scripts
printf 'a\nb\nc\n' > src/a.c
printf 't1\nt2\n' > tests/t.c
printf 'doc\n' > docs/d.md
printf 'x1\nx2\nx3\nx4\n' > scripts/x.sh
git add src tests docs scripts
git commit -q -m change

git init -q -b main .planning
git -C .planning config user.name fixture
git -C .planning config user.email fixture@users.noreply.github.com
git -C .planning config commit.gpgsign false
git -C .planning config tag.gpgsign false
git -C .planning config core.hooksPath /dev/null
echo start > .planning/START.md
git -C .planning add START.md
git -C .planning commit -q -m start
pbase=$(git -C .planning rev-parse HEAD)
printf 'one\ntwo\nthree\nfour\nfive\n' > .planning/STATE.md
git -C .planning add STATE.md
git -C .planning commit -q -m planning

row() { printf '%s\n' "$out" | awk -v c="$1" '$1 == c { print $2 }'; }
share() { printf '%s\n' "$out" | awk -v c="$1" '$1 == c { print $3 }'; }
tenths() {
  printf '%s\n' "$out" | awk '
    $1 == "source" || $1 == "verification" || $1 == "docs" ||
    $1 == "planning" || $1 == "other" {
      value = $3
      sub(/%$/, "", value)
      split(value, parts, ".")
      sum += parts[1] * 10 + parts[2]
    }
    END { print sum }'
}

# A known change set: 3 source, 2 verification, 1 docs, 4 other, 5 planning.
out=$(sh "$script" "$base..HEAD" "$pbase..HEAD" 2> err) || fail 'valid ranges failed'
[ "$(row source)" = 3 ] || fail "source row is '$(row source)'"
[ "$(row verification)" = 2 ] || fail "verification row is '$(row verification)'"
[ "$(row docs)" = 1 ] || fail "docs row is '$(row docs)'"
[ "$(row planning)" = 5 ] || fail "planning row is '$(row planning)'"
[ "$(row other)" = 4 ] || fail "other row is '$(row other)'"
[ "$(row total)" = 15 ] || fail "total row is '$(row total)'"
[ "$(tenths)" = 1000 ] || fail "shares total $(tenths) tenths"
[ "$(share total)" = '100.0%' ] || fail "total share is '$(share total)'"

# Omitting the planning range leaves planning at zero and still totals 100.0%.
out=$(sh "$script" "$base..HEAD" 2> err) || fail 'code-only run failed'
[ "$(row planning)" = 0 ] || fail 'planning row is not zero without a range'
[ "$(tenths)" = 1000 ] || fail 'code-only shares do not total 100.0%'

# An empty change set fails and prints no bucket row.
if out=$(sh "$script" 'HEAD..HEAD' 2> err); then fail 'empty range passed'; fi
if printf '%s\n' "$out" | grep -Eq '^(source|verification|docs|planning|other|total)[[:space:]]'; then
  fail 'empty range printed a bucket row'
fi

# An unreadable ref fails and prints no bucket row.
if out=$(sh "$script" 'no-such-ref..HEAD' 2> err); then fail 'missing ref passed'; fi
if printf '%s\n' "$out" | grep -Eq '^(source|verification|docs|planning|other|total)[[:space:]]'; then
  fail 'missing ref printed a bucket row'
fi

echo "share_of_work_control: pass"
