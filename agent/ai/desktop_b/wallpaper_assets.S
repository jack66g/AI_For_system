/* SPDX-License-Identifier: GPL-2.0 */
.section .rodata
.globl canvas_fjord_png, canvas_fjord_png_end, canvas_basalt_png, canvas_basalt_png_end
.hidden canvas_fjord_png, canvas_fjord_png_end, canvas_basalt_png, canvas_basalt_png_end
canvas_fjord_png:
.incbin "wallpapers/fjord.png"
canvas_fjord_png_end:
canvas_basalt_png:
.incbin "wallpapers/basalt.png"
canvas_basalt_png_end:
.section .note.GNU-stack, "", %progbits
