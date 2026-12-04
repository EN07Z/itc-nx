#pragma once

#include <cstdint>

namespace renut::gpu {

struct HostSurface;

// Single-pass FXAA 3.11 on the opaque 8-bit 1280x720 composite target before 2D UI/HUD draws.
// Requires State().mutex.
bool FxaaTargetMatches(uint64_t ps_hash, uint32_t blend0, const HostSurface *color0);
bool FxaaAfterOpaquePs(uint64_t ps_hash, uint32_t blend0, const HostSurface *color0);
bool FxaaRunLocked(HostSurface *surface);

}  // namespace renut::gpu
