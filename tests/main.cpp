// This runner builds only the core with UNIT_TESTS defined; it does not depend on Rack.
// tests/main.cpp — Headless core unit test runner for PolyQuanta core logic.
// IMPORTANT: This file is NOT part of the Rack plugin build; it is compiled
// only via the dedicated VS Code task with -DUNIT_TESTS. It introduces no
// dependencies on Rack SDK headers. All asserts live in core; this just invokes them.
// UNIT_TESTS is passed via build task; avoid redefining to suppress warnings.
// (If not defined, optionally define here.)
#ifndef UNIT_TESTS
#define UNIT_TESTS
#endif
#include <iostream>
#include "../src/core/PolyQuantaCore.hpp"
#include "../src/core/ThemeLibrary.hpp"
#include "TestFiles.hpp"

// Scale data tests (tests/ScaleTests.cpp), the MOS scales and their detection (tests/MosScalesTests.cpp), QuantLatch
// unit tests (tests/QuantLatchTests.cpp), latch trajectory goldens (tests/LatchTrajectoryTests.cpp), the cents latch
// against the step latch it replaced (tests/LatchComparisonTests.cpp), slew stage tests (tests/SlewTests.cpp), the
// slew options through the engine
// (tests/SlewOptionsTests.cpp), each channel's knobs through the engine (tests/ChannelKnobTests.cpp), the vibrato's
// tests (tests/VibratoTests.cpp), the change gates' gate and the engine's note changes (tests/ChangeGateTests.cpp),
// tuning table tests (tests/TuningTableTests.cpp), the built-in tunings' tests (tests/TuningPresetsTests.cpp), the
// tables' differential tests against the linear searches (tests/TableDifferentialTests.cpp), the Scala parser's tests
// (tests/ScalaParserTests.cpp), the tuning model's writers (tests/TuningModelTests.cpp), the patch JSON round trips
// (tests/PatchJsonTests.cpp), "Apply to ▸"'s channel sets (tests/ChannelSetsTests.cpp), which input each channel plays
// (tests/ChannelInputsTests.cpp), the channels' names (tests/ChannelNamesTests.cpp), the global strip's arrows
// (tests/StripStepsTests.cpp), the presets' lists (tests/PresetListTests.cpp), the panel's screws and theme
// (tests/PanelTests.cpp), the lit displays' colors and the knob rings' light strips (tests/LitDisplaysTests.cpp), and the theme files
// (tests/ThemeFilesTests.cpp);
// each returns 0 on success.
namespace pqtests { int run_scale_tests(); int run_mos_scales_tests(); int run_quant_latch_tests(); int run_latch_trajectory_tests(); int run_latch_comparison_tests(); int run_slew_tests(); int run_slew_options_tests(); int run_channel_knob_tests(); int run_vibrato_tests(); int run_change_gate_tests(); int run_tuning_table_tests(); int run_reference_pitch_tests(); int run_tuning_presets_tests(); int run_table_differential_tests(); int run_scala_parser_tests(); int run_tuning_model_tests(); int run_patch_json_tests(); int run_channel_sets_tests(); int run_channel_inputs_tests(); int run_channel_names_tests(); int run_strip_steps_tests(); int run_preset_list_tests(); int run_panel_tests(); int run_lit_displays_tests(); int run_theme_files_tests(); }

int main() {
    // The plugin's own themes, which the panel's and the displays' tests draw from, read as the plugin reads them at its
    // start
    for (const std::string& reason : hi::ui::loadShippedThemes(PQ_THEME_FILES, pqtests::readTestFile))
        std::cerr << "res/themes/" << reason << "\n";
    // Delegate to the core test harness; returns 0 on success.
    int rc = pqtests::run_core_tests();
    // Then the scale data, the latch's unit tests, and the trajectory goldens replayed through the core latch.
    if (rc == 0) rc = pqtests::run_scale_tests();
    if (rc == 0) rc = pqtests::run_mos_scales_tests();
    if (rc == 0) rc = pqtests::run_quant_latch_tests();
    if (rc == 0) rc = pqtests::run_latch_trajectory_tests();
    if (rc == 0) rc = pqtests::run_latch_comparison_tests();
    if (rc == 0) rc = pqtests::run_slew_tests();
    if (rc == 0) rc = pqtests::run_slew_options_tests();
    if (rc == 0) rc = pqtests::run_channel_knob_tests();
    if (rc == 0) rc = pqtests::run_vibrato_tests();
    if (rc == 0) rc = pqtests::run_change_gate_tests();
    if (rc == 0) rc = pqtests::run_tuning_table_tests();
    if (rc == 0) rc = pqtests::run_reference_pitch_tests();
    if (rc == 0) rc = pqtests::run_tuning_presets_tests();
    if (rc == 0) rc = pqtests::run_table_differential_tests();
    if (rc == 0) rc = pqtests::run_scala_parser_tests();
    if (rc == 0) rc = pqtests::run_tuning_model_tests();
    if (rc == 0) rc = pqtests::run_patch_json_tests();
    if (rc == 0) rc = pqtests::run_channel_sets_tests();
    if (rc == 0) rc = pqtests::run_channel_inputs_tests();
    if (rc == 0) rc = pqtests::run_channel_names_tests();
    if (rc == 0) rc = pqtests::run_strip_steps_tests();
    if (rc == 0) rc = pqtests::run_preset_list_tests();
    if (rc == 0) rc = pqtests::run_panel_tests();
    if (rc == 0) rc = pqtests::run_lit_displays_tests();
    if (rc == 0) rc = pqtests::run_theme_files_tests();
    // This build's success line. tests/Makefile runs two builds and prints "All core tests passed." once both pass.
    if (rc == 0) {
        std::cout << "Core tests passed.\n";
    }
    return rc; // Non-zero if any assertion failed (assert aborts earlier normally).
}
