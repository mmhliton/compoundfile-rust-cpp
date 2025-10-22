#include <iostream>
#include <fstream>
#include <map>
#include <chrono>
#include <iomanip>
#include <algorithm>

#include "../rust-cfb/src/lib.h"
#include "Hash.h"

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

std::string hex_preview(const std::vector<std::byte>& data, size_t max_bytes = 16) {
    size_t len = std::min(max_bytes, data.size());
    std::ostringstream oss;
    for (size_t i = 0; i < len; ++i) {
        if (i) oss << ' ';
        oss << std::hex << std::setw(2) << std::setfill('0') 
            << static_cast<int>(static_cast<unsigned char>(data[i]));
    }
    return oss.str();
}

std::string ascii_preview(const std::vector<std::byte>& data, size_t max_bytes = 32) {
    size_t len = std::min(max_bytes, data.size());
    std::string out;
    out.reserve(len);
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = static_cast<unsigned char>(data[i]);
        if (std::isprint(c)) out.push_back(static_cast<char>(c)); 
        else out.push_back('.');
    }
    return out;
}

void traverseCompoundFile(const std::filesystem::path& filePath, bool showDetails = true) {
    int streamCount = 0;
    int storageCount = 0;
    size_t totalSize = 0;
    size_t maxStreamSize = 0;
    size_t minStreamSize = SIZE_MAX;
    std::string largestStream, smallestStream;
    
    std::cout << "Loading compound file: " << filePath << std::endl;
    
    try {
        FileStreamAdapter fileAdapter(filePath);
        auto cf = CompoundFile<FileStreamAdapter>::open(std::move(fileAdapter));
        
        std::cout << "File loaded successfully!" << std::endl;
        std::cout << std::endl;
        
        auto entries = cf.walk();
        
        std::cout << "=== DIRECTORY STRUCTURE ===" << std::endl;
        
        while (auto entry = entries.next()) {
            auto pathStr = entry->get_path().generic_string();
            
            // Calculate indentation level
            size_t level = std::count(pathStr.begin(), pathStr.end(), '/');
            std::string indent(level * 2, ' ');
            
            if (entry->is_stream()) {
                auto stream = cf.open_stream_with_id(entry->get_stream_id());
                size_t streamSize = stream.len();
                
                std::cout << indent << "📄 " << pathStr << " (" << formatSize(streamSize) << ")" << std::endl;
                
                if (showDetails && streamSize > 0) {
                    // Read a sample of the stream data
                    size_t sampleSize = std::min(streamSize, static_cast<size_t>(64));
                    std::vector<std::byte> sampleData(sampleSize);
                    
                    try {
                        read_exact(stream, std::span(sampleData));
                        
                        std::cout << indent << "  Sample (hex): " << hex_preview(sampleData) << std::endl;
                        std::cout << indent << "  Sample (txt): " << ascii_preview(sampleData) << std::endl;
                    } catch (const std::exception& e) {
                        std::cout << indent << "  Error reading sample: " << e.what() << std::endl;
                    }
                }
                
                // Update statistics
                streamCount++;
                totalSize += streamSize;
                if (streamSize > maxStreamSize) {
                    maxStreamSize = streamSize;
                    largestStream = pathStr;
                }
                if (streamSize < minStreamSize) {
                    minStreamSize = streamSize;
                    smallestStream = pathStr;
                }
                
            } else if (!entry->is_root()) {
                std::cout << indent << "📁 " << pathStr << "/" << std::endl;
                storageCount++;
            }
            
            // Progress indicator for large files
            if ((streamCount + storageCount) % 1000 == 0) {
                std::cout << "Processed " << (streamCount + storageCount) << " entries..." << std::endl;
            }
        }
        
        std::cout << std::endl;
        std::cout << "=== FILE STATISTICS ===" << std::endl;
        std::cout << "Total entries: " << (streamCount + storageCount) << std::endl;
        std::cout << "Total storages: " << storageCount << std::endl;
        std::cout << "Total streams: " << streamCount << std::endl;
        std::cout << "Total data size: " << formatSize(totalSize) << std::endl;
        
        if (streamCount > 0) {
            std::cout << "Average stream size: " << formatSize(totalSize / streamCount) << std::endl;
            std::cout << "Largest stream: " << formatSize(maxStreamSize) << " (" << largestStream << ")" << std::endl;
            std::cout << "Smallest stream: " << formatSize(minStreamSize) << " (" << smallestStream << ")" << std::endl;
        }
        
        // Size distribution
        std::cout << std::endl;
        std::cout << "=== STREAM SIZE DISTRIBUTION ===" << std::endl;
        
        std::vector<std::pair<std::string, int>> sizeRanges = {
            {"0-1KB", 0}, {"1-10KB", 0}, {"10-100KB", 0}, 
            {"100KB-1MB", 0}, {"1-10MB", 0}, {"10MB+", 0}
        };
        
        // We'd need to iterate through entries again to categorize sizes
        // For now, show a placeholder
        std::cout << "Size distribution would require a second pass through entries." << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error processing file: " << e.what() << std::endl;
        throw;
    }
}

int main(int argc, char* argv[]) {
    std::string filename = "test.cfb";
    bool showDetails = true;
    
    if (argc > 1) {
        filename = argv[1];
    }
    
    if (argc > 2) {
        std::string flag = argv[2];
        std::transform(flag.begin(), flag.end(), flag.begin(), 
                      [](unsigned char c) { return std::tolower(c); });
        showDetails = (flag == "true");
    }
    
    if (!std::filesystem::exists(filename)) {
        std::cerr << "Error: File does not exist: " << filename << std::endl;
        std::cerr << "Usage: " << argv[0] << " <compound_file> [show_details=true]" << std::endl;
        return 1;
    }
    
    try {
        auto start = std::chrono::high_resolution_clock::now();
        
        traverseCompoundFile(filename, showDetails);
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        std::cout << std::endl;
        std::cout << "File traversal completed successfully!" << std::endl;
        std::cout << "Processing time: " << duration.count() << " ms" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}