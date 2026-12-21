#!/bin/sh
# The published release's byte gate, run as
#   check_release_bytes.sh TAG DIR
# Fault prevented: a published asset whose local bytes disagree with the release
# asset digest, an asset with no digest at all, or a zip whose attestation does
# not verify from refs/heads/main is executed as if it were the release. The
# workflow runs this before any extraction; GH selects the CLI (default gh), so
# a fault control can pass a shim by variable without putting it on PATH or
# GITHUB_PATH. For each zip the workflow's check is
#   gh attestation verify <zip> --repo ... --signer-workflow ... --source-ref refs/heads/main
# and each mismatch names the asset and the field.
set -eu

if [ "$#" -ne 2 ]; then
  echo "usage: check_release_bytes.sh TAG DIR" >&2
  exit 2
fi
tag=$1
dir=$2
gh=${GH:-gh}
repo=${GITHUB_REPOSITORY:?check_release_bytes: GITHUB_REPOSITORY is not set}

for asset in muhtari-libretro-linux-x64.zip muhtari-runner-linux-x64.zip SHA256SUMS; do
  if ! digest=$("$gh" api "repos/$repo/releases/tags/$tag" \
      --jq ".assets[] | select(.name == \"$asset\") | .digest"); then
    echo "check_release_bytes: $asset: cannot read the release asset digest" >&2
    exit 1
  fi
  case "$digest" in
    sha256:*) ;;
    *)
      echo "check_release_bytes: $asset has no release asset digest (got '$digest')" >&2
      exit 1
      ;;
  esac
  # sh has no portable pipefail, so hash into a variable and strip the file name
  # rather than piping sha256sum through cut.
  if ! sums=$(sha256sum "$dir/$asset"); then
    echo "check_release_bytes: $asset: cannot hash the downloaded asset" >&2
    exit 1
  fi
  got=${sums%% *}
  want=${digest#sha256:}
  if [ "$got" != "$want" ]; then
    echo "check_release_bytes: $asset sha256 $got, release asset digest $want" >&2
    exit 1
  fi
  echo "asset digest: $asset $got"
done

# The attestation subjects are the zips, not the checksums file.
for asset in muhtari-libretro-linux-x64.zip muhtari-runner-linux-x64.zip; do
  if ! "$gh" attestation verify "$dir/$asset" \
      --repo "$repo" \
      --signer-workflow "$repo/.github/workflows/release.yml" \
      --source-ref refs/heads/main; then
    echo "check_release_bytes: $asset: attestation does not verify from refs/heads/main" >&2
    exit 1
  fi
  echo "attestation verify: $asset from refs/heads/main"
done
