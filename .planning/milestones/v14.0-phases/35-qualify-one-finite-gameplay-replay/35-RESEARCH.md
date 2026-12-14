# Phase 35 research

## Source selection

The [creator’s release](https://loktar.itch.io/bombman7800) identifies
BOMB MAN 7800 v1.0 and its two Atari 7800 A78 variants. The normal free
download delivered `bombman7800-v1.0.zip` (upload 20645663). Its bundled
README explains the use of the TIA-compatible variant, the one-player
setup and the left ProLine button. The page and bundled README describe
local play and publish no fixture reuse terms. Confidence is high for
the observed contents and limited to the reviewed sources for permissions.
The [AtariAge release discussion](https://forums.atariage.com/topic/394717-new-game-bombman-7800/)
was indexed, including the creator's description of the ProSystem browser
build. A direct HTTP read returned 403. No assertion about unread terms
is based on that page.

The strongest alternative remains [Cartesian Chaos v11](https://forums.atariage.com/topic/342694-cartesian-chaos-final/).
Its smaller reported hardware profile offers a straightforward fire input.
Its available release post likewise provides no fixture grant. Switching
would abandon the approved lead without resolving fixture admission.

## Evidence design

The first P1 bomb gives a local event that can be viewed while the rest of
the round proceeds. Move P1 off the tile in both branches so the sprite
cannot cover the result. Gating on a round win or crate destruction would
add unrelated gameplay dependencies. The omission branch must share
startup, menus, movement and time window with the positive branch.

Use the existing [runner movie format](../../../../docs/runner.md#movies)
with both controller ports declared and the headerless digest set. Use a
released [ProSystem binary](https://buildbot.libretro.com/nightly/apple/osx/arm64/latest/)
in a minimal offline frontend for a separate implementation of the
observable event. Pin the tested binary despite the moving distribution
URL. Compare the event in a bounded region rather than requiring
cross-core pixel, audio or boot equivalence. Same-core hashes check
repeatability. The [qualification](35-QUALIFICATION.md) records the
observed frame numbers and exact tested inputs.
