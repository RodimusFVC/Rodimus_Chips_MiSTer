# x86sv / verify / datasheet

`v25v35_table2-8.csv`: NEC V25/V35 Family User's Manual, Instructions (U12120E family, Nov 1997, bitsavers
`uPD703xx-um_199711.pdf`), Table 2-8 "Number of Instruction Execution Clocks", all 14 pages, transcribed 2026-12-10:
one row per mnemonic / operand form, columns V25 and V35, byte / word, internal RAM access enabled / disabled.
Values as printed (`EA` = table in section 2.2 (1)(g): 3 clocks, 4 with a 16-bit displacement; `T` = wait states;
`n` = repeats or shift count; `m` = BCD digits / 2; `a/b` = branch taken / not taken; `x–y` = data-dependent range).
REP rows: `(REP)` = per the repeat formula, `(single)` = the manual's "( ) applicable to only one processing".

How it was made: `pdftotext -layout`, rows with 8 cycle columns parsed by script; the multi-line rows (string ops,
BCD strings, MUL / DIV ranges, INS / EXT, PREPARE, CHKIND, TEST1 mem8 imm3, BLT) transcribed by hand from the text.
Known gaps in the source: the ROLC rows have an empty mnemonic cell (p. 211; labelled here); INS reg8, imm4 column
placement checked on the page image (p. 207): printed as one span over the four V25 columns, V35 byte columns "–", V35 word columns 64–156.

The manual's own caveat (Appendix C): the figures exclude prefetch, predecode and bus waits; real counts depend on the
pipeline (EXU / PAU / BCU stages of 2-4 clocks, 6-byte queue, forced prefetch below 3 bytes).
