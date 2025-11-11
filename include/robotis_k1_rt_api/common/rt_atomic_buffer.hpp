#pragma once

#include <atomic>
#include <utility> // for std::move

namespace humanoid_rt_api {
namespace common {

/**
 * @brief A Real-Time (RT) safe, lock-free, single-value buffer.
 *
 * This buffer is designed for "Single-Writer, Multi-Reader" (SWMR) scenarios.
 * The RT thread (Reader) will never be locked or wait.
 * The non-RT thread (Writer) writes the data.
 *
 * (Design: A double buffer using an atomic index)
 */
template <typename T>
class RtAtomicBuffer {
public:
    RtAtomicBuffer() : write_index_(0) {}

    /**
     * @brief Called from a non-RT thread to write new data.
     * @param data The new data to be written (copied or moved).
     */
    void write(T data) {
        // Get the index that the Reader is currently reading from.
        int current_idx = write_index_.load(std::memory_order_relaxed);
        
        // Write data to the *other* buffer (the one not being read).
        buffers_[1 - current_idx] = std::move(data);

        // Atomically swap the index so the Reader will read the
        // new buffer we just wrote.
        write_index_.store(1 - current_idx, std::memory_order_release);
    }

    /**
     * @brief Called from the RT thread to read the latest data. (Never blocks)
     * @return A copy of the latest data.
     */
    T read() const {
        // Atomically get the index of the currently valid (latest) buffer.
        int current_idx = write_index_.load(std::memory_order_acquire);
        
        // Copy and return the data from that buffer.
        return buffers_[current_idx];
    }

private:
    T buffers_[2]; // Double buffer for data
    // Index indicating which buffer is the latest (for the reader)
    std::atomic<int> write_index_; 
};

}  // namespace common
}  // namespace humanoid_rt_api