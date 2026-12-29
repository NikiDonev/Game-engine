#pragma once
#include <filesystem>
#include <memory>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <vector>

#include "Debug/Logging.h"
#include "Renderer/Texture.h"

template <typename T>
using Ref = std::shared_ptr<T>;

class ResourceManager {
   public:
    ResourceManager() {}

    template <typename T, typename... Args>
    Ref<T> Load(const std::string& path, Args&&... args) {
        std::string key = CreateKey(path, args...);
        auto& cache = Cache<T>::s_Map;

        auto it = cache.find(key);
        if (it != cache.end()) {
            if (auto ref = it->second.lock()) return ref;
        }

        Ref<T> ref = std::make_shared<T>(path, std::forward<Args>(args)...);
        m_WatchedAssets.push_back(ref);
        for (const std::string& p : ref->GetPath()) {
            std::error_code ec;
            auto t = std::filesystem::last_write_time(p, ec);
            if (!ec) m_LastWrites[p] = t;
        }
        cache[key] = std::weak_ptr<T>(ref);
        return ref;
    }

    void Update() {
        for (auto& asset : m_WatchedAssets) {
            auto paths = asset->GetPath();
            if (paths.empty()) continue;
            bool changed = false;
            std::vector<std::pair<std::string, std::filesystem::file_time_type>>
                fresh;
            for (const std::string& p : paths) {
                std::error_code ec;
                auto t = std::filesystem::last_write_time(p, ec);
                if (ec) continue;
                auto it = m_LastWrites.find(p);
                if (it == m_LastWrites.end() || it->second != t) changed = true;
                fresh.emplace_back(p, t);
            }
            if (changed && asset->Reload()) {
                for (const auto& [p, t] : fresh) m_LastWrites[p] = t;
                LOG_INFO("Reloaded asset (%zu paths)", paths.size());
            }
        }
    }

   private:
    // Use a member map to track file times across all asset types
    std::unordered_map<std::string, std::filesystem::file_time_type>
        m_LastWrites;
    std::vector<Ref<Reloadable>> m_WatchedAssets;

    template <typename... Args>
    std::string CreateKey(const std::string& path, Args&&... args) {
        std::stringstream ss;
        ss << path;
        ((ss << "|" << args), ...);
        return ss.str();
    }

    template <typename T>
    struct Cache {
        static std::unordered_map<std::string, std::weak_ptr<T>> s_Map;
    };
};

template <typename T>
std::unordered_map<std::string, std::weak_ptr<T>>
    ResourceManager::Cache<T>::s_Map;
