# Phase 37 research

The [two Phase 36 profiles](../36-attribute-publisher-control-time/36-PROFILE.md)
show repeatable group ordering. The lifecycle and attestation groups account
for about 93% of the Windows ARM64 candidate test. The 43-second whole-test
spread and lack of subcase attribution make a proposed speedup speculative.

The native and Release-called CI inventories retain the same publisher
controls and separately build the trusted base. The existing release equality,
rehearsal signer checks, independent asset download and install workflows can
verify delivery. Their source and attempt receipts belong with the exact build.
