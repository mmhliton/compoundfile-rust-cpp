// Simple write/flush/reopen smoke test for CompoundFile C++ port.
// Builds an in-memory compound file, creates a storage and a stream,
// writes some bytes, flushes, re-opens and validates presence.

#include <iostream>
#include <vector>
#include <span>
#include <cstdint>
#include <filesystem>
#include <cassert>

#include "../../rust-cfb/src/lib.h"

// In-memory read/write/seek adapter implementing the expected concepts.
class InMemoryRWAdapter {
public:
    InMemoryRWAdapter() = default;
    explicit InMemoryRWAdapter(std::vector<std::byte> data) : data_(std::move(data)) {}

    // Read
    std::size_t read(std::span<std::byte> buf) {
        if (pos_ >= data_.size()) return 0;
        size_t avail = data_.size() - pos_;
        size_t n = std::min(avail, buf.size());
        if (n) std::memcpy(buf.data(), data_.data() + pos_, n);
        pos_ += n;
        return n;
    }

    // Write (auto-extends vector)
    std::size_t write(std::span<const std::byte> buf) {
        if (pos_ > data_.size()) data_.resize(pos_);
        if (pos_ + buf.size() > data_.size()) data_.resize(pos_ + buf.size());
        std::memcpy(data_.data() + pos_, buf.data(), buf.size());
        pos_ += buf.size();
        return buf.size();
    }

    // Overload for header/dir writes using raw pointer & size
    std::size_t write(const char* ptr, std::size_t n) {
        std::span<const std::byte> span{ reinterpret_cast<const std::byte*>(ptr), n };
        return write(span);
    }

    // Seek relative / absolute
    std::uint64_t seek(std::int64_t offset, SeekFrom dir) {
        int64_t base = 0;
        switch (dir) {
            case SeekFrom::Start: base = 0; break;
            case SeekFrom::End: base = static_cast<int64_t>(data_.size()); break;
            case SeekFrom::Current: base = static_cast<int64_t>(pos_); break;
        }
        int64_t np = base + offset;
        if (np < 0) throw std::runtime_error("seek before start");
        pos_ = static_cast<size_t>(np);
        return pos_;
    }
    std::uint64_t seek(std::uint64_t pos) { pos_ = static_cast<size_t>(pos); return pos_; }

    void flush() { /* nothing needed for memory */ }

    const std::vector<std::byte>& data() const { return data_; }
    std::vector<std::byte>& data() { return data_; }

private:
    std::vector<std::byte> data_{}; // sector 0 (header) will be written at flush
    size_t pos_ = 0;
};

int main() {
    try {
        // Create empty underlying buffer sized at least one header.
        InMemoryRWAdapter adapter; // starts empty; CompoundFile::create should handle sizing
        auto cf = CompoundFile<InMemoryRWAdapter>::create(std::move(adapter));

        // Create storage and stream; write data.
        cf.create_storage_all("/Foo");
    auto stream = cf.create_stream("/Foo/Bar");
    // Write >= MINI_STREAM_CUTOFF bytes so we use regular-sector path (mini-stream support not implemented yet).
    std::vector<std::byte> big(5000, std::byte{0x41}); // 'A'
    stream.write(std::span<const std::byte>(big.data(), big.size()));
        stream.flush(); // ensure data persisted to structures
        cf.flush();

        // Move out inner adapter and reopen.
        InMemoryRWAdapter reopened_inner = cf.into_inner();
        // Reset position for reading header
        reopened_inner.seek(0, SeekFrom::Start);
        auto cf2 = CompoundFile<InMemoryRWAdapter>::open(std::move(reopened_inner));

        // Validate presence via iteration.
        size_t storage_count = 0; size_t stream_count = 0; size_t total_entries = 0;
        auto it = cf2.walk();
        while (auto e = it.next()) {
            ++total_entries;
            if (e->is_stream()) ++stream_count; else if (!e->is_root()) ++storage_count;
        }
        if (storage_count == 0 || stream_count == 0) {
            std::cerr << "Test failed: expected at least 1 storage and 1 stream (got storage="
                      << storage_count << " stream=" << stream_count << ")\n";
            return 1;
        }
        std::cout << "Write/reopen test passed (storages=" << storage_count
                  << ", streams=" << stream_count << ", entries=" << total_entries << ")\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Exception: " << ex.what() << "\n";
        return 2;
    }
}
