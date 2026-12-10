/* SPDX-License-Identifier: MPL-2.0 */
/* The waterfall's rush (CC0-1.0, assets/README.txt): mono S16LE at 22050 Hz,
 * an 8 s seamless loop. */
.section .rodata.aura_rush_samples,"a",%progbits
.balign 4
.global aura_rush_samples
.hidden aura_rush_samples
.type aura_rush_samples,%object
aura_rush_samples:
.incbin "waterfall_rush.s16le"
.if (. - aura_rush_samples) != 176400 * 2
.error "Unexpected waterfall rush size"
.endif
.size aura_rush_samples, . - aura_rush_samples
.global aura_rush_samples_end
.hidden aura_rush_samples_end
aura_rush_samples_end:

.section .note.GNU-stack,"",%progbits
