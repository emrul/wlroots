# PORTAL_PATCHES — the wlroots fork

This fork carries the portal patch ledger on the wlroots 0.20.x line. The
`portal` branch is a small stack of focused commits on top of an upstream tag
(currently `0.20.2`), one commit per change so the tree builds at each commit.

| Patch | Why | Where | Upstream status |

## WLR-P01 — why the truncated refresh values are load-bearing (Fable, 2026-12-06)

Chromium 158's viz substitutes **16.666 ms** when the feedback refresh is 0. A 12 fps
video divides that interval exactly (83.33 / 16.666 = 5), so `kOnBeginFrameThrottleVideo`
keeps the video serviced only at its own rate and the Wayland frame timer re-aligns to each
commit-time presentation stamp, drifting 3–6 ms per frame — the video is serviced roughly
every 86 ms and drops ~2 of every ~58 frames (measured 69/72 on K2 with the host attached;
Kasm and Selkies 72/72). With the patch the feedback is 16 ms and the division is no longer
exact (83.33 / 16 = 5.2), the throttle disengages, and the drops disappear.

The values must stay **truncated** (16/33 ms, never 16.666): a rounded-up value that makes
the video rate divide the interval exactly again would restore the throttle. The frame-tick
stamp variant (the `portal-tick` branch) is REJECTED — it hurts the Desktop source pacing
(present p95 32 vs 18 ms).

Residual risk, recorded not resolved: the presented timestamps are the commit time (the
idle handler), not a timer grid; and video rates that divide the Eco interval exactly
(e.g. 15 or 10 fps at 33 ms) could re-engage the throttle — watch those in the Eco matrix.

| Patch | Why | Where | Upstream status |
|---|---|---|---|
| `backend/headless: report the refresh in the present event` | The headless output presents on its own frame timer but left the wp_presentation feedback refresh at zero (the DRM, Wayland and X11 backends all fill it). Chromium converts the feedback refresh directly into a frame interval with no zero fallback, so a missing refresh broke its video frame scheduling: measured on the portal container, 69 of 72 frames of a 12 fps clip presented without the fix, 72 of 72 across three standalone repeats with it, and the 60/30/60 output-rate change reads back as 16/33/16 ms in Chrome. The fill is `frame_delay * 1000000` (the headless timer is programmed in milliseconds), clamped when it would overflow the signed refresh field. Evidence: `artifacts/k2-chrome-decode-stalls-20261204/labwc-present-feedback-743b3c0a/`. | `backend/headless/output.c` | OPEN — upstream main (efb9f03, 3 Dec) still lacks the refresh in `backend/headless/output.c`; 0.20.2 is the latest release. Not submitted yet (owner decision). |
| WLR-P03 `backend/headless: free-run the frame timer on absolute deadlines` — ADOPTED (2026-12-06) | The re-arm-after-commit drift: the 30 Hz output cycled at ~33.9 ms, so a 33.33 ms video could not fit — the residual Eco regression on top of WLR-P01 (measured: Chrome dropped 6/7/6/6/8 vs 5/3/4/4/4 per 300). The timer now advances on the absolute grid at the exact mode period (the ns derived from the mode refresh in mHz), the presentation is stamped with the deadline that just fired (never a future time), and the truncated 16/33 ms feedback refresh stays (load-bearing, WLR-P01). | `backend/headless/output.c`, `include/backend/headless.h` | OPEN — rides the P01 submission when it happens. |
| WLR-P04 `ext-image-copy-capture: limit Pixman SHM reads to damage` (`5b8d6748`) | Pixman can read only the clipped union of source damage and client buffer damage into XRGB8888 SHM. Other renderers, formats, and large or fragmented regions use the full-buffer path. A client must mark a new buffer fully damaged as required by the protocol. The Portal container comparison found less compositor CPU at 24 software sessions, and the paired full-copy witness found byte-identical pixels. | `types/wlr_ext_image_copy_capture_v1.c` | Local fork patch for the Portal container. |
| WLR-P05 `render: let a pass wait for completion; screencopy and image-copy DMA-BUF copies use it` | A GLES2 pass submitted without a signal timeline only calls `glFlush()`, and the screencopy and ext-image-copy-capture DMA-BUF copies send `ready` right after it. A client that reads the buffer at once through a path that takes no fence from it (the Portal host's EGLImage to CUDA to NVENC import on NVIDIA, whose driver attaches no implicit-sync fence to the buffer) can read a copy the GPU has not finished: stale or half-written pixels under GPU load. The new `wlr_buffer_pass_options.wait_complete` makes the GLES2 submit `glFinish()`; pixman finishes synchronously and Vulkan ignores it. Only the two client-facing DMA-BUF copies set it, so the compositor's own output passes keep `glFlush()`. | `include/wlr/render/pass.h`, `include/render/gles2.h`, `render/gles2/pass.c`, `render/gles2/renderer.c`, `types/wlr_screencopy_v1.c`, `types/wlr_ext_image_copy_capture_v1.c` | OPEN — local fork patch for the Portal container; upstream's explicit-sync timeline is the general answer for clients that can wait on it. |

## Rebase rule

On a wlroots release bump: rebase `portal` onto the new tag with `git rerere`
enabled, re-verify the patch applies and the tree builds, and re-check the
upstream status — drop the patch the moment an upstream release carries the
fix. The container pins this fork's commit in `container/flake.nix`; that pin
moves with the rebase.
