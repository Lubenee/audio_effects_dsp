#include "AudioPipeline.h"

void AudioPipeline::addEffect(std::unique_ptr<AudioEffect> effect) {
    effects_.push_back(std::move(effect));
}

void AudioPipeline::processFile(const std::string& inputPath, const std::string& outputPath, AudioReader& reader, AudioWriter& writer) {
    AudioData data = reader.read(inputPath);
    for (auto& effect : effects_) effect->process(data);
    writer.write(outputPath, data);
}