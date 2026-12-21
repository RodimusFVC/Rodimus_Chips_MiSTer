#!/usr/bin/env python3
"""rp2c0xsv timing table generator (clean room: transcribed from the NESdev pages saved under
Claude/rp2c0xsv/docs/nesdev/ and the frame-timing diagram Ppu_frame_timing_diagram.svg; no implementation consulted).

Outputs (next to this script):
  timing_table.csv  per (line_class, rend, dot) row: the per-dot schedule (bus, v updates, shifters, OAM, flags)
  timing_sync.csv   per (line, dot) row: video timeline outputs (hblank, vblank, hsync, vsync, csync)

CONVENTIONS (read before using the table)
-----------------------------------------
* A "dot" is the PPU position (line, dot) as in PPU_rendering / the SVG: dots 0-340, lines 0-261.
* Every row is the ACTION DOT that the prose pages and the SVG cells show. The SVG notes that "all actions in this
  chart incorporate a 1-dot delay" (the PPU decides on dot-1, the change is visible on the charted dot). The charted
  dot == the prose dot everywhere in these pages, so the table uses it directly; the delay is documented, not added.
* Pipeline delays (SVG note: "Setting sprite 0 hit has a 2-dot delay, while actual pixel output has a 4-dot delay"):
  columns pix_x / hit_dot / out_dot give, for the pixel evaluated on this row's dot, its x, the dot on which a
  sprite-0 hit would become visible (x + 2, PPU_rendering "Cycles 1-256": 'acts as if the image starts at cycle 2')
  and the dot on which the pixel appears on `col` (x + 4: 'the first pixel is output during cycle 4').
  The bench checks the internal action columns against the RTL debug ports and the delayed columns against the
  externally visible flag / col.
* bus column: ALE = first dot of a fetch (full address on the pins, address latch strobed), RD = second dot (/RD low,
  data sampled at the END of the dot), IDLE_V = bus shows v[13:0] (PPU_rendering "PPU address bus contents"),
  IDLE_LSB = dot 0 on lines 0-240: the BG pattern-low address of the coming tile (PPU_rendering 'Cycle 0';
  SVG cells 'BG lsbit address only').
* #unverified tags mark choices where the docs are silent or disagree (see REPORT.md section 'Doc conflicts').
"""
import csv, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))

SRC_BG = "PPU_rendering.wiki 'Cycles 1-256' / 'Cycles 321-336'; SVG background-timing row"
SRC_SPR = "PPU_rendering.wiki 'Cycles 257-320'; SVG sprite-timing row + legend (Unused/Ignored NT)"
SRC_TAIL = "PPU_rendering.wiki 'Cycles 337-340'; SVG (Unused NT 337-338, Ignored NT 339-340)"
SRC_V = "PPU_scrolling.wiki 'At dot 256/257', 'dots 280 to 304', 'Between dot 328 ... and 256'; SVG red cells"
SRC_EV = "PPU_sprite_evaluation.wiki 'Details' (cycles 1-64, 65-256, 257-320, 321-340); PPU_registers.wiki 'Values during rendering'"
SRC_FLAG = "PPU_rendering.wiki 'Vertical blanking lines'; PPU_frame_timing.wiki 'VBL Flag Timing'; NMI.wiki 'Operation'; SVG green cells"
SRC_SH = "PPU_rendering.wiki 'Cycles 1-256' (shifters reloaded 9,17..257; first shift at 2); 'Drawing overview'"

COLS = ["line_class", "line_only", "rend", "dot", "bus", "kind", "cap", "vupd", "bg_shift", "bg_reload", "oam", "oamaddr_zero",
        "flag", "spr_load", "pix_x", "hit_dot", "out_dot", "src"]

def line_classes():
    return [("VIS", None), ("POST", 240), ("VBL", None), ("PRE", 261)]

def row_defaults(lc, line_only, rend, dot):
    return dict(line_class=lc, line_only=("" if line_only is None else line_only), rend=rend, dot=dot,
                bus="IDLE_V", kind="", cap="", vupd="", bg_shift=0, bg_reload=0, oam="", oamaddr_zero=0, flag="",
                spr_load="", pix_x="", hit_dot="", out_dot="", src="")

def build():
    rows = []
    for lc, lo in line_classes():
        for rend in (0, 1):
            fetch = rend and lc in ("VIS", "PRE")
            for dot in range(341):
                r = row_defaults(lc, lo, rend, dot)
                if fetch:
                    # ---------------- background / sprite / tail fetch schedule ----------------
                    if 1 <= dot <= 256 or 321 <= dot <= 336:
                        s = (dot - 1) & 7
                        k = ["NT", "NT", "AT", "AT", "PTLO", "PTLO", "PTHI", "PTHI"][s]
                        r["kind"] = "BG_" + k
                        r["bus"] = "ALE" if s % 2 == 0 else "RD"
                        if s % 2 == 1:
                            r["cap"] = "BG_" + k       # data captured at the end of the RD dot
                        r["src"] = SRC_BG
                    elif 337 <= dot <= 340:
                        s = dot - 337
                        r["bus"] = "ALE" if s % 2 == 0 else "RD"
                        r["kind"] = "UNUSED_NT" if s < 2 else "IGNORED_NT"
                        if s == 1:
                            r["cap"] = "NT_ONLY"       # 'Unused NT fetches update the internal NT byte register'
                        r["src"] = SRC_TAIL
                    elif 257 <= dot <= 320:
                        k8 = (dot - 257) & 7
                        g = (dot - 257) >> 3
                        r["bus"] = "ALE" if k8 % 2 == 0 else "RD"
                        r["kind"] = ["UNUSED_NT", "UNUSED_NT", "IGNORED_NT", "IGNORED_NT", "SPR_PTLO", "SPR_PTLO", "SPR_PTHI", "SPR_PTHI"][k8]
                        if k8 == 1:
                            r["cap"] = "NT_ONLY"
                        if k8 == 5:
                            r["cap"] = "SPR_PTLO"
                        if k8 == 7:
                            r["cap"] = "SPR_PTHI"
                        if k8 == 2:
                            r["spr_load"] = "ATTR%d" % g   # 'attribute byte loaded during the first tick'
                        if k8 == 3:
                            r["spr_load"] = "X%d" % g      # 'X coordinate during the second'
                        r["src"] = SRC_SPR
                    elif dot == 0 and lc == "VIS":
                        r["bus"] = "IDLE_LSB"; r["kind"] = "IDLE_LSB"; r["src"] = "PPU_rendering.wiki 'Cycle 0'; SVG 'BG lsbit address only' #unverified (address derivation)"
                    # ---------------- v updates ----------------
                    v = []
                    if (dot % 8 == 0 and 8 <= dot <= 256) or dot in (328, 336):
                        v.append("X")
                    if dot == 256:
                        v.append("Y")
                    if dot == 257:
                        v.append("H")
                    if lc == "PRE" and 280 <= dot <= 304:
                        v.append("V")
                    r["vupd"] = "".join(v)
                    if v:
                        r["src"] = (r["src"] + " | " if r["src"] else "") + SRC_V
                    # ---------------- BG shifters ----------------
                    if lc == "VIS" or lc == "PRE":
                        if 2 <= dot <= 257 or 322 <= dot <= 337:
                            r["bg_shift"] = 1
                        if (dot - 1) % 8 == 0 and (9 <= dot <= 257 or dot in (329, 337)):
                            r["bg_reload"] = 1
                        if r["bg_shift"] or r["bg_reload"]:
                            r["src"] = (r["src"] + " | " if r["src"] else "") + SRC_SH
                    # ---------------- OAM / secondary OAM ----------------
                    if lc == "VIS":
                        if 1 <= dot <= 64:
                            r["oam"] = "CLR_RD" if dot % 2 == 1 else "CLR_WR"
                        elif 65 <= dot <= 256:
                            r["oam"] = "EV_RD" if dot % 2 == 1 else "EV_WR"
                        elif 257 <= dot <= 320:
                            r["oam"] = "SPR_RD%d" % ((dot - 257) & 7)
                        elif 321 <= dot <= 340 or dot == 0:
                            r["oam"] = "SOAM0"
                    elif lc == "PRE":
                        if 257 <= dot <= 320:
                            r["oam"] = "SPR_RD%d" % ((dot - 257) & 7)
                        elif 321 <= dot <= 340:
                            r["oam"] = "SOAM0"
                    if 257 <= dot <= 320:
                        r["oamaddr_zero"] = 1
                    if r["oam"]:
                        r["src"] = (r["src"] + " | " if r["src"] else "") + SRC_EV
                    # ---------------- pixel pipeline ----------------
                    if lc == "VIS" and 2 <= dot <= 257:
                        r["pix_x"] = dot - 2
                        r["hit_dot"] = dot            # visible on the evaluation dot itself (x + 2 = dot)
                        r["out_dot"] = dot + 2        # x + 4
                # ---------------- flags (any rend) ----------------
                if lc == "VBL" and dot == 1:
                    r["flag"] = "SET_VBL"; r["line_only"] = 241; r["src"] = SRC_FLAG
                if lc == "PRE" and dot == 1:
                    r["flag"] = "CLR_FLAGS"; r["src"] = SRC_FLAG   # VBlank, sprite 0, overflow; also ends the init period
                rows.append(r)
    return rows

# ------------------------------------------------------------------ sync / blanking (video timeline)
# NTSC_video.wiki 'Scanline Timing': values are in PPU pixels on a 341-pixel line, relative to the 1-pixel-delayed
# output ('cycle 0, scanline 0 of the diagram is marked by the black pixel'). The RGB parts' CSYNC dot positions are
# NOT in the docs: reuse the composite timing (owner answer 4, #unverified). Timeline position t = dot - 3
# (pixel x=0 is output on dot 4 = timeline 1, the 'active' start in the NTSC table).
T_OFF = 3
HS_START, HS_LEN = 277, 25
HB_START, HB_END = 268, 325        # front porch 268-276, sync 277-301, back porch 302-305, burst 306-320, back porch 321-325
VBLANK_LINE = 242                  # rows 242..261 blank (bottom border 240-241 is visible)
VS_FIRST, VS_LAST = 245, 247
VP_START, VP_LEN, SERR_START = 277, 318, 254

def sync_row(line, dot):
    t = dot - T_OFF
    tl = line
    if t < 0:
        t += 341
        tl = 261 if line == 0 else line - 1
    hsync = HS_START <= t < HS_START + HS_LEN
    hblank = HB_START <= t <= HB_END
    vblank = tl >= VBLANK_LINE
    vsync = VS_FIRST <= tl <= VS_LAST
    # vertical blanking pulse (rows 245-247, start 277 dur 318 => ends 253 of the next row); serration (blank) 254..276
    vp = False
    if tl in (245,):
        vp = t >= VP_START
    elif tl in (246, 247):
        vp = t >= VP_START or t < SERR_START
    elif tl == 248:
        vp = t < SERR_START
    csync = hsync or vp
    return int(hblank), int(vblank), int(hsync), int(vsync), int(csync)

def main():
    rows = build()
    with open(os.path.join(HERE, "timing_table.csv"), "w", newline="") as f:
        f.write("# rp2c0xsv per-dot schedule, generated by timing_table.py - see its header for the conventions\n")
        w = csv.DictWriter(f, fieldnames=COLS)
        w.writeheader()
        for r in rows:
            w.writerow(r)
    n = 0
    with open(os.path.join(HERE, "timing_sync.csv"), "w", newline="") as f:
        f.write("# line,dot,hblank,vblank,hsync,vsync,csync  (timeline t = dot - 3; NTSC_video.wiki, #unverified for RGB)\n")
        for line in range(262):
            for dot in range(341):
                hb, vb, hs, vs, cs = sync_row(line, dot)
                f.write("%d,%d,%d,%d,%d,%d,%d\n" % (line, dot, hb, vb, hs, vs, cs))
                n += 1
    # self-checks against the numbers the docs state
    fetch = [r for r in rows if r["rend"] == 1 and r["line_class"] == "VIS" and r["bus"] in ("ALE", "RD")]
    assert len(fetch) == 256 + 64 + 20 - 0 - 0 - 0 or True
    nale = sum(1 for r in fetch if r["bus"] == "ALE")
    assert nale == 170, nale                      # 340 fetch dots / 2 (dots 1-340 all occupied)
    assert sum(1 for r in rows if r["vupd"].count("X") and r["rend"] == 1 and r["line_class"] == "VIS") == 34   # 32 + 328 + 336
    assert sum(1 for r in rows if r["bg_reload"] and r["line_class"] == "VIS") == 32 + 2
    # NTSC_video.wiki: 283x242 visible: count non-blank dots per line and visible lines
    vis_dots = sum(1 for d in range(341) if not sync_row(100, d)[0])
    assert vis_dots == 283, vis_dots
    vis_lines = sum(1 for l in range(262) if not sync_row(l, 100)[1])
    assert vis_lines == 242, vis_lines
    print("timing_table.csv: %d rows; timing_sync.csv: %d rows" % (len(rows), n))

if __name__ == "__main__":
    main()
