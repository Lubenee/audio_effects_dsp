#pragma once

#include <memory>
#include <iostream>

struct ChunkHeader {
    char id[4];
    uint32_t size;
};
static_assert(sizeof(ChunkHeader) == 8, "ChunkHeader must be 8 bytes");

// http://soundfile.sapp.org/doc/WaveFormat/
// https://www.mmsp.ece.mcgill.ca/Documents/AudioFormats/WAVE/WAVE.html
//
// 4  ChunkID     Contains the letters "RIFF" in ASCII form
// 4  ChunkSize   36 + SubChunk2Size, or more precisely:
//                4 + (8 + SubChunk1Size) + (8 + SubChunk2Size)
//                This is the size of the rest of the chunk 
//                following this number.  This is the size of the 
//                entire file in bytes minus 8 bytes for the
//                two fields not included in this count:
//                ChunkID and ChunkSize.
// 4  Format      Contains the letters "WAVE"
struct RiffHeader {
    ChunkHeader header;
    char format[4];
};
static_assert(sizeof(RiffHeader) == 12, "RiffHeader must be 12 bytes.");

// The "fmt" (Format chunk marker) subchunk describes the sound data's format:
// 4 Subchunk1ID     Contains the letters "fmt "
// 4 Subchunk1Size   16 for PCM(Pulse Code Modulation).
//                   This is the size of the
//                   rest of the Subchunk which follows this number.
// 2 AudioFormat     PCM = 1 (i.e. Linear quantization)
//                   Values other than 1 indicate some 
//                   form of compression.
// 2 NumChannels     Mono = 1, Stereo = 2, etc.
// 4 SampleRate      8000, 44100, etc.
// 4 ByteRate        == SampleRate * NumChannels * BitsPerSample/8
// 2 BlockAlign      == NumChannels * BitsPerSample/8
//                   The number of bytes for one sample including
//                   all channels. I wonder what happens when
//                   this number isn't an integer?
// 2 BitsPerSample   8 bits = 8, 16 bits = 16, etc.
// 2 ExtraParamSize  if PCM, then doesn't exist
// X ExtraParams     space for extra parameters

struct FMT {
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
};
static_assert(sizeof(FMT) == 16, "FMT must be 16 bytes.");

namespace WavFormat {
    constexpr uint16_t PCM = 1;
    constexpr uint16_t IEEE_FLOAT = 3;

    // Normalization scales for PCM bit depths
    constexpr float SCALE_8BIT  = 128.0f;
    constexpr float SCALE_16BIT = 32768.0f;
    constexpr float SCALE_24BIT = 8388608.0f;
    constexpr float SCALE_32BIT = 2147483648.0f;
}

// Debug Helpers

inline void printChunkHeader(ChunkHeader ch)
{
    std::cout << "Chunk: '";
    for (int i = 0; i < 4; ++i)
        std::cout << ch.id[i];
    std::cout << "', Size: " << ch.size << " bytes."; 
    std::cout << std::endl;
}

inline void printFmtData(FMT fmt)
{
    std::cout << "===== FMT Chunk =====\n";
    std::cout << "Audio Format   : " << fmt.audio_format;
    if (fmt.audio_format == 1)
        std::cout << " (PCM)";
    std::cout << '\n';

    std::cout << "Channels       : " << fmt.num_channels;
    if (fmt.num_channels == 1)
        std::cout << " (Mono)";
    else if (fmt.num_channels == 2)
        std::cout << " (Stereo)";
    std::cout << '\n';

    std::cout << "Sample Rate    : " << fmt.sample_rate << " Hz\n";
    std::cout << "Block Align    : " << fmt.block_align << " bytes\n";
    std::cout << "Bits/Sample    : " << fmt.bits_per_sample << " bits\n";
    std::cout << "Byte Rate      : " << fmt.byte_rate << " bytes/sec\n";

    uint32_t expected_byte_rate = fmt.sample_rate * fmt.num_channels * fmt.bits_per_sample / 8;
    std::cout << "Expected ByteR : " << expected_byte_rate
              << (expected_byte_rate == fmt.byte_rate ? " (OK)" : " (MISMATCH)")
              << '\n';
    std::cout << "======================\n";
}