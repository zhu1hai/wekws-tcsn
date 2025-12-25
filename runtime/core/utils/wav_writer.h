#ifndef WAV_WRITER_H
#define WAV_WRITER_H

#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <fstream>

struct WavHeader {
    char chunkId[4];
    uint32_t chunkSize;
    char format[4];
    char subchunk1Id[4];
    uint32_t subchunk1Size;
    uint16_t audioFormat;
    uint16_t numChannels;
    uint32_t sampleRate;
    uint32_t byteRate;
    uint16_t blockAlign;
    uint16_t bitsPerSample;
    char subchunk2Id[4];
    uint32_t subchunk2Size;
};

void saveWav(const std::string& filename, const std::vector<int16_t>& audioData, uint32_t sampleRate) {
    std::ofstream file(filename, std::ios::binary);

    if (!file.is_open()) {
        std::cerr << "Failed to open file for writing: " << filename << std::endl;
        return;
    }

    WavHeader header;
    std::strcpy(header.chunkId, "RIFF");
    header.chunkSize = 36 + audioData.size() * sizeof(int16_t);
    std::strcpy(header.format, "WAVE");
    std::strcpy(header.subchunk1Id, "fmt ");
    header.subchunk1Size = 16;
    header.audioFormat = 1;
    header.numChannels = 1;  // Mono audio
    header.sampleRate = 16000;
    header.byteRate = 16000 * sizeof(int16_t);
    header.blockAlign = sizeof(int16_t);
    header.bitsPerSample = 16;
    std::strcpy(header.subchunk2Id, "data");
    header.subchunk2Size = audioData.size() * sizeof(int16_t);

    file.write(reinterpret_cast<const char*>(&header), sizeof(header));
    file.write(reinterpret_cast<const char*>(audioData.data()), audioData.size() * sizeof(int16_t));

    file.close();

    std::cout << "WAV file saved: " << filename << std::endl;
}

#endif // WAV_WRITER_H

