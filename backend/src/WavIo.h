#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

struct WavData {
    uint32_t sampleRate = 48000;
    uint16_t channels = 1;
    uint16_t bitsPerSample = 16;
    bool isFloat = false;
    std::vector<float> samples; // interleaved: frames * channels
};

namespace wav_detail {

inline uint16_t readU16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

inline int16_t readI16(const uint8_t* p) {
    return static_cast<int16_t>(readU16(p));
}

inline uint32_t readU32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0])
         | (static_cast<uint32_t>(p[1]) << 8)
         | (static_cast<uint32_t>(p[2]) << 16)
         | (static_cast<uint32_t>(p[3]) << 24);
}

inline float readF32(const uint8_t* p) {
    uint32_t u = readU32(p);
    float f = 0.0f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
}

inline void writeU16(std::ofstream& out, uint16_t v) {
    const uint8_t b[2] = {
        static_cast<uint8_t>(v & 0xFFu),
        static_cast<uint8_t>((v >> 8) & 0xFFu)
    };
    out.write(reinterpret_cast<const char*>(b), 2);
}

inline void writeI16(std::ofstream& out, int16_t v) {
    writeU16(out, static_cast<uint16_t>(v));
}

inline void writeU32(std::ofstream& out, uint32_t v) {
    const uint8_t b[4] = {
        static_cast<uint8_t>(v & 0xFFu),
        static_cast<uint8_t>((v >> 8) & 0xFFu),
        static_cast<uint8_t>((v >> 16) & 0xFFu),
        static_cast<uint8_t>((v >> 24) & 0xFFu)
    };
    out.write(reinterpret_cast<const char*>(b), 4);
}

inline void writeF32(std::ofstream& out, float v) {
    uint32_t u = 0;
    std::memcpy(&u, &v, sizeof(u));
    writeU32(out, u);
}

} // namespace wav_detail

inline bool loadWav(const std::string& path, WavData& out, std::string& err) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        err = "Nao foi possivel abrir o arquivo de entrada: " + path;
        return false;
    }

    uint8_t riff[12]{};
    in.read(reinterpret_cast<char*>(riff), 12);
    if (in.gcount() != 12 || std::memcmp(riff, "RIFF", 4) != 0 || std::memcmp(riff + 8, "WAVE", 4) != 0) {
        err = "Arquivo WAV invalido (cabecalho RIFF/WAVE ausente).";
        return false;
    }

    bool hasFmt = false;
    bool hasData = false;
    uint16_t audioFormat = 0;
    uint16_t channels = 0;
    uint32_t sampleRate = 0;
    uint16_t bitsPerSample = 0;
    std::vector<uint8_t> rawData;

    while (in && (!hasFmt || !hasData)) {
        uint8_t hdr[8]{};
        in.read(reinterpret_cast<char*>(hdr), 8);
        if (in.gcount() != 8) break;

        const uint32_t chunkSize = wav_detail::readU32(hdr + 4);
        const std::streamoff paddedSize = static_cast<std::streamoff>(chunkSize) + (chunkSize & 1u);

        if (std::memcmp(hdr, "fmt ", 4) == 0) {
            if (chunkSize < 16) {
                err = "Chunk fmt invalido.";
                return false;
            }
            std::vector<uint8_t> fmt(chunkSize);
            in.read(reinterpret_cast<char*>(fmt.data()), static_cast<std::streamsize>(chunkSize));
            if (in.gcount() != static_cast<std::streamsize>(chunkSize)) {
                err = "Falha ao ler chunk fmt.";
                return false;
            }
            if (chunkSize & 1u) in.seekg(1, std::ios::cur);

            audioFormat = wav_detail::readU16(fmt.data() + 0);
            channels = wav_detail::readU16(fmt.data() + 2);
            sampleRate = wav_detail::readU32(fmt.data() + 4);
            bitsPerSample = wav_detail::readU16(fmt.data() + 14);

            if (audioFormat == 0xFFFEu && chunkSize >= 40) {
                audioFormat = wav_detail::readU16(fmt.data() + 24);
            }
            hasFmt = true;
        } else if (std::memcmp(hdr, "data", 4) == 0) {
            rawData.resize(chunkSize);
            in.read(reinterpret_cast<char*>(rawData.data()), static_cast<std::streamsize>(chunkSize));
            if (in.gcount() != static_cast<std::streamsize>(chunkSize)) {
                err = "Falha ao ler chunk data.";
                return false;
            }
            if (chunkSize & 1u) in.seekg(1, std::ios::cur);
            hasData = true;
        } else {
            in.seekg(paddedSize, std::ios::cur);
        }
    }

    if (!hasFmt || !hasData) {
        err = "Arquivo WAV incompleto (fmt ou data ausente).";
        return false;
    }
    if (channels < 1 || channels > 2) {
        err = "Apenas WAV mono (1ch) ou estereo (2ch) e suportado.";
        return false;
    }
    if (sampleRate == 0) {
        err = "Sample rate invalido no WAV.";
        return false;
    }

    const bool isPcm16 = (audioFormat == 1 && bitsPerSample == 16);
    const bool isFloat32 = (audioFormat == 3 && bitsPerSample == 32);
    if (!isPcm16 && !isFloat32) {
        err = "Formato WAV nao suportado (apenas PCM 16-bit ou IEEE Float 32-bit).";
        return false;
    }

    const size_t bytesPerSample = bitsPerSample / 8;
    const size_t totalSamples = rawData.size() / bytesPerSample;

    out.sampleRate = sampleRate;
    out.channels = channels;
    out.bitsPerSample = bitsPerSample;
    out.isFloat = isFloat32;
    out.samples.resize(totalSamples);

    if (isPcm16) {
        constexpr float invScale = 1.0f / 32768.0f;
        for (size_t i = 0; i < totalSamples; ++i) {
            out.samples[i] = static_cast<float>(wav_detail::readI16(rawData.data() + i * 2)) * invScale;
        }
    } else {
        for (size_t i = 0; i < totalSamples; ++i) {
            out.samples[i] = wav_detail::readF32(rawData.data() + i * 4);
        }
    }

    return true;
}

inline bool saveWav(const std::string& path, const WavData& wav, std::string& err) {
    if (wav.channels < 1 || wav.channels > 2 || wav.sampleRate == 0) {
        err = "Parametros invalidos para gravacao de WAV.";
        return false;
    }

    std::ofstream out(path, std::ios::binary);
    if (!out) {
        err = "Nao foi possivel criar o arquivo de saida: " + path;
        return false;
    }

    const uint16_t bits = wav.isFloat ? 32 : 16;
    const uint16_t formatTag = wav.isFloat ? 3 : 1;
    const uint16_t blockAlign = static_cast<uint16_t>(wav.channels * (bits / 8));
    const uint32_t byteRate = wav.sampleRate * blockAlign;
    const uint32_t dataSize = static_cast<uint32_t>(wav.samples.size() * (bits / 8));
    const uint32_t riffSize = 36u + dataSize;

    out.write("RIFF", 4);
    wav_detail::writeU32(out, riffSize);
    out.write("WAVE", 4);

    out.write("fmt ", 4);
    wav_detail::writeU32(out, 16u);
    wav_detail::writeU16(out, formatTag);
    wav_detail::writeU16(out, wav.channels);
    wav_detail::writeU32(out, wav.sampleRate);
    wav_detail::writeU32(out, byteRate);
    wav_detail::writeU16(out, blockAlign);
    wav_detail::writeU16(out, bits);

    out.write("data", 4);
    wav_detail::writeU32(out, dataSize);

    if (wav.isFloat) {
        for (float s : wav.samples) {
            wav_detail::writeF32(out, s);
        }
    } else {
        for (float s : wav.samples) {
            const float clamped = std::clamp(s, -1.0f, 1.0f);
            const int32_t pcm = static_cast<int32_t>(std::lround(clamped * 32767.0f));
            wav_detail::writeI16(out, static_cast<int16_t>(std::clamp<int32_t>(pcm, -32768, 32767)));
        }
    }

    if (!out) {
        err = "Erro ao escrever dados no arquivo WAV: " + path;
        return false;
    }
    return true;
}
