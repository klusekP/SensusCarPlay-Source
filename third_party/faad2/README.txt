faad2 2.11.4 from https://github.com/knik0/faad2/archive/refs/tags/2.11.4.tar.gz
SHA-256 of that file: ee479ccbae4a8387ab696e6f21a481bd83fe3881471cafa81b4ae59d7d3aed43
Code from FAAD2 is copyright (c) Nero AG, www.nero.com. GPL-2.0-or-later (COPYING).
Only what plain AAC (LC) in whole numbers needs. Changed on 2026-12-30: the large arrays and structures in decoder.c, filtbank.c, mdct.c, specrec.c and syntax.c are static
instead of on the stack, as the radio gives a thread its stack page by page. So only one thread may use it.
Nothing is exported (neaacdec.h). MAX_CHANNELS in structs.h is 2 instead of 64, so that a broken packet cannot ask for more memory than music.c has.
How it is built: faad_flags in build.py and src/music-port.h.
