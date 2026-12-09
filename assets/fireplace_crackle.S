/* SPDX-License-Identifier: MPL-2.0 */
/* The fireplace crackle (CC0-1.0, assets/README.txt): mono S16LE at 22050 Hz,
 * an 8 s seamless loop. */
.section .rodata.aura_crackle_samples,"a",%progbits
.balign 4
.global aura_crackle_samples
.hidden aura_crackle_samples
.type aura_crackle_samples,%object
aura_crackle_samples:
.incbin "fireplace_crackle.s16le"
.if (. - aura_crackle_samples) != 176399 * 2
.error "Unexpected fireplace crackle size"
.endif
.size aura_crackle_samples, . - aura_crackle_samples
.global aura_crackle_samples_end
.hidden aura_crackle_samples_end
aura_crackle_samples_end:

.section .note.GNU-stack,"",%progbits
