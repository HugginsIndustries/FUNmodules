# PolyQuanta module harness: compiles the real src/PolyQuanta.cpp with the plugin's
# compiler flags, links the Rack SDK's libRack and drives PolyQuanta::process() directly.
# Not part of `make core_tests`. Linux x64 only (libRack.so via rpath).
#
#   make -C tests/harness         build bench, bench_count and golden
#   make -C tests/harness run     build, run bench and bench_count, write build/harness/*.out
#   make -C tests/harness golden  write build/harness/latch_trajectories.txt (latch trajectory
#                                 goldens); the committed copy is tests/golden/
#   make -C tests/harness clean   remove build/harness only
#
# Binaries, objects and outputs go to build/harness/, which is git-ignored and is
# deleted by `make compiledb` / `make clean`; rebuild it from here.

# Resolve paths from this file's location before .env is read (it extends MAKEFILE_LIST).
HERE := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))
REPO := $(abspath $(HERE)/../..)
OUT  := $(REPO)/build/harness

# RACK_DIR comes from the repo's .env, as in the top-level Makefile; it overrides a
# (possibly stale) environment value, and `make RACK_DIR=...` still overrides both.
-include $(REPO)/.env
ifeq ($(strip $(RACK_DIR)),)
$(error RACK_DIR is not set: copy .env.example to .env and set RACK_DIR)
endif

# Same flags as $(RACK_DIR)/compile.mk + plugin.mk on x64 Linux, so timings match the plugin build.
FLAGS := -std=c++11 -fPIC -g -O3 -funsafe-math-optimizations -fno-omit-frame-pointer -march=nehalem \
         -Wno-unused-parameter -MMD -MP \
         -I$(RACK_DIR)/include -I$(RACK_DIR)/dep/include -I$(REPO)/src -I$(HERE)
LDLIBS := -L$(RACK_DIR) -lRack -Wl,-rpath,$(RACK_DIR)

# Plugin sources other than PolyQuanta.cpp, which harness_common.hpp includes directly.
CORE := $(REPO)/src/plugin.cpp $(wildcard $(REPO)/src/core/*.cpp) $(wildcard $(REPO)/src/core/ui/*.cpp)
OBJS := $(patsubst $(REPO)/src/%.cpp,$(OUT)/obj/%.o,$(CORE))
PROGS := bench golden

# Count calls into the core helpers from PolyQuanta.cpp (bench.cpp with -DCOUNT).
WRAP := -Wl,--wrap=_ZN2hi3dsp18nearestAllowedStepEifRKNS0_11QuantConfigE \
        -Wl,--wrap=_ZN2hi3dsp15nextAllowedStepEiiRKNS0_11QuantConfigE \
        -Wl,--wrap=_ZN2hi3dsp13isAllowedStepEiRKNS0_11QuantConfigE \
        -Wl,--wrap=_ZN2hi3dsp7snapEDOEfRKNS0_11QuantConfigEfbi

.PHONY: all run golden clean
all: $(addprefix $(OUT)/,$(PROGS)) $(OUT)/bench_count

$(OUT)/obj/%.o: $(REPO)/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) -c $< -o $@

$(addprefix $(OUT)/,$(PROGS)): $(OUT)/%: $(HERE)/%.cpp $(OBJS)
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) $< $(OBJS) -o $@ $(LDLIBS)

$(OUT)/bench_count: $(HERE)/bench.cpp $(OBJS)
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -DCOUNT $< $(OBJS) -o $@ $(LDLIBS) $(WRAP)

# bench is pinned to core 4 so timings compare across runs; bench_count counts core-helper calls.
run: all
	cd $(OUT) && taskset -c 4 ./bench 192000 > bench.out && ./bench_count 96000 > bench_count.out
	@echo "Outputs in $(OUT)/*.out"

# Latch trajectory goldens from the real process(); compare with tests/golden/latch_trajectories.txt.
golden: $(OUT)/golden
	cd $(OUT) && ./golden > latch_trajectories.txt
	@echo "Goldens in $(OUT)/latch_trajectories.txt"

clean:
	rm -rf $(OUT)

-include $(shell find $(OUT) -name '*.d' 2>/dev/null)
