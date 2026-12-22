#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>
#include "DspEngine.h"
#include "WavIo.h"

namespace {

int runQuickTest() {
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

void printUsage(const char* exe) {
    std::cout << "Uso:\n"
              << "  " << exe << "                       (executa teste rapido)\n"
              << "  " << exe << " input.wav output.wav [opcoes]\n\n"
              << "Opcoes:\n"
              << "  --amp 0|1|2|clean|crunch|night\n"
              << "  --gain 0..10\n"
              << "  --hpf Hz\n"
              << "  --lpf Hz\n"
              << "  --od 0..1       (Overdrive mix; > 0 ativa)\n"
              << "  --fuzz 0..1     (Fuzz mix; > 0 ativa)\n"
              << "  --chorus 0..1   (Chorus mix; > 0 ativa)\n"
              << "  --delay 0..1    (Delay mix; > 0 ativa)\n"
              << "  --reverb 0..1   (Solstice reverb mix; > 0 ativa)\n";
}

bool parseAmpArg(const std::string& val, AmpModel& model) {
    std::string low = val;
    for (char& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (low == "0" || low == "clean") { model = AmpModel::Clean; return true; }
    if (low == "1" || low == "crunch") { model = AmpModel::Crunch; return true; }
    if (low == "2" || low == "night") { model = AmpModel::Night; return true; }
    return false;
}

bool parseFloatArg(int& i, int argc, char** argv, const char* flag, float& out) {
    if (i + 1 >= argc) {
        std::cerr << "Erro: " << flag << " exige um valor numerico.\n";
        return false;
    }
    out = std::strtof(argv[++i], nullptr);
    return true;
}

const char* ampName(AmpModel m) {
    switch (m) {
        case AmpModel::Clean:  return "Clean";
        case AmpModel::Crunch: return "Crunch";
        case AmpModel::Night:  return "Night";
    }
    return "Clean";
}

} // namespace

int main(int argc, char** argv) {
    if (argc <= 1) {
        return runQuickTest();
    }

    std::string inputPath;
    std::string outputPath;
    Params p;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        if (arg == "--amp") {
            if (i + 1 >= argc || !parseAmpArg(argv[++i], p.ampModel)) {
                std::cerr << "Erro: --amp exige 0|1|2 ou clean|crunch|night.\n";
                return 1;
            }
        } else if (arg == "--gain") {
            if (!parseFloatArg(i, argc, argv, "--gain", p.ampGain)) return 1;
        } else if (arg == "--hpf") {
            if (!parseFloatArg(i, argc, argv, "--hpf", p.hpfHz)) return 1;
        } else if (arg == "--lpf") {
            if (!parseFloatArg(i, argc, argv, "--lpf", p.lpfHz)) return 1;
        } else if (arg == "--od") {
            float m = 0.0f;
            if (!parseFloatArg(i, argc, argv, "--od", m)) return 1;
            m = std::clamp(m, 0.0f, 1.0f);
            p.overdriveEnabled = (m > 0.0f);
            p.overdriveMix = m;
        } else if (arg == "--fuzz") {
            float m = 0.0f;
            if (!parseFloatArg(i, argc, argv, "--fuzz", m)) return 1;
            m = std::clamp(m, 0.0f, 1.0f);
            p.fuzzEnabled = (m > 0.0f);
            p.fuzzMix = m;
        } else if (arg == "--chorus") {
            float m = 0.0f;
            if (!parseFloatArg(i, argc, argv, "--chorus", m)) return 1;
            m = std::clamp(m, 0.0f, 1.0f);
            p.chorusEnabled = (m > 0.0f);
            p.chorusMix = m;
        } else if (arg == "--delay") {
            float m = 0.0f;
            if (!parseFloatArg(i, argc, argv, "--delay", m)) return 1;
            m = std::clamp(m, 0.0f, 1.0f);
            p.delayEnabled = (m > 0.0f);
            p.delayMix = m;
        } else if (arg == "--reverb") {
            float m = 0.0f;
            if (!parseFloatArg(i, argc, argv, "--reverb", m)) return 1;
            m = std::clamp(m, 0.0f, 1.0f);
            p.solsticeEnabled = (m > 0.0f);
            p.solsticeMix = m;
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "Opcao desconhecida: " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        } else if (inputPath.empty()) {
            inputPath = arg;
        } else if (outputPath.empty()) {
            outputPath = arg;
        } else {
            std::cerr << "Argumento posicional inesperado: " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }

    if (inputPath.empty() || outputPath.empty()) {
        std::cerr << "Erro: informe input.wav e output.wav.\n";
        printUsage(argv[0]);
        return 1;
    }

    WavData wav;
    std::string err;
    if (!loadWav(inputPath, wav, err)) {
        std::cerr << "Erro ao ler WAV: " << err << "\n";
        return 1;
    }

    std::array<DspEngine, 2> engines;
    for (uint16_t ch = 0; ch < wav.channels; ++ch) {
        engines[ch].prepare(static_cast<double>(wav.sampleRate));
        engines[ch].setAmpModel(p.ampModel);
    }

    const size_t totalFrames = wav.samples.size() / wav.channels;
    for (size_t frame = 0; frame < totalFrames; ++frame) {
        for (uint16_t ch = 0; ch < wav.channels; ++ch) {
            const size_t idx = frame * wav.channels + ch;
            wav.samples[idx] = engines[ch].processSample(wav.samples[idx], p);
        }
    }

    if (!saveWav(outputPath, wav, err)) {
        std::cerr << "Erro ao gravar WAV: " << err << "\n";
        return 1;
    }

    std::cout << "Processado: " << inputPath << " -> " << outputPath
              << " (" << wav.sampleRate << " Hz, " << wav.channels << " ch, "
              << totalFrames << " frames, amp=" << ampName(p.ampModel) << ")\n";
    return 0;
}
