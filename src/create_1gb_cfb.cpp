#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <iomanip>
#include <random>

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

int main() {
    try {
        std::cout << "Creating 1GB compound file with nested structure..." << std::endl;
        
        const std::string outputPath = "large_1gb_mscompoundfile.cfb";
        
        // Create a file stream adapter
        std::ofstream outFile(outputPath, std::ios::binary);
        if (!outFile.is_open()) {
            std::cerr << "Failed to create output file: " << outputPath << std::endl;
            return 1;
        }
        
        // For demonstration, we'll create a compound file in memory first
        // Note: The actual creation would need proper implementation of the CompoundFile create method
        std::cout << "Note: This is a demonstration of the CompoundFile API structure." << std::endl;
        std::cout << "The actual 1GB file creation would require:" << std::endl;
        std::cout << "1. Implementing a proper file stream adapter" << std::endl;
        std::cout << "2. Using CompoundFile<Adapter>::create() method" << std::endl;
        std::cout << "3. Creating storages and streams using the API" << std::endl;
        std::cout << std::endl;
        
        // Constants for 1GB target
        const size_t targetSize = 1024 * 1024 * 1024; // 1GB
        const size_t chunkSize = 64 * 1024; // 64KB chunks
        const size_t chunksNeeded = targetSize / chunkSize;
        
        std::cout << "Target size: " << formatSize(targetSize) << std::endl;
        std::cout << "Chunk size: " << formatSize(chunkSize) << std::endl;
        std::cout << "Chunks needed: " << chunksNeeded << std::endl;
        std::cout << std::endl;
        
        // Demonstrate the structure we would create
        std::vector<std::string> departments = {
            "Engineering", "Marketing", "Sales", "HR", "Finance", 
            "Research", "Operations", "Support", "Legal", "IT"
        };
        
        std::vector<std::string> subdirs = {
            "Documents", "Reports", "Data", "Archives", "Projects",
            "Presentations", "Spreadsheets", "Images", "Backup", "Templates"
        };
        
        std::cout << "Planned structure:" << std::endl;
        size_t streamCount = 0;
        size_t storageCount = 0;
        
        for (const auto& dept : departments) {
            std::cout << "📁 " << dept << "/" << std::endl;
            storageCount++;
            
            for (const auto& subdir : subdirs) {
                std::cout << "  📁 " << subdir << "/" << std::endl;
                storageCount++;
                
                // Calculate streams per subdir to reach target
                size_t streamsPerSubdir = chunksNeeded / (departments.size() * subdirs.size());
                if (streamsPerSubdir == 0) streamsPerSubdir = 1;
                
                for (size_t i = 0; i < std::min(streamsPerSubdir, static_cast<size_t>(5)); ++i) {
                    std::string streamName = "data_file_" + std::to_string(i) + ".bin";
                    std::cout << "    📄 " << streamName << " (" << formatSize(chunkSize) << ")" << std::endl;
                    streamCount++;
                }
                
                if (streamsPerSubdir > 5) {
                    std::cout << "    ... and " << (streamsPerSubdir - 5) << " more files" << std::endl;
                    streamCount += (streamsPerSubdir - 5);
                }
            }
        }
        
        std::cout << std::endl;
        std::cout << "Total planned storages: " << storageCount << std::endl;
        std::cout << "Total planned streams: " << streamCount << std::endl;
        std::cout << "Estimated total size: " << formatSize(streamCount * chunkSize) << std::endl;
        std::cout << std::endl;
        
        // For a working implementation, the code would look like this:
        /*
        FileStreamAdapter fileAdapter(outputPath);
        auto cf = CompoundFile<FileStreamAdapter>::create(std::move(fileAdapter));
        
        for (const auto& dept : departments) {
            cf.create_storage(dept);
            
            for (const auto& subdir : subdirs) {
                std::string subPath = dept + "/" + subdir;
                cf.create_storage_all(subPath);
                
                for (size_t i = 0; i < streamsPerSubdir; ++i) {
                    std::string streamName = "data_file_" + std::to_string(i) + ".bin";
                    std::string streamPath = subPath + "/" + streamName;
                    
                    auto stream = cf.create_stream(streamPath);
                    
                    // Generate and write data
                    std::vector<std::byte> chunkData(chunkSize);
                    // Fill with pattern data...
                    stream.write(chunkData);
                }
            }
        }
        */
        
        std::cout << "Compound file structure demonstration completed!" << std::endl;
        std::cout << "To create an actual 1GB file, implement the FileStreamAdapter" << std::endl;
        std::cout << "and use the CompoundFile API as shown in the commented code." << std::endl;
        
        // Create a minimal file for demonstration
        outFile << "CFB Demo File - Structure planned but not implemented\n";
        outFile.close();
        
        std::cout << "Demo file created: " << outputPath << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}