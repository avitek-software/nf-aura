/* SPDX-License-Identifier: MPL-2.0 */
/* The waterfall frames, from the author's own recording: legal/waterfall.txt. */
.section .rodata.aura_waterfall_frames,"a",%progbits
.balign 16
.global aura_waterfall_frames
.hidden aura_waterfall_frames
.type aura_waterfall_frames,%object
aura_waterfall_frames:
.incbin "waterfall_frames.nv12"
.if (. - aura_waterfall_frames) != 36 * 800 * 300 * 3 / 2
.error "Unexpected Waterfall NV12 strip size"
.endif
.size aura_waterfall_frames, . - aura_waterfall_frames
.global aura_waterfall_frames_end
.hidden aura_waterfall_frames_end
aura_waterfall_frames_end:

.section .note.GNU-stack,"",%progbits
