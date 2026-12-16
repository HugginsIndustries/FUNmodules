# Module harness: compiles the real src/PolyQuanta.cpp and src/Blank.cpp with the plugin's
# compiler flags, links the Rack SDK's libRack and drives the modules directly, PolyQuanta::process() included.
# Not part of `make core_tests`. Linux x64 only (libRack.so via rpath).
#
#   make -C tests/harness         build bench, bench_count, golden, slew_golden, output_golden,
#                                 patch_golden and module_check
#   make -C tests/harness run     build, run bench and bench_count, write build/harness/*.out
#   make -C tests/harness golden  write build/harness/latch_trajectories.txt (latch trajectory
#                                 goldens), build/harness/slew_goldens.txt (slew goldens),
#                                 build/harness/output_goldens.txt (output goldens) and
#                                 build/harness/patch_goldens.txt (the patches module_check saves);
#                                 the committed copies are in tests/golden/
#   make -C tests/harness golden-check  record all four again and fail if any differs from
#                                 its committed copy
#   make -C tests/harness module-check  check the real module's tuning switches, its Scala import,
#                                 the module menu's sections, its Quantization section's menus, each
#                                 knob's menu, its Apply to rows and the TIME knobs' slew options, its
#                                 knobs through process(), every knob's display and typing, the
#                                 switches' choices, Rack's Randomize, patch save and load, menu changes'
#                                 undo steps, menus whose module is gone, the global strip's boxes and
#                                 arrows, its presets' recall and save, and the shipped presets in presets/
#   make -C tests/harness presets  write the shipped presets to build/harness/presets/; copying them into
#                                 the repo's presets/PolyQuanta/ is a deliberate step (docs/dev-setup.md)
#   make -C tests/harness preview PREVIEW_DIR=<folder>  draw a new PolyQuanta's whole panel on each theme into
#                                 PREVIEW_DIR, as SVGs and, through rsvg-convert, PNGs, and the plugin's SVG parts
#                                 through Rack's own drawing as a PNG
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

# Plugin sources other than the module files, PolyQuanta.cpp and Blank.cpp, which harness_common.hpp includes directly,
# and the module template, template/TemplateModule.cpp, which module_check includes.
CORE := $(REPO)/src/plugin.cpp $(wildcard $(REPO)/src/core/*.cpp) $(wildcard $(REPO)/src/core/ui/*.cpp)
OBJS := $(patsubst $(REPO)/src/%.cpp,$(OUT)/obj/%.o,$(CORE))
PROGS := bench golden

# Count calls into the core helpers from PolyQuanta.cpp (bench.cpp with -DCOUNT).
WRAP := -Wl,--wrap=_ZN2hi3dsp18nearestAllowedNoteEfRKNS0_11TuningTableE

.PHONY: all run golden golden-check module-check presets preview clean
all: $(addprefix $(OUT)/,$(PROGS)) $(OUT)/bench_count $(OUT)/slew_golden $(OUT)/output_golden $(OUT)/patch_golden \
     $(OUT)/module_check $(OUT)/shipped_presets $(OUT)/panel_preview

$(OUT)/obj/%.o: $(REPO)/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) -c $< -o $@

$(addprefix $(OUT)/,$(PROGS)): $(OUT)/%: $(HERE)/%.cpp $(OBJS)
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) $< $(OBJS) -o $@ $(LDLIBS)

# The slew goldens type into slew-time fields, the output goldens reset every knob as Initialize does, and module_check
# types into every knob's field, all through a ParamQuantity, which needs a Rack context with an engine.
$(OUT)/obj/harness/rack_context.o: $(HERE)/rack_context.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) -c $< -o $@

$(OUT)/slew_golden $(OUT)/output_golden: $(OUT)/%: $(HERE)/%.cpp $(OBJS) $(OUT)/obj/harness/rack_context.o
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) $< $(OBJS) $(OUT)/obj/harness/rack_context.o -o $@ $(LDLIBS)

# module_check and patch_golden import the Scala parser's .scl files in tests/scala/, named by absolute path so they
# run from any directory, and module_check reads stand-ins for Rack's component SVGs from tests/harness/assets/.
$(OUT)/module_check: $(HERE)/module_check.cpp $(OBJS) $(OUT)/obj/harness/rack_context.o
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -DPQ_SCALA_FILES='"$(REPO)/tests/scala"' -DPQ_REPO='"$(REPO)"' $< $(OBJS) $(OUT)/obj/harness/rack_context.o -o $@ $(LDLIBS)

# shipped_presets saves each preset through the engine, as Rack does, into build/harness/presets/.
$(OUT)/shipped_presets: $(HERE)/shipped_presets.cpp $(OBJS) $(OUT)/obj/harness/rack_context.o
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -DPQ_OUT='"$(OUT)"' -DPQ_REPO='"$(REPO)"' $< $(OBJS) $(OUT)/obj/harness/rack_context.o -o $@ $(LDLIBS)

# panel_preview loads the plugin from the repo by absolute path, so it reads the panel's art from res/ from any directory.
$(OUT)/panel_preview: $(HERE)/panel_preview.cpp $(OBJS) $(OUT)/obj/harness/rack_context.o
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -DPQ_REPO='"$(REPO)"' $< $(OBJS) $(OUT)/obj/harness/rack_context.o -o $@ $(LDLIBS)

$(OUT)/patch_golden: $(HERE)/patch_golden.cpp $(OBJS)
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -DPQ_SCALA_FILES='"$(REPO)/tests/scala"' $< $(OBJS) -o $@ $(LDLIBS)

$(OUT)/bench_count: $(HERE)/bench.cpp $(OBJS)
	@mkdir -p $(OUT)
	$(CXX) $(FLAGS) -DCOUNT $< $(OBJS) -o $@ $(LDLIBS) $(WRAP)

# bench is pinned to core 4 so timings compare across runs; bench_count counts core-helper calls.
run: all
	cd $(OUT) && taskset -c 4 ./bench 192000 > bench.out && ./bench_count 96000 > bench_count.out
	@echo "Outputs in $(OUT)/*.out"

# Latch trajectory, slew, output and patch goldens from the real module; compare with the copies in tests/golden/.
golden: $(OUT)/golden $(OUT)/slew_golden $(OUT)/output_golden $(OUT)/patch_golden
	cd $(OUT) && ./golden > latch_trajectories.txt && ./slew_golden > slew_goldens.txt && ./output_golden > output_goldens.txt \
	    && ./patch_golden > patch_goldens.txt
	@echo "Goldens in $(OUT)/latch_trajectories.txt, $(OUT)/slew_goldens.txt, $(OUT)/output_goldens.txt and $(OUT)/patch_goldens.txt"

# Fails, naming the file, when any golden recorded from the current code differs from tests/golden/.
golden-check: golden
	diff -q $(REPO)/tests/golden/latch_trajectories.txt $(OUT)/latch_trajectories.txt
	diff -q $(REPO)/tests/golden/slew_goldens.txt $(OUT)/slew_goldens.txt
	diff -q $(REPO)/tests/golden/output_goldens.txt $(OUT)/output_goldens.txt
	diff -q $(REPO)/tests/golden/patch_goldens.txt $(OUT)/patch_goldens.txt
	@echo "All four goldens match tests/golden/."

# The real module's tuning switches, Scala import, the module menu's sections, the Quantization section's menus, each
# knob's menu, its Apply to rows and the TIME knobs' slew options, the knobs through process(), patch save and load,
# menu changes' steps in Rack's undo history, the global strip, and the presets, which the core tests can't reach.
module-check: $(OUT)/module_check
	$(OUT)/module_check

# The shipped presets, written as the module saves a preset, to copy into presets/PolyQuanta/.
presets: $(OUT)/shipped_presets
	$(OUT)/shipped_presets

# A new PolyQuanta's whole panel on each theme, as SVGs in PREVIEW_DIR, each turned into a PNG at 8 px per mm, and the
# parts sheet as Rack draws it, a PNG panel_preview writes itself (rack_raster.hpp). The labels
# are set in Share Tech Mono, Rack's own copy in assets/fonts/, which a fonts.conf of the harness's own adds to the
# system's fonts for rsvg-convert alone, so nothing is installed.
PREVIEW_FONTS_CONF := $(OUT)/preview-fonts.conf
preview: $(OUT)/panel_preview
	@test -n "$(PREVIEW_DIR)" || { echo "Name the folder to draw into: make -C tests/harness preview PREVIEW_DIR=<folder>"; exit 1; }
	@mkdir -p "$(PREVIEW_DIR)"
	@printf '<?xml version="1.0"?>\n<fontconfig><include ignore_missing="yes">/etc/fonts/fonts.conf</include><dir>%s</dir><cachedir>%s</cachedir></fontconfig>\n' \
	    '$(HERE)/assets/fonts' '$(OUT)/fontconfig' > $(PREVIEW_FONTS_CONF)
	files=$$($(OUT)/panel_preview "$(PREVIEW_DIR)") && for f in $$files; do \
	    case "$$f" in *.svg) FONTCONFIG_FILE=$(PREVIEW_FONTS_CONF) rsvg-convert -d 203.2 -p 203.2 "$$f" -o "$${f%.svg}.png" || exit 1; \
	    echo "$${f%.svg}.png";; *) echo "$$f";; esac; done

clean:
	rm -rf $(OUT)

-include $(shell find $(OUT) -name '*.d' 2>/dev/null)
