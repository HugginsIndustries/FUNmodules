// Each channel's name (ChannelNames, and channelNamesToJson and channelNamesFromJson in SettingsJson): the defaults,
// the length rule, the name an edited box keeps, and the names' round trip through patch JSON, written as Rack writes a
// patch. module_check checks the names through the module, its channel displays and its jacks.
#include "../src/core/ChannelNames.hpp"
#include "../src/core/SettingsJson.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Channel names test failed: %s\n", what.c_str()); ++failures; }
}

// A new set of names reads "CHANNEL 1" onward, without a leading zero, to the last channel.
void testDefaults() {
    const hi::dsp::ChannelNames names;
    check(names.names[0] == "CHANNEL 1" && names.names[7] == "CHANNEL 8" && names.names[15] == "CHANNEL 16",
          "new names read CHANNEL 1 to CHANNEL 16, not \"" + names.names[0] + "\" to \"" + names.names[15] + "\"");
}

// A name holds at most 16 characters, a UTF-8 character counting as one.
void testNameFits() {
    struct Name { const char* what; std::string name; bool fits; };
    const Name cases[] = {
        {"CHANNEL 1", "CHANNEL 1", true}, {"an emptied name", "", true}, {"a 16-character name", "LEAD SYNTH LAYER", true},
        {"a 17-character name", "LEAD SYNTH LAYERS", false}, {"a name with a cent sign in its 16th place", "LEAD SYNTH LAYE¢", true},
        {"a name with a cent sign in its 17th place", "LEAD SYNTH LAYER¢", false},
    };
    for (const Name& n : cases) check(hi::dsp::channelNameFits(n.name) == n.fits, std::string(n.what) + (n.fits ? " fits" : " doesn't fit"));
}

// What an edited box gives its channel: the text without the spaces at either end, or the default for nothing left.
void testKeptName() {
    struct Kept { std::string typed; std::string kept; };
    const Kept cases[] = {
        {"BASS", "BASS"}, {"  PAD ", "PAD"}, {"LEAD  2", "LEAD  2"}, {"", "CHANNEL 3"}, {"   ", "CHANNEL 3"},
    };
    for (const Kept& k : cases)
        check(hi::dsp::keptChannelName(k.typed, 2) == k.kept,
              "channel 3's box holding \"" + k.typed + "\" gives \"" + hi::dsp::keptChannelName(k.typed, 2) + "\", not \"" + k.kept + "\"");
}

// The names of the first 8 channels save under "channelNames", an array of 8, and load exactly, a quote and a
// character outside ASCII included, while channels past the count are neither saved nor loaded: a patch holding 16
// names loads only its first 8 into a module of 8.
void testRoundTrip() {
    hi::dsp::ChannelNames names;
    const std::string given[] = {"BASS", "LEAD \"2\"", "PAD ü", "", "KICK", "SNARE", "HAT", "CHORD 10ch"};
    for (int c = 0; c < 8; ++c) names.names[c] = given[c];
    names.names[8] = "NINE";
    json_t* saved = json_object();
    hi::dsp::channelNamesToJson(saved, names, 8);
    char* dumped = json_dumps(saved, JSON_INDENT(2));      // as rack::patch::Manager::saveAutosave writes it
    json_decref(saved);
    json_error_t error;
    json_t* reread = json_loads(dumped, 0, &error);
    std::free(dumped);
    const json_t* array = json_object_get(reread, "channelNames");
    check(array && json_is_array(array) && json_array_size(array) == 8, "the names save as an array of 8 under channelNames");
    hi::dsp::ChannelNames loaded;
    hi::dsp::channelNamesFromJson(reread, loaded, 8);
    json_decref(reread);
    for (int c = 0; c < 8; ++c)
        check(loaded.names[c] == given[c], "channel " + std::to_string(c + 1) + "'s name loads as \"" + given[c] + "\", not \"" + loaded.names[c] + "\"");
    json_t* sixteen = json_object();
    hi::dsp::channelNamesToJson(sixteen, names, 16);
    const json_t* wide = json_object_get(sixteen, "channelNames");
    check(wide && json_array_size(wide) == 16 && std::string(json_string_value(json_array_get(wide, 8))) == "NINE",
          "16 names save as an array of 16, channel 9's among them");
    hi::dsp::ChannelNames narrow;
    hi::dsp::channelNamesFromJson(sixteen, narrow, 8);
    json_decref(sixteen);
    check(narrow.names[0] == "BASS" && narrow.names[8] == "CHANNEL 9",
          "a patch of 16 names loads only its first 8 into a module of 8, channel 9 keeping its default, not \"" + narrow.names[8] + "\"");
}

// A patch without the key keeps every name, and a short array or an entry that isn't a string keeps the names it
// doesn't give.
void testMissingNamesKeepDefaults() {
    json_t* empty = json_object();
    hi::dsp::ChannelNames fromEmpty;
    fromEmpty.names[0] = "BASS";
    hi::dsp::channelNamesFromJson(empty, fromEmpty, 8);
    json_decref(empty);
    check(fromEmpty.names[0] == "BASS" && fromEmpty.names[1] == "CHANNEL 2", "a patch without channelNames keeps the names as they were");
    json_t* partial = json_object();
    json_t* a = json_array();
    json_array_append_new(a, json_string("LEAD"));
    json_array_append_new(a, json_integer(7));
    json_object_set_new(partial, "channelNames", a);
    hi::dsp::ChannelNames fromPartial;
    hi::dsp::channelNamesFromJson(partial, fromPartial, 8);
    json_decref(partial);
    check(fromPartial.names[0] == "LEAD" && fromPartial.names[1] == "CHANNEL 2" && fromPartial.names[2] == "CHANNEL 3",
          "a short channelNames with a number in it names channel 1 alone, and the rest keep their defaults");
}

} // namespace

namespace pqtests {
// Returns 0 when every channel names test passes.
int run_channel_names_tests() {
    failures = 0;
    testDefaults();
    testNameFits();
    testKeptName();
    testRoundTrip();
    testMissingNamesKeepDefaults();
    if (failures) std::fprintf(stderr, "Channel names tests FAILED: %d check(s)\n", failures);
    return failures ? 1 : 0;
}
}
