# Per-machine settings (e.g. RACK_DIR=/abs/path/to/Rack-SDK); see .env.example.
# Assignments here override the environment (which may hold a stale RACK_DIR),
# while a command-line `make RACK_DIR=...` still overrides both.
-include .env

# If RACK_DIR is not defined when calling the Makefile, default to two directories above
RACK_DIR ?= ../..

# FLAGS will be passed to both the C and C++ compiler
FLAGS +=
CFLAGS +=
CXXFLAGS +=

# Careful about linking to shared libraries, since you can't assume much about the user's environment and library search path.
# Static libraries are fine, but they should be added to this plugin's build system.
LDFLAGS +=

# Add .cpp files to the build (exclude legacy duplicate file)
SOURCES += $(wildcard src/*.cpp)
# Include core subdirectory sources
SOURCES += $(wildcard src/core/*.cpp)
# Include deeper core ui sources (relocated Quantities)
SOURCES += $(wildcard src/core/ui/*.cpp)

# Add files to the ZIP package when running `make dist`
# The compiled plugin and "plugin.json" are automatically added.
DISTRIBUTABLES += res
DISTRIBUTABLES += $(wildcard LICENSE*)
DISTRIBUTABLES += $(wildcard presets)

# Include the Rack plugin Makefile framework
RACK_PLUGIN_MK := $(RACK_DIR)/plugin.mk
ifneq ($(wildcard $(RACK_PLUGIN_MK)),)
include $(RACK_PLUGIN_MK)
else
$(info Rack SDK plugin.mk not found at $(RACK_PLUGIN_MK); skipping plugin-only targets.)
endif

# Convenience targets usable from any terminal (and by Cascade)


.PHONY: quick core_tests compiledb

# Parallel build (defers to the plugin’s default build)
NPROC ?= $(shell nproc 2>/dev/null || echo 4)
# Name `all` explicitly: without plugin.mk, `quick` is the default goal and a bare
# $(MAKE) would recurse into itself forever.
quick:
	@$(MAKE) -j$(NPROC) all

# Headless unit tests (build via the standalone tests Makefile)
build/core_tests:
	@$(MAKE) -C tests ../$@

# Both core test builds at once, then both runs (tests/Makefile)
core_tests:
	@$(MAKE) -C tests -j2 run

# Regenerate compile_commands.json for clangd (untracked; needs `bear`).
# Bear only records compilers it sees run, so drop the objects first to capture every
# source file. Only build/ is removed; `make clean` would also delete a packaged dist/.
compiledb:
	rm -rf build
	bear --output compile_commands.json -- $(MAKE) -j$(NPROC) all