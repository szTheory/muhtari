#!/bin/sh
# Decides whether a change needs CI's heavy jobs. Reads changed paths on
# standard input, one per line, and takes the pull request's changed-file count
# as its first argument. The optional second argument enables the narrow
# release-please metadata exception. The optional third argument holds the
# push's head commit subject and enables the release-push decision.
# Fault prevented: a code or release input change skipping CI. Prints
# heavy=false for planning-only paths, or for exactly the three generated
# release metadata files when the caller has independently verified the
# release-please branch and same-repository PR. With a head subject it also
# prints release_push=true only for a push whose subject names a release and
# whose diff is exactly the three release metadata files, each once. All
# malformed, empty, oversized or unmatched input prints heavy=true and
# release_push=false.
# It reads all of its input, so the writer never sees a closed pipe.
set -u
paths=0
heavy=false
release_metadata=${2-}
release_manifest=false
release_changelog=false
release_version=false
push_manifest=false
push_changelog=false
push_version=false
push_duplicate=false
if [ "$release_metadata" = true ]; then
  heavy=true
fi
case ${1-} in
  '' | *[!0-9]*) heavy=true ;;
  *) [ "$1" -le 3000 ] || heavy=true ;;
esac
while IFS= read -r path || [ -n "$path" ]; do
  [ -n "$path" ] || continue
  paths=$((paths + 1))
  case "$path" in
    .release-please-manifest.json)
      [ "$push_manifest" = false ] || push_duplicate=true
      push_manifest=true
      ;;
    CHANGELOG.md)
      [ "$push_changelog" = false ] || push_duplicate=true
      push_changelog=true
      ;;
    version.txt)
      [ "$push_version" = false ] || push_duplicate=true
      push_version=true
      ;;
  esac
  if [ "$release_metadata" = true ]; then
    case "$path" in
      .release-please-manifest.json)
        [ "$release_manifest" = false ] || heavy=true
        release_manifest=true
        ;;
      CHANGELOG.md)
        [ "$release_changelog" = false ] || heavy=true
        release_changelog=true
        ;;
      version.txt)
        [ "$release_version" = false ] || heavy=true
        release_version=true
        ;;
      *) heavy=true ;;
    esac
  else
    case "$path" in
      .planning/*) ;;
      *) heavy=true ;;
    esac
  fi
done
[ "$paths" -gt 0 ] || heavy=true
if [ "$release_metadata" = true ] && [ "${1-}" = 3 ] && [ "$paths" -eq 3 ] \
  && [ "$release_manifest" = true ] && [ "$release_changelog" = true ] \
  && [ "$release_version" = true ]; then
  heavy=false
fi
if [ -n "${3-}" ]; then
  release_push=false
  case "${3-}" in
    "chore(main): release "*) subject_release=true ;;
    *) subject_release=false ;;
  esac
  if [ "$subject_release" = true ] && [ "${1-}" = 3 ] && [ "$paths" -eq 3 ] \
    && [ "$push_manifest" = true ] && [ "$push_changelog" = true ] \
    && [ "$push_version" = true ] && [ "$push_duplicate" = false ]; then
    release_push=true
  fi
  echo "heavy=$heavy"
  echo "release_push=$release_push"
  exit 0
fi
echo "heavy=$heavy"
