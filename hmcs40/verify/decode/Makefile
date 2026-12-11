# Standalone Verilator harness for the HMCS40 core / ALPHA-8201 wrapper.
# Moved here from the ChampionBaseball core's verilator/hmcs40 (2026-12-08); RTL = this chip's rtl/.
#
# MCU ROM hex (rom/*.hex, rom/*.bin) lives OUTSIDE the tree in $(LOCAL) (default:
# <folder holding the chips repo>/verilator_local_files/Arcade-ChampionBaseball_MiSTer/hmcs40); the cpu/cmd sims run with cwd = $(LOCAL)
# (they read rom/... relative to cwd; cmd also writes rtl_pc.trace there). By hand:
#   env -C <LOCAL> <this dir>/obj_dir_cmd/Vtb_top +mcurom=rom/alpha8302_mcu.hex
# decode keeps cwd = this dir (golden/ is not ROM data). Cited reference trace: ChampionBaseball Claude/sim_evidence/hmcs40/rtl_pc.trace
#
# Two independent sims:
#   decode  - mechanical opcode-coverage sweep of hmcs40_decoder.sv (no clock)
#   cpu     - boots the real ALPHA-8201 MCU ROM through alpha8201.sv/hmcs40.sv

VERILATOR ?= verilator
CHIPS_DIR := $(abspath $(realpath $(CURDIR))/../../..)
LOCAL ?= $(dir $(CHIPS_DIR))verilator_local_files/Arcade-ChampionBaseball_MiSTer/hmcs40
R = ../../rtl

VFLAGS_COMMON = -Wno-fatal -Wno-UNUSED -Wno-DECLFILENAME -Wno-UNOPTFLAT -Wno-WIDTH \
                -Wno-CASEINCOMPLETE -Wno-MULTIDRIVEN -Wno-PINMISSING -Wno-BLKANDNBLK \
                -Wno-SYNCASYNCNET -Wno-COMBDLY -Wno-INITIALDLY -Wno-LATCH -Wno-SELRANGE \
                -CFLAGS "-O2 -std=c++17"

.PHONY: all decode cpu run_decode run_cpu clean

all: decode cpu

decode:
	$(VERILATOR) --cc --exe --build -O3 --top-module hmcs40_decoder \
		-o Vhmcs40_decoder -Mdir obj_dir_decode $(VFLAGS_COMMON) \
		$(R)/hmcs40_decoder.sv sim_decode.cpp

run_decode: decode
	./obj_dir_decode/Vhmcs40_decoder

cpu:
	$(VERILATOR) --cc --exe --build -O3 --top-module tb_top \
		-o Vtb_top -Mdir obj_dir_cpu $(VFLAGS_COMMON) \
		tb_top.sv $(R)/alpha8201.sv $(R)/hmcs40.sv $(R)/hmcs40_decoder.sv \
		sim_cpu.cpp

run_cpu: cpu
	env -C $(LOCAL) $(CURDIR)/obj_dir_cpu/Vtb_top

# cmd - replays the Z80 side of exctsccr's "TESTING 6" handshake ($0E57)
cmd:
	$(VERILATOR) --cc --exe --build -O3 --top-module tb_top \
		-o Vtb_top -Mdir obj_dir_cmd $(VFLAGS_COMMON) \
		tb_top.sv $(R)/alpha8201.sv $(R)/hmcs40.sv $(R)/hmcs40_decoder.sv \
		sim_cmd.cpp

run_cmd: cmd
	env -C $(LOCAL) $(CURDIR)/obj_dir_cmd/Vtb_top +mcurom=rom/alpha8302_mcu.hex

clean:
	rm -rf obj_dir_decode obj_dir_cpu
