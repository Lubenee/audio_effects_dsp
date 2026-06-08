#pragma once
#include <string>
#include "AudioData.h"

// AudioReaderWav   -> parse header + read raw samples
//  AudioReaderMp3   -> decode frames via codec
// Todo: Other  formats
class AudioReader {
public:
    virtual ~AudioReader() = default;
    
    // Reads an audio file from disk and parses it into AudioData
    virtual AudioData read(const std::string& filepath) = 0;
};
