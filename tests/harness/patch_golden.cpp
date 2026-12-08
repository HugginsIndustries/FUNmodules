// Records a new module's patch, before any setting changes, and every patch of patch_saves.hpp, each tuning setup in
// each run, as tests/golden/patch_goldens.txt holds them: a line naming the patch, then each key in key order with
// its value as compact JSON. module_check checks the keys against patch_keys.hpp, which a change to saving can change
// along with them; this golden pins what the patches themselves hold, a new module's defaults among them.
#include "patch_saves.hpp"
#include <algorithm>

namespace {

void printPatch(const std::string& title, PolyQuanta& m) {
    json_t* patch = patchsaves::savedPatch(m);
    std::vector<std::string> keys;
    const char* key;
    json_t* value;
    json_object_foreach(patch, key, value) keys.push_back(key);
    std::sort(keys.begin(), keys.end());
    std::printf("# %s\n", title.c_str());
    for (const std::string& k : keys)
        std::printf("%s %s\n", k.c_str(), patchsaves::jsonText(json_object_get(patch, k.c_str())).c_str());
    json_decref(patch);
}

} // namespace

int main() {
    PolyQuanta* fresh = new PolyQuanta();
    printPatch("A new module", *fresh);
    delete fresh;
    for (const patchsaves::Setup& setup : patchsaves::tuningSetups()) {
        for (int run = 0; run < patchsaves::kRuns; ++run) {
            PolyQuanta* m = patchsaves::savedModule(setup, run);
            printPatch(std::string(setup.name) + ", run " + std::to_string(run + 1), *m);
            delete m;
        }
    }
    return 0;
}
