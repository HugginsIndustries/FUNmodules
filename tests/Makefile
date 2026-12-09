# Lightweight core test build that skips Rack SDK dependencies.
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall
CXXFLAGS += -DUNIT_TESTS -I../src -I../src/core
# Latch trajectory goldens, as an absolute path so the binary runs from any directory.
CXXFLAGS += -DPQ_LATCH_GOLDENS='"$(CURDIR)/golden/latch_trajectories.txt"'
# The Scala parser's golden .scl files, likewise.
CXXFLAGS += -DPQ_SCALA_FILES='"$(CURDIR)/scala"'
LDFLAGS ?=
# The publisher's test runs a second thread.
CXXFLAGS += -pthread
LDFLAGS += -pthread
# The settings' JSON, which the patch JSON round trips test, uses the system's Jansson, as the plugin uses the Rack SDK's.
LDLIBS += -ljansson

SRCS := main.cpp \
	ScaleTests.cpp \
	QuantLatchTests.cpp \
	LatchTrajectoryTests.cpp \
	LatchComparisonTests.cpp \
	StepLatch.cpp \
	SlewTests.cpp \
	SlewOptionsTests.cpp \
	VibratoTests.cpp \
	KnobMapsTests.cpp \
	TuningTableTests.cpp \
	TuningPresetsTests.cpp \
	TableDifferentialTests.cpp \
	ScalaParserTests.cpp \
	TuningModelTests.cpp \
	PatchJsonTests.cpp \
	ChannelSetsTests.cpp \
	LinearSearches.cpp \
	../src/core/PolyQuantaCore.cpp \
	../src/core/CentsText.cpp \
	../src/core/SettingsJson.cpp \
	../src/core/QuantLatch.cpp \
	../src/core/QuantaEngine.cpp \
	../src/core/ScaleDefs.cpp \
	../src/core/ScaleMask.cpp \
	../src/core/Slew.cpp \
	../src/core/Strum.cpp \
	../src/core/TuningTable.cpp \
	../src/core/TablePublisher.cpp \
	../src/core/TuningModel.cpp \
	../src/core/ScalaParser.cpp \
	../src/core/TuningPresets.cpp
# Headers the sources include, so header edits rebuild the tests too.
HDRS := $(wildcard ../src/core/*.hpp) golden/latch_scenarios.hpp LinearSearches.hpp StepLatch.hpp TableCompare.hpp TuningLookups.hpp
OUT := ../build/core_tests

.PHONY: all run clean

all: $(OUT)

run: $(OUT)
	@$(OUT)

$(OUT): $(SRCS) $(HDRS)
	@mkdir -p ../build
	@$(CXX) $(CXXFLAGS) $(SRCS) -o $(OUT) $(LDFLAGS) $(LDLIBS)

clean:
	@rm -f $(OUT)
