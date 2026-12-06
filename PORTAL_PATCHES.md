# PORTAL_PATCHES — the wlroots fork

This fork carries the portal patch ledger on the wlroots 0.20.x line. The
`portal` branch is a small stack of focused commits on top of an upstream tag
(currently `0.20.2`), one commit per change so the tree builds at each commit.

| Patch | Why | Where | Upstream status |
|---|---|---|---|
| `backend/headless: report the refresh in the present event` | The headless output presents on its own frame timer but left the wp_presentation feedback refresh at zero (the DRM, Wayland and X11 backends all fill it). Chromium converts the feedback refresh directly into a frame interval with no zero fallback, so a missing refresh broke its video frame scheduling: measured on the portal container, 69 of 72 frames of a 12 fps clip presented without the fix, 72 of 72 across three standalone repeats with it, and the 60/30/60 output-rate change reads back as 16/33/16 ms in Chrome. The fill is `frame_delay * 1000000` (the headless timer is programmed in milliseconds), clamped when it would overflow the signed refresh field. Evidence: `artifacts/k2-chrome-decode-stalls-20261204/labwc-present-feedback-743b3c0a/`. | `backend/headless/output.c` | OPEN — upstream main (efb9f03, 3 Dec) still lacks the refresh in `backend/headless/output.c`; 0.20.2 is the latest release. Not submitted yet (owner decision). |

## Rebase rule

On a wlroots release bump: rebase `portal` onto the new tag with `git rerere`
enabled, re-verify the patch applies and the tree builds, and re-check the
upstream status — drop the patch the moment an upstream release carries the
fix. The container pins this fork's commit in `container/flake.nix`; that pin
moves with the rebase.
