// A Rack context with an engine, for harness programs that use ParamQuantity: its getValue() and
// setValue() go through APP->engine. Engine's constructor is internal to Rack, which rack.hpp
// enforces, so this file includes only the headers it needs.
#include <common.hpp>
#include <context.hpp>
#include <engine/Engine.hpp>

void initRackContext() {
    rack::contextSet(new rack::Context);
    APP->engine = new rack::engine::Engine;
}
