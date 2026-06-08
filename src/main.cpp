#include "AudioPipeline.h"

#include "AudioReaderWav.h"
#include "AudioWriterWav.h"

#include "GainEffect.h"
#include "DelayEffect.h"

int main(int argc, char* argv[]) {

    std::string inputFile = "one-note.wav";
    std::string outputFile = "output1.wav";

    if (argc > 1 && argc == 3) {
        inputFile = argv[1];
        outputFile = argv[2];
    }

    std::cout << "Input: '" << inputFile << "'.\n";
    std::cout << "Output: '" << outputFile << "'.\n";

    AudioReaderWav reader;
    AudioWriterWav writer;
    AudioPipeline pipeline;
    
    pipeline.addEffect(std::make_unique<GainEffect>(100.f)); 
    pipeline.addEffect(std::make_unique<DelayEffect>(500.0f, .3f));

    std::cout << "Starting processing pipeline...\n";
    try {
        pipeline.processFile(inputFile, outputFile, reader, writer);
    } catch (const WavReadError &e) {
        std::cerr << "WAV Error: " << e.what() << "\n";
        return 1;
    } catch (const std::exception &e) {
        std::cerr << "Standard Error: " << e.what() << "\n";
        return 1;
    }
    std::cout << "Processing successful.\n" << std::flush;
    return 0;
} 
