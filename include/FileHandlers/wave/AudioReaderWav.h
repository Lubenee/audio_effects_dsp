#pragma once
#include "AudioReader.h"
#include "WaveData.h"

#include <fstream>
#include <cstring>
#include <stdexcept>
#include <string>

// A custom exception class inheriting from std::runtime_error.
// This is efficient because it leverages standard library mechanisms and is easy to catch.
class WavReadError : public std::runtime_error {
public:
    explicit WavReadError(const std::string& msg) 
        : std::runtime_error(msg) {}
};

class AudioReaderWav : public AudioReader {
private:
    /**
     * Scans forward in the ifstream until it finds a chunk with the expected ID.
     * Leaves the standard get-pointer at the start of the chunk's data.
     */
    bool findChunk(std::ifstream& ifs, const char* expected_id, ChunkHeader& outHeader) {
        while (!ifs.eof()) {
            ifs.read(reinterpret_cast<char*>(&outHeader), sizeof(ChunkHeader));
            if (!ifs) return false;

            printChunkHeader(outHeader);

            if (std::memcmp(outHeader.id, expected_id, 4) == 0) {
                return true;
            }

            // Skip whatever the chunk tells us to skip
            // RIFF specs say chunks are padded to an even number of bytes
            uint32_t skip = outHeader.size + (outHeader.size % 2);
            ifs.seekg(skip, std::ios::cur);
            
            if (!ifs) return false;
        }
        return false;
    }

    void verifyRiffHeader(const RiffHeader& riff_header) const {
        if (std::memcmp(riff_header.header.id, "RIFF", 4) != 0) {
            throw WavReadError("RIFF header is not correct.");
        }
        if (std::memcmp(riff_header.format, "WAVE", 4) != 0) {
            throw WavReadError("WAVE format is not correct.");
        }
    }

    void verifyFmtData(const FMT& fmt_data) const {
        if (fmt_data.audio_format != WavFormat::PCM && fmt_data.audio_format != WavFormat::IEEE_FLOAT) {
            throw WavReadError("Audio format is not correct. Accepted formats are PCM (" + std::to_string(WavFormat::PCM) + ") and IEEE Float (" + std::to_string(WavFormat::IEEE_FLOAT) + ").");
        }
        if (fmt_data.num_channels != 1 && fmt_data.num_channels != 2) {
            throw WavReadError("Number of channels is not correct. Accepted number of channels is 1 or 2.");
        }
        
        uint32_t expected_byte_rate = fmt_data.sample_rate * fmt_data.num_channels * fmt_data.bits_per_sample / 8;
        if (fmt_data.byte_rate != expected_byte_rate) {
            std::cerr << "Warning: Byte rate is not correct. Expected " << expected_byte_rate << ", got " << fmt_data.byte_rate << "\n";
        }
        
        uint16_t expected_block_align = fmt_data.num_channels * fmt_data.bits_per_sample / 8;
        if (fmt_data.block_align != expected_block_align) {
            std::cerr << "Warning: Block align is not correct. Expected " << expected_block_align << ", got " << fmt_data.block_align << "\n";
        }
    }

    RiffHeader readRiffHeader(std::ifstream& ifs) const {
        RiffHeader riff_buffer;
        ifs.read(reinterpret_cast<char*>(&riff_buffer), sizeof(RiffHeader));
        if (!ifs) throw WavReadError("Failed to read RIFF header.");
        
        verifyRiffHeader(riff_buffer);
        return riff_buffer;
    }

    FMT readFmtChunk(std::ifstream& ifs) {
        ChunkHeader chunk_header;
        if (!findChunk(ifs, "fmt ", chunk_header)) {
            throw WavReadError("Failed to find 'fmt ' format chunk.");
        }

        FMT fmt_buffer;
        ifs.read(reinterpret_cast<char*>(&fmt_buffer), sizeof(FMT));
        if (!ifs) throw WavReadError("Failed to read FMT subchunk.");

        printFmtData(fmt_buffer);
        verifyFmtData(fmt_buffer);

        // A format chunk might literally be larger than 16 bytes (e.g., extensible params).
        // If so, we need to skip the rest of it before looking for the data chunk
        if (chunk_header.size > sizeof(FMT)) {
            ifs.seekg(chunk_header.size - sizeof(FMT), std::ios::cur);
        }
        
        return fmt_buffer;
    }

    std::vector<char> readDataChunk(std::ifstream& ifs) {
        ChunkHeader chunk_header;
        if (!findChunk(ifs, "data", chunk_header)) {
            throw WavReadError("Failed to find 'data' chunk.");
        }

        std::vector<char> raw(chunk_header.size);
        ifs.read(raw.data(), chunk_header.size);
        if (!ifs) throw WavReadError("Failed to read raw audio data.");
        
        return raw;
    }

    std::vector<float> convertPcmToFloat(const std::vector<char>& raw, size_t bits_per_sample) const {
        std::vector<float> out;
        size_t count = raw.size() / (bits_per_sample / 8);
        out.resize(count);

        if (bits_per_sample == 8) {
            const uint8_t* samples = reinterpret_cast<const uint8_t*>(raw.data());
            for (size_t i = 0; i < count; ++i) {
                out[i] = (samples[i] - WavFormat::SCALE_8BIT) / WavFormat::SCALE_8BIT; // 8-bit WAV is unsigned
            }
        } else if (bits_per_sample == 16) {
            const int16_t* samples = reinterpret_cast<const int16_t*>(raw.data());
            for (size_t i = 0; i < count; ++i) {
                out[i] = samples[i] / WavFormat::SCALE_16BIT;
            }
        } else if (bits_per_sample == 24) {
            const uint8_t* samples = reinterpret_cast<const uint8_t*>(raw.data());
            for (size_t i = 0; i < count; ++i) {
                // Extract 3 bytes as little-endian signed 24-bit
                int32_t val = (samples[i * 3]) | (samples[i * 3 + 1] << 8) | (samples[i * 3 + 2] << 16);
                if (val & 0x00800000) val |= 0xFF000000; // Sign extend
                out[i] = val / WavFormat::SCALE_24BIT;
            }
        } else if (bits_per_sample == 32) {
            const int32_t* samples = reinterpret_cast<const int32_t*>(raw.data());
            for (size_t i = 0; i < count; ++i) {
                out[i] = samples[i] / WavFormat::SCALE_32BIT;
            }
        } else {
            throw WavReadError("Unsupported PCM bit depth: " + std::to_string(bits_per_sample));
        }
        return out;
    }

    std::vector<float> convertIeeeFloatToFloat(const std::vector<char>& raw, size_t bits_per_sample) const {
        std::vector<float> out;
        size_t count = raw.size() / (bits_per_sample / 8);
        out.resize(count);

        if (bits_per_sample == 32) {
            const float* samples = reinterpret_cast<const float*>(raw.data());
            for (size_t i = 0; i < count; ++i) {
                out[i] = samples[i];
            }
        } else if (bits_per_sample == 64) {
            const double* samples = reinterpret_cast<const double*>(raw.data());
            for (size_t i = 0; i < count; ++i) {
                out[i] = static_cast<float>(samples[i]);
            }
        } else {
            throw WavReadError("Unsupported IEEE Float bit depth: " + std::to_string(bits_per_sample));
        }
        return out;
    }

    std::vector<float> convertRawToFloat(const std::vector<char>& raw, const FMT& fmt_buffer) const {
        size_t bytes_per_sample = fmt_buffer.bits_per_sample / 8;
        if (bytes_per_sample == 0) throw WavReadError("Invalid bits_per_sample: 0");

        if (fmt_buffer.audio_format == WavFormat::PCM) {
            return convertPcmToFloat(raw, fmt_buffer.bits_per_sample);
        } else if (fmt_buffer.audio_format == WavFormat::IEEE_FLOAT) {
            return convertIeeeFloatToFloat(raw, fmt_buffer.bits_per_sample);
        } else {
            throw WavReadError("Unsupported audio format: " + std::to_string(fmt_buffer.audio_format));
        }
    }

public:
    AudioData read(const std::string& filepath) override {
        std::ifstream ifs(filepath, std::ios::binary);
        if (!ifs.is_open()) throw WavReadError("Couldn't open input file: " + filepath);

        RiffHeader riff_buffer = readRiffHeader(ifs);
        FMT fmt_buffer = readFmtChunk(ifs);
        std::vector<char> raw_data = readDataChunk(ifs);
        std::vector<float> audio_samples = convertRawToFloat(raw_data, fmt_buffer);

        return AudioData{audio_samples, fmt_buffer.sample_rate, fmt_buffer.num_channels, fmt_buffer.audio_format};
    }
};
