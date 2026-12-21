#include <iostream>
#include "DspEngine.h"

int main() {
    DspEngine engine;
    engine.prepare(48000.0);

    Params p;
    p.drive = 3.0f;
    p.hpfHz = 120.0f;
    p.lpfHz = 6000.0f;

    const AmpModel models[] = { AmpModel::Clean, AmpModel::Crunch, AmpModel::Night };
    const char* names[] = { "Clean", "Crunch", "Night" };

    for (int i = 0; i < 3; ++i) {
        p.ampModel = models[i];
        float out = 0.0f;
        for (int n = 0; n < 300; ++n) {
            out = engine.processSample(0.25f, p);
        }
        std::cout << names[i] << " out: " << out << "\n";
    }

    return 0;
}
