# Sol Editor sample Makefile
# 사용: make sim / make lint / make clean

SHELL       := /bin/bash
TOP         := stream_counter
RTL_DIR     := rtl
TB_DIR      := tb
BUILD_DIR   := build/sim
VLOG        ?= iverilog
VVP         ?= vvp
WAVES       := waves.vcd

RTL_SRCS    := $(wildcard $(RTL_DIR)/*.v) $(wildcard $(RTL_DIR)/*.sv)
PKG_SRCS    := rtl/rtl_pkg.sv
TB_SRCS     := $(TB_DIR)/tb_$(TOP).sv
ALL_SRCS    := $(PKG_SRCS) $(RTL_SRCS) $(TB_SRCS)

ifeq ($(DEBUG),1)
CFLAGS      += -g -DDEBUG
SIM_FLAGS   := -DDEBUG
else
CFLAGS      += -O2
SIM_FLAGS   :=
endif

.PHONY: all sim lint clean help

all: sim

$(BUILD_DIR)/$(TOP).vvp: $(ALL_SRCS)
	@mkdir -p $(BUILD_DIR)
	$(VLOG) -g2012 -s tb_$(TOP) $(SIM_FLAGS) -o $@ $(ALL_SRCS)

sim: $(BUILD_DIR)/$(TOP).vvp
	$(VVP) $< +WAVES=$(WAVES)

lint:
	verilator --lint-only -Wall --top-module $(TOP) $(PKG_SRCS) $(RTL_SRCS)

clean:
	rm -rf $(BUILD_DIR) $(WAVES)

help:
	@echo "targets: sim lint clean"
