#pragma once
#include <vector>
#include <memory>
#include "AudioEffect.h"
#include "FileHandlers/AudioReader.h"
#include "FileHandlers/AudioWriter.h"

// Pipeline Pattern (Chain of rules/handlers): Handles loading, applying effect chain, and saving audio.
class AudioPipeline {
public:
    void addEffect(std::unique_ptr<AudioEffect> effect);

    void processFile(const std::string& inputPath, 
                     const std::string& outputPath,
                     AudioReader& reader,
                     AudioWriter& writer);

private:
    std::vector<std::unique_ptr<AudioEffect>> effects_;
};
