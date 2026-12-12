#include "rty/plugins/catalog.h"
#include <filesystem>

namespace rty::plugins {

std::vector<CatalogModel> model_catalog(const Loader& plugins, const std::vector<std::wstring>& dirs) {
    std::vector<CatalogModel> out;
    for (auto& p : plugins.plugins()) {
        if (!p.info || p.info->kind != Kind::Engine) continue;
        for (size_t i = 0; i < p.info->model_count; ++i) {
            const auto& m = p.info->models[i];
            std::string url = m.url;
            std::wstring file = widen(url.substr(url.rfind('/') + 1));
            CatalogModel c{p.name, &m, {}};
            for (auto& dir : dirs) {
                std::error_code ec;
                if (std::filesystem::is_regular_file(dir + L"\\" + file, ec)) {
                    c.path = dir + L"\\" + file;
                    break;
                }
            }
            out.push_back(std::move(c));
        }
    }
    return out;
}

}  // namespace rty::plugins
