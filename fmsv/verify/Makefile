# fmsv (the shared FM engine): table generation and lint. The engine itself is verified bit for bit through each user
# chip's lockstep bench against MAME (make -C ../../<chip>/verify full mutants for ym2151sv, ym3526sv, ym2203sv,
# ym2413sv): a change here is done only when all four pass.
#   make tables     rewrite rtl/fmsv_tables.sv from verify/mame (gen_tables.py)
#   make lint       every module (fmsv_eg with HELD 0 / 1), verilator --lint-only -Wall; fwdref; q17_check; tables check
MAMED  := $(abspath mame)
RTLD   := $(abspath ../rtl)
RTLS   := $(RTLD)/fmsv_tables.sv $(RTLD)/fmsv_rate.sv $(RTLD)/fmsv_eg.sv $(RTLD)/fmsv_op.sv $(RTLD)/fmsv_fp.sv
FWDREF ?= /Work/Projects/RodimusCoresMaster_MiSTer/tools/fwdref.py
Q17    ?= /Work/Projects/Rodimus_Chips_MiSTer/t48sv/verify/lint/q17_check.py

.PHONY: tables lint
tables:
	python3 -B -I gen_tables.py $(MAMED) $(RTLD)/fmsv_tables.sv

lint:
	verilator --lint-only -Wall --top-module fmsv_eg -GHELD=0 $(RTLD)/fmsv_tables.sv $(RTLD)/fmsv_eg.sv
	verilator --lint-only -Wall --top-module fmsv_eg -GHELD=1 $(RTLD)/fmsv_tables.sv $(RTLD)/fmsv_eg.sv
	verilator --lint-only -Wall --top-module fmsv_op $(RTLD)/fmsv_tables.sv $(RTLD)/fmsv_op.sv
	verilator --lint-only -Wall --top-module fmsv_rate $(RTLD)/fmsv_rate.sv
	verilator --lint-only -Wall --top-module fmsv_fp $(RTLD)/fmsv_fp.sv
	@out=$$(python3 -B -I $(FWDREF) $(RTLS)); if [ -n "$$out" ]; then echo "$$out"; exit 1; fi
	python3 -B -I $(Q17) $(RTLS)
	python3 -B -I gen_tables.py $(MAMED) $(RTLD)/fmsv_tables.sv --check
	@echo "lint clean: fmsv (eg HELD 0 / 1, op, rate, fp); fwdref silent"
