/* SPDX-License-Identifier: MPL-2.0 */
/* The fireplace frames (CC BY-SA 4.0), adapted from Larvis's "Kaminfeuer": legal/fireplace.txt. */
.section .rodata.aura_hearth_frames,"a",%progbits
.balign 16
.global aura_hearth_frames
.hidden aura_hearth_frames
.type aura_hearth_frames,%object
aura_hearth_frames:
.incbin "fireplace_frames.nv12"
.if (. - aura_hearth_frames) != 72 * 624 * 300 * 3 / 2
.error "Unexpected Fireplace NV12 strip size"
.endif
.size aura_hearth_frames, . - aura_hearth_frames
.global aura_hearth_frames_end
.hidden aura_hearth_frames_end
aura_hearth_frames_end:

.section .note.GNU-stack,"",%progbits
