#include <iostream>
#include <fstream>
#include <map>

#include "../rust-cfb/src/lib.h"

// #define CHECK_STREAM_DATA

#include "Hash.h"
// #include "MSCompoundFile.h"

template <typename Func>
static void MeasureExecutionTime(const char* message, Func&& func)
{
	using namespace std::chrono;
	auto start = high_resolution_clock::now();
	func();
	auto end = high_resolution_clock::now();

	auto duration = duration_cast<milliseconds>(end - start);
	std::cout << message << " took " << duration.count() << " ms." << std::endl;
}

static void ReadAllStreams(const std::filesystem::path& path, std::map<std::filesystem::path, Hash>& streamHashes)
{
	int streamCount{};
	int storageCount{};
	size_t totalSize{};


	// Use FileStreamAdapter for memory-efficient streaming operations
	// This allows processing large files (e.g., 1GB) with minimal memory usage (5-10MB)
	// matching the Rust original's streaming capabilities
	FileStreamAdapter fileAdapter(path);
	auto cf{ CompoundFile<FileStreamAdapter>::open(std::move(fileAdapter)) };

	// Legacy memory-based approach (loads entire file into RAM)
	// MemoryStreamAdapter fileAdapter(path);
	// auto cf{ CompoundFile<MemoryStreamAdapter>::open(std::move(fileAdapter)) };

	auto entries{ cf.walk() };

	while (auto entry = entries.next())
	{
//		std::cout << entry->get_path().generic_string() << std::endl;

		if (entry->is_stream())
		{
//			std::cout << entry->len() << std::endl;
			auto stream{ cf.open_stream_with_id(entry->get_stream_id()) };
			std::vector<std::byte> data(stream.len());
			read_exact(stream, std::span(data));

#ifdef CHECK_STREAM_DATA
			const auto hash{ CalculateHash(data) };
			streamHashes[entry->get_path()] = hash;
#endif

			totalSize += data.size();
			++streamCount;

			if (streamCount % 10000 == 0)
				std::cout << streamCount << std::endl;
		}
		else if (!entry->is_root())
		{
			++storageCount;
		}
	}

	std::wcout << L"\nTotal Storage Count: " << storageCount << std::endl;
	std::wcout << L"Total Stream Count: " << streamCount << std::endl;
	std::wcout << L"Total Size of Streams: " << totalSize << L" bytes" << std::endl;
}

int main(int argc, const char* argv[])
{
	if (argc != 2)
	{
		std::cerr << "Usage: " << argv[0] << " <path_to_compound_file>" << std::endl;
		return EXIT_FAILURE;
	}

	std::filesystem::path filePath(argv[1]);

	try
	{
		std::map<std::filesystem::path, Hash> streamHashes;
		MeasureExecutionTime("rust-cfb:", [&] { ReadAllStreams(filePath, streamHashes); });

		std::map<std::filesystem::path, Hash> msStreamHashes;
		MeasureExecutionTime("MS-cfb:", [&] { ReadAllStreamsInCompoundFile(filePath.wstring(), msStreamHashes); });

		// Compare the two maps for differences
		for (const auto& [path, hash] : streamHashes)
		{
			auto it = msStreamHashes.find(path);
			if (it == msStreamHashes.end())
			{
				std::cout << "Missing in MSCompoundFile: " << path << std::endl;
			}
			else if (hash != it->second)
			{
				std::cout << "Hash mismatch for: " << path << std::endl;
			}
		}
		for (const auto& [path, hash] : msStreamHashes)
		{
			if (streamHashes.find(path) == streamHashes.end())
			{
				std::cout << "Missing in Rust CompoundFile: " << path << std::endl;
			}
		}
	}
	catch (std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}
}

