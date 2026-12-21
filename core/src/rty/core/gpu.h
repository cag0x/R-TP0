#pragma once
/// @file
/// The graphics card: its name and memory, for comparing with what a speech model needs.
#include <cstdint>
#include <optional>
#include <string>

namespace rty {

/// @addtogroup core_system
/// @{

/// A graphics card and its memory.
struct Gpu {
    std::string name;         ///< as Windows names it, e.g. "NVIDIA GeForce RTX 4060"
    uint64_t total_bytes;     ///< its own (dedicated) memory
    uint64_t free_bytes;      ///< what this process may still use: Windows' video-memory budget minus its use
    uint64_t used_bytes = 0;  ///< what this process uses now
};

/// The graphics card with the most memory of its own, through DXGI. Software adapters don't count.
/// @return The card, or nothing if there is none.
std::optional<Gpu> gpu_info();

/// @}

}  // namespace rty
