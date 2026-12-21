#include "rty/core/gpu.h"
#include <windows.h>
#include <dxgi1_4.h>
#include "rty/core/utf8.h"

namespace rty {

std::optional<Gpu> gpu_info() {
    IDXGIFactory1* factory = nullptr;
    if (FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory)))) return std::nullopt;
    std::optional<Gpu> best;
    IDXGIAdapter1* adapter = nullptr;
    for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        DXGI_ADAPTER_DESC1 d;
        if (SUCCEEDED(adapter->GetDesc1(&d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
            (!best || d.DedicatedVideoMemory > best->total_bytes)) {
            Gpu g{narrow(d.Description), d.DedicatedVideoMemory, d.DedicatedVideoMemory};
            IDXGIAdapter3* a3 = nullptr;
            if (SUCCEEDED(adapter->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&a3)))) {
                DXGI_QUERY_VIDEO_MEMORY_INFO m;
                if (SUCCEEDED(a3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &m))) {
                    g.free_bytes = m.Budget > m.CurrentUsage ? m.Budget - m.CurrentUsage : 0;
                    g.used_bytes = m.CurrentUsage;
                }
                a3->Release();
            }
            best = g;
        }
        adapter->Release();
    }
    factory->Release();
    return best;
}

}  // namespace rty
