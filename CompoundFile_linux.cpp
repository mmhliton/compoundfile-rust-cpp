#include <iostream>
#include <fstream>
#include <map>
#include <chrono>
#include <iomanip>

#include "../rust-cfb/src/lib.h"

// #define CHECK_STREAM_DATA

#include "Hash.h" // Hash currently uses either OpenSSL or a lightweight fallback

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

static std::string hex_preview(const std::vector<std::byte>& data, size_t max_bytes = 64, size_t hex_groups = 16)
{
	size_t len = std::min(max_bytes, data.size());
	std::ostringstream oss;
	for (size_t i = 0; i < len && i < hex_groups; ++i)
	{
		if (i) oss << ' ';
		oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(data[i]);
	}
	return oss.str();
}

static std::string ascii_preview(const std::vector<std::byte>& data, size_t max_bytes = 64)
{
	size_t len = std::min(max_bytes, data.size());
	std::string out;
	out.reserve(len);
	for (size_t i = 0; i < len; ++i)
	{
		unsigned char c = static_cast<unsigned char>(data[i]);
		if (std::isprint(c)) out.push_back(static_cast<char>(c)); else out.push_back('.');
	}
	return out;
}

static void ReadAllStreams(const std::filesystem::path& path, std::map<std::filesystem::path, Hash>& streamHashes, bool print_streams)
{
	int streamCount{};
	int storageCount{};
	size_t totalSize{};

	std::cout << "Opening compound file: " << path << std::endl;

	try {
		MemoryStreamAdapter fileAdapter(path);
		auto cf{ CompoundFile<MemoryStreamAdapter>::open(std::move(fileAdapter)) };

		auto entries{ cf.walk() };

		while (auto entry = entries.next())
		{
			auto path_str = entry->get_path().generic_string();
			std::cout << "Processing: " << path_str << std::endl;

			if (entry->is_stream())
			{
				auto stream{ cf.open_stream_with_id(entry->get_stream_id()) };
				std::vector<std::byte> data(stream.len());
				read_exact(stream, std::span(data));

	#ifdef CHECK_STREAM_DATA
			// Hashing disabled in this build configuration (no OpenSSL headers). Placeholder call retained.
			const auto hash{ CalculateHash(data) }; // Will use fallback if OpenSSL unavailable
			streamHashes[entry->get_path()] = hash;
	#endif

				totalSize += data.size();
				++streamCount;

				if (print_streams)
				{
					std::cout << "  Stream size: " << data.size() << " bytes" << std::endl;
					std::cout << "    hex: " << hex_preview(data) << std::endl;
					std::cout << "    txt: " << ascii_preview(data) << std::endl;
				}

				if (streamCount % 1000 == 0)
					std::cout << "Processed " << streamCount << " streams..." << std::endl;
			}
			else if (!entry->is_root())
			{
				++storageCount;
				std::cout << "  Storage (directory)" << std::endl;
			}
		}

		std::cout << "\nC++ Traversal Results (using Rust core library):" << std::endl;
		std::cout << "Total Storage Count: " << storageCount << std::endl;
		std::cout << "Total Stream Count: " << streamCount << std::endl;
		// Human-readable formatting (IEC units: KiB, MiB, GiB)
		auto human_readable = [](size_t bytes) {
			const char* units[] = {"B", "KiB", "MiB", "GiB", "TiB"};
			double value = static_cast<double>(bytes);
			int idx = 0;
			while (value >= 1024.0 && idx < 4) { value /= 1024.0; ++idx; }
			std::ostringstream oss; oss << std::fixed << std::setprecision((idx==0)?0:2) << value << ' ' << units[idx];
			return oss.str();
		};
		std::cout << "Total Size of Streams: " << totalSize << " bytes (" << human_readable(totalSize) << ")" << std::endl;
	}
	catch (const std::exception& e) {
		std::cerr << "Error processing file: " << e.what() << std::endl;
		throw;
	}
}

int main(int argc, const char* argv[])
{
	if (argc < 2)
	{
		std::cerr << "Usage: " << argv[0] << " <path_to_compound_file> [print-streams=true|false]" << std::endl;
		return EXIT_FAILURE;
	}

	std::filesystem::path filePath(argv[1]);
	bool print_streams = true;
	if (argc >= 3)
	{
		std::string flag = argv[2];
		std::transform(flag.begin(), flag.end(), flag.begin(), [](unsigned char c){ return std::tolower(c); });
		print_streams = (flag == "true");
	}

	if (!std::filesystem::exists(filePath)) {
		std::cerr << "Error: File does not exist: " << filePath << std::endl;
		return EXIT_FAILURE;
	}

	try
	{
		std::map<std::filesystem::path, Hash> streamHashes;
		MeasureExecutionTime("C++ traversal processing", [&] { ReadAllStreams(filePath, streamHashes, print_streams); });

		std::cout << "\nProcessing completed successfully!" << std::endl;
		
		#ifdef CHECK_STREAM_DATA
		std::cout << "Generated " << streamHashes.size() << " file hashes for verification." << std::endl;
		#endif
	}
	catch (std::exception& e)
	{
		std::cerr << "Fatal error: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}