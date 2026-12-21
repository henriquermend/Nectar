#include <iostream>
#include "DspEngine.h"

int main() {
    DspEngine engine;
    engine.prepare(48000.0);

    Params p;
    p.drive = 3.0f;
    p.hpfHz = 120.0f;
    p.lpfHz = 6000.0f;

    float out = engine.processSample(0.25f, p);
    std::cout << "sample out: " << out << "\n";
    return 0;
}