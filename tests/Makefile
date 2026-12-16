# Lightweight core test build that skips Rack SDK dependencies.
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall
CXXFLAGS += -DUNIT_TESTS -I../src -I../src/core
# Latch trajectory goldens, as an absolute path so the binary runs from any directory.
CXXFLAGS += -DPQ_LATCH_GOLDENS='"$(CURDIR)/golden/latch_trajectories.txt"'
# The Scala parser's golden .scl files, likewise.
CXXFLAGS += -DPQ_SCALA_FILES='"$(CURDIR)/scala"'
# The plugin's own theme files, likewise.
CXXFLAGS += -DPQ_THEME_FILES='"$(abspath $(CURDIR)/../res/themes)"'
LDFLAGS ?=
# The publisher's test runs a second thread.
CXXFLAGS += -pthread
LDFLAGS += -pthread
# The settings' JSON, which the patch JSON round trips test, uses the system's Jansson, as the plugin uses the Rack SDK's.
LDLIBS += -ljansson

SRCS := main.cpp \
	ScaleTests.cpp \
	MosScalesTests.cpp \
	QuantLatchTests.cpp \
	LatchTrajectoryTests.cpp \
	LatchComparisonTests.cpp \
	StepLatch.cpp \
	SlewTests.cpp \
	SlewOptionsTests.cpp \
	ChannelKnobTests.cpp \
	VibratoTests.cpp \
	ChangeGateTests.cpp \
	TuningTableTests.cpp \
	ReferencePitchTests.cpp \
	TuningPresetsTests.cpp \
	TableDifferentialTests.cpp \
	ScalaParserTests.cpp \
	TuningModelTests.cpp \
	PatchJsonTests.cpp \
	ChannelSetsTests.cpp \
	ChannelInputsTests.cpp \
	ChannelNamesTests.cpp \
	StripStepsTests.cpp \
	PresetListTests.cpp \
	PanelTests.cpp \
	LitDisplaysTests.cpp \
	ThemeFilesTests.cpp \
	LinearSearches.cpp \
	../src/core/PolyQuantaCore.cpp \
	../src/core/MosScales.cpp \
	../src/core/ChannelInputs.cpp \
	../src/core/CentsText.cpp \
	../src/core/OutputUnits.cpp \
	../src/core/SettingsJson.cpp \
	../src/core/ChannelNames.cpp \
	../src/core/QuantLatch.cpp \
	../src/core/QuantaEngine.cpp \
	../src/core/Vibrato.cpp \
	../src/core/ScaleDefs.cpp \
	../src/core/ScaleMask.cpp \
	../src/core/Slew.cpp \
	../src/core/Strum.cpp \
	../src/core/TuningTable.cpp \
	../src/core/TablePublisher.cpp \
	../src/core/TuningModel.cpp \
	../src/core/ScalaParser.cpp \
	../src/core/TuningPresets.cpp \
	../src/core/ReferencePitch.cpp \
	../src/core/StripSteps.cpp \
	../src/core/PresetList.cpp \
	../src/core/PanelTheme.cpp \
	../src/core/PanelArch.cpp \
	../src/core/PanelScrews.cpp \
	../src/core/PanelSets.cpp \
	../src/core/LitColors.cpp \
	../src/core/DisplayColors.cpp \
	../src/core/ThemeFiles.cpp \
	../src/core/ThemeLibrary.cpp \
	../src/core/LightStrip.cpp
# Headers the sources include, so header edits rebuild the tests too.
HDRS := $(wildcard ../src/core/*.hpp) golden/latch_scenarios.hpp LinearSearches.hpp StepLatch.hpp TableCompare.hpp TestFiles.hpp TuningLookups.hpp
# The tests build twice, each to its own binary: OUT with the compiler's defaults, and OUT_FMA at x86-64-v3 with every
# multiply-add fused into one rounding, as CI's GCC (Ubuntu 26.04's, which defaults to x86-64-v3) and the Apple Silicon
# package compile them, so a result that holds only when a product rounds before its sum fails here too. OUT_FMA needs
# an x86-64 CPU with AVX2 and FMA.
OUT := ../build/core_tests
OUT_FMA := ../build/core_tests_fma
FMA_FLAGS := -march=x86-64-v3 -ffp-contract=fast

.PHONY: all run clean

all: $(OUT) $(OUT_FMA)

# Runs both builds in full, even when the first fails, then prints the success line once both have passed, or names
# each build that failed.
run: $(OUT) $(OUT_FMA)
	@d=0; f=0; \
	echo "Core tests built with the compiler's defaults, $(OUT:../%=%):"; $(OUT) || d=1; \
	echo "Core tests built at x86-64-v3 with fused multiply-adds, $(OUT_FMA:../%=%):"; $(OUT_FMA) || f=1; \
	[ $$d = 0 ] || echo "Core tests FAILED in the build with the compiler's defaults, $(OUT:../%=%)."; \
	[ $$f = 0 ] || echo "Core tests FAILED in the x86-64-v3 build with fused multiply-adds, $(OUT_FMA:../%=%)."; \
	[ $$d$$f = 00 ] || exit 1; \
	echo "All core tests passed."

$(OUT): $(SRCS) $(HDRS)
	@mkdir -p ../build
	@$(CXX) $(CXXFLAGS) $(SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

$(OUT_FMA): $(SRCS) $(HDRS)
	@mkdir -p ../build
	@$(CXX) $(CXXFLAGS) $(FMA_FLAGS) $(SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	@rm -f $(OUT) $(OUT_FMA)
