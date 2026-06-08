#pragma once
#include <string>
#include "AudioData.h"

// Interface for file writing implementations
class AudioWriter {
public:
    virtual ~AudioWriter() = default;
    
    virtual void write(const std::string& filepath, const AudioData& data) = 0;
};
