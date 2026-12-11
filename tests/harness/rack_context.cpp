// A Rack context with an engine and an undo history, for harness programs that use ParamQuantity, whose getValue()
// and setValue() go through APP->engine, or that record menu changes in Rack's own history and undo them. Engine's and
// State's constructors are internal to Rack, which rack.hpp enforces, so this file includes only the headers it needs.
#include <common.hpp>
#include <context.hpp>
#include <engine/Engine.hpp>
#include <history.hpp>
#include <random.hpp>

void initRackContext() {
    // The engine picks each module's id at random until it finds an unused one, as Rack's random seeds itself at start
    rack::random::init();
    rack::contextSet(new rack::Context);
    APP->engine = new rack::engine::Engine;
    APP->history = new rack::history::State;
}

// Empties Rack's undo history, as a new patch starts it. Rack keeps only its newest steps, dropping the oldest as each
// is added, so a check that counts steps after many others starts from here.
void freshHistory() {
    delete APP->history;
    APP->history = new rack::history::State;
}
