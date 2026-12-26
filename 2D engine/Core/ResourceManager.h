#pragma once
#include <filesystem>
#include <memory>
#include <sstream>
#include <unordered_map>
#include <utility>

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
        cache[key] = std::weak_ptr<T>(ref);
        return ref;
    }

    template <typename T, typename... Args>
    Ref<T> Reload(const std::string& path, Args&&... args) {
        bool timestampChanged = false;

        auto check_file = [&](auto&& p) {
            if constexpr (std::is_convertible_v<decltype(p), std::string>) {
                std::string pathStr = p;
                try {
                    auto currentWrite =
                        std::filesystem::last_write_time(pathStr);
                    if (m_lastWrites[pathStr] != currentWrite) {
                        return true;
                    }
                } catch (...) {
                    return false;
                }
            }
            return false;
        };

        if (check_file(path)) timestampChanged = true;
        ((timestampChanged = timestampChanged || check_file(args)), ...);

        if (timestampChanged) {
            // 1. Try to load the new asset into a temporary pointer FIRST
            // We do NOT erase the cache yet.
            Ref<T> newAsset =
                std::make_shared<T>(path, std::forward<Args>(args)...);

            // 2. Check if the load actually succeeded
            // (Assuming T's constructor doesn't throw, but the asset itself is
            // 'valid')
            if (newAsset) {
                // SUCCESS: Now we update timestamps and the cache
                auto update_timestamp = [&](auto&& p) {
                    if constexpr (std::is_convertible_v<decltype(p),
                                                        std::string>) {
                        m_lastWrites[std::string(p)] =
                            std::filesystem::last_write_time(p);
                    }
                };
                update_timestamp(path);
                (update_timestamp(args), ...);

                std::string key = CreateKey(path, args...);
                Cache<T>::s_Map[key] = std::weak_ptr<T>(newAsset);
                return newAsset;
            }
        }

        // 3. If no change occurred, OR if the load failed (file locked),
        // return the existing cached asset so the game doesn't crash.
        return Load<T>(path, std::forward<Args>(args)...);
    }

   private:
    // Use a member map to track file times across all asset types
    std::unordered_map<std::string, std::filesystem::file_time_type>
        m_lastWrites;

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
