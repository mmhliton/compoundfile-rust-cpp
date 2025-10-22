#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <chrono>

#include "../rust-cfb/src/lib.h"

std::string formatSize(size_t size) {
    const char* units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
    double value = static_cast<double>(size);
    int idx = 0;
    while (value >= 1024.0 && idx < 4) { 
        value /= 1024.0; 
        ++idx; 
    }
    std::ostringstream oss; 
    oss << std::fixed << std::setprecision((idx==0)?0:2) << value << ' ' << units[idx];
    return oss.str();
}

std::vector<std::byte> generateRandomData(size_t size, std::mt19937& gen) {
    std::vector<std::byte> data(size);
    std::uniform_int_distribution<int> dis(0, 255);
    
    for (size_t i = 0; i < size; ++i) {
        data[i] = static_cast<std::byte>(dis(gen));
    }
    
    return data;
}

std::string hex_preview(const std::vector<std::byte>& data, size_t max_bytes = 8) {
    size_t len = std::min(max_bytes, data.size());
    std::ostringstream oss;
    for (size_t i = 0; i < len; ++i) {
        if (i) oss << ' ';
        oss << std::hex << std::setw(2) << std::setfill('0') 
            << static_cast<int>(static_cast<unsigned char>(data[i]));
    }
    return oss.str();
}

int main(int argc, char* argv[]) {
    std::string filename = "test.cfb";
    
    if (argc > 1) {
        filename = argv[1];
    }
    
    if (!std::filesystem::exists(filename)) {
        std::cerr << "Error: File does not exist: " << filename << std::endl;
        std::cerr << "Usage: " << argv[0] << " <compound_file>" << std::endl;
        return 1;
    }
    
    try {
        std::cout << "Loading compound file for modification: " << filename << std::endl;
        
        // Note: This demonstrates the concept, but actual modification would require
        // a read-write adapter and proper stream modification API
        
        FileStreamAdapter fileAdapter(filename);
        auto cf = CompoundFile<FileStreamAdapter>::open(std::move(fileAdapter));
        
        std::cout << "File loaded successfully!" << std::endl;
        std::cout << std::endl;
        
        // Collect all stream paths
        std::vector<std::string> streamPaths;
        auto entries = cf.walk();
        
        while (auto entry = entries.next()) {
            if (entry->is_stream()) {
                streamPaths.push_back(entry->get_path().generic_string());
            }
        }
        
        if (streamPaths.empty()) {
            std::cout << "No streams found in the file!" << std::endl;
            return 1;
        }
        
        std::cout << "Found " << streamPaths.size() << " streams" << std::endl;
        
        // Random number generation
        std::random_device rd;
        std::mt19937 gen(rd());
        
        // Randomly select 2-3 streams to modify
        std::uniform_int_distribution<> streamCountDis(2, 3);
        int streamsToModify = streamCountDis(gen);
        streamsToModify = std::min(streamsToModify, static_cast<int>(streamPaths.size()));
        
        std::shuffle(streamPaths.begin(), streamPaths.end(), gen);
        
        std::cout << "Would modify " << streamsToModify << " streams:" << std::endl;
        std::cout << std::endl;
        
        for (int i = 0; i < streamsToModify; ++i) {
            const std::string& streamPath = streamPaths[i];
            
            std::cout << "Stream " << (i + 1) << "/" << streamsToModify << ": " << streamPath << std::endl;
            
            try {
                // Find the entry again to get stream ID
                auto entries2 = cf.walk();
                std::optional<uint32_t> streamId;
                
                while (auto entry = entries2.next()) {
                    if (entry->is_stream() && entry->get_path().generic_string() == streamPath) {
                        streamId = entry->get_stream_id();
                        break;
                    }
                }
                
                if (!streamId) {
                    std::cout << "  Error: Could not find stream ID" << std::endl;
                    continue;
                }
                
                auto stream = cf.open_stream_with_id(*streamId);
                size_t originalSize = stream.len();
                
                std::cout << "  Original size: " << formatSize(originalSize) << std::endl;
                
                // Read original data
                std::vector<std::byte> originalData(originalSize);
                if (originalSize > 0) {
                    read_exact(stream, std::span(originalData));
                    std::cout << "  Original data sample: " << hex_preview(originalData) << std::endl;
                }
                
                // Decide on modification type
                std::uniform_int_distribution<> modTypeDis(0, 3);
                int modType = modTypeDis(gen);
                
                std::vector<std::byte> newData;
                std::string modDescription;
                
                switch (modType) {
                    case 0: {
                        // Resize smaller
                        size_t newSize = originalSize / 2;
                        if (newSize == 0) newSize = 1;
                        newData = generateRandomData(newSize, gen);
                        modDescription = "Resized smaller to " + formatSize(newSize);
                        break;
                    }
                    case 1: {
                        // Resize larger
                        size_t newSize = originalSize * 2;
                        if (newSize == 0) newSize = 16; // minimum size
                        newData = generateRandomData(newSize, gen);
                        modDescription = "Resized larger to " + formatSize(newSize);
                        break;
                    }
                    case 2: {
                        // Keep same size but change content
                        newData = generateRandomData(originalSize, gen);
                        modDescription = "Content changed, same size " + formatSize(originalSize);
                        break;
                    }
                    case 3: {
                        // Partial modification - change middle portion
                        newData = originalData; // Start with original data
                        size_t startPos = originalSize / 4;
                        size_t endPos = 3 * originalSize / 4;
                        
                        for (size_t j = startPos; j < endPos && j < originalSize; ++j) {
                            newData[j] = static_cast<std::byte>(gen() % 256);
                        }
                        modDescription = "Partially modified middle section";
                        break;
                    }
                }
                
                std::cout << "  Modification: " << modDescription << std::endl;
                std::cout << "  New size: " << formatSize(newData.size()) << std::endl;
                std::cout << "  New data sample: " << hex_preview(newData) << std::endl;
                
                // Note: Actual modification would require a writable stream
                std::cout << "  Note: Actual stream modification requires a read-write adapter" << std::endl;
                /*
                // This is what the modification would look like:
                auto writeStream = cf.open_stream_for_write(streamPath);
                writeStream.set_len(newData.size());
                writeStream.write_all(newData);
                */
                
                std::cout << std::endl;
                
            } catch (const std::exception& e) {
                std::cout << "  Error processing stream: " << e.what() << std::endl;
                std::cout << std::endl;
            }
        }
        
        std::cout << "=== MODIFICATION SUMMARY ===" << std::endl;
        std::cout << "Original file: " << filename << std::endl;
        std::cout << "Streams analyzed for modification: " << streamsToModify << std::endl;
        std::cout << "Total streams in file: " << streamPaths.size() << std::endl;
        std::cout << std::endl;
        std::cout << "Note: This program demonstrates modification logic but does not" << std::endl;
        std::cout << "actually modify the file. To implement actual modification:" << std::endl;
        std::cout << "1. Use a read-write stream adapter" << std::endl;
        std::cout << "2. Implement stream writing methods" << std::endl;
        std::cout << "3. Handle compound file structure updates" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}