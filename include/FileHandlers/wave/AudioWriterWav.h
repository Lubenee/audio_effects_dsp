#pragma once
#include "AudioWriter.h"
#include "WaveData.h"

#include <fstream>
#include <cstring>

class AudioWriterWav : public AudioWriter {
    public:
    // Write standard 16-bit PCM WAV
    void write(const std::string& filepath, const AudioData& audio) override {
        std::ofstream ofs;
        ofs.open(filepath, std::ios::binary | std::ios::trunc | std::ios::out);
        if (!ofs.is_open()) {
            std::cerr << "Couldn't open output file.";
            return;
        }
        if (audio.num_channels == 0) {
            std::cerr << "Invalid channel count.\n";
            return;
        }

        constexpr uint16_t bits_per_sample = 16;
        const uint32_t byte_rate = audio.sample_rate * audio.num_channels * bits_per_sample / 8;

        // Number of bytes for one audio frame across all channels.
        // ex. stereo 16-bit -> 2 channels * 2 bytes = 4 bytes
        const uint16_t block_align = audio.num_channels * bits_per_sample / 8;

        // Convert float samples [-1, 1] to int16_t PCM
        std::vector<int16_t> pcm_samples(audio.samples.size());
        for (size_t i = 0; i < audio.samples.size(); ++i)
        {
            // Clamp in case processing pushed values outside [-1, 1]
            float s = std::clamp(audio.samples[i], -1.0f, 1.0f); 
            pcm_samples[i] = static_cast<int16_t>(s * 32767.0f);
        }

        // DATA Headeri
        ChunkHeader DATA_HEADER;
        std::memcpy(DATA_HEADER.id, "data", 4);
        DATA_HEADER.size = pcm_samples.size() * sizeof(uint16_t);

        // FMT Header 
        ChunkHeader FMT_HEADER;
        std::memcpy(FMT_HEADER.id, "fmt ", 4);
        FMT_HEADER.size = sizeof(FMT);

        // FMT BLOCK
        FMT FMT_BLOCK;
        FMT_BLOCK.audio_format = audio.audio_format;
        FMT_BLOCK.num_channels = audio.num_channels;
        FMT_BLOCK.sample_rate = audio.sample_rate;
        FMT_BLOCK.byte_rate = byte_rate;
        FMT_BLOCK.block_align = block_align;
        FMT_BLOCK.bits_per_sample = bits_per_sample;

        // RIFF Header
        RiffHeader riff;
        std::memcpy(riff.format, "WAVE", 4);
        std::memcpy(riff.header.id, "RIFF", 4);
        riff.header.size =
            4 +                     // "WAVE"
            sizeof(ChunkHeader) +   // FMT chunk header
            sizeof(FMT) +           // FMT payload
            sizeof(ChunkHeader) +   // DATA chunk header
            DATA_HEADER.size;       // DATA payload

        ofs.write(reinterpret_cast<const char *>(&riff), sizeof(RiffHeader));
        ofs.write(reinterpret_cast<const char *>(&FMT_HEADER), sizeof(ChunkHeader));
        ofs.write(reinterpret_cast<const char *>(&FMT_BLOCK), sizeof(FMT));
        ofs.write(reinterpret_cast<const char *>(&DATA_HEADER), sizeof(ChunkHeader));
        ofs.write(reinterpret_cast<const char *>(pcm_samples.data()), DATA_HEADER.size);

        if (!ofs)
        {
            std::cerr << "Failed while writing WAV file.\n";
            return;
        }

        ofs.clear(); ofs.close();
    }
};
