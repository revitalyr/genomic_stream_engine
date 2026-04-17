#pragma once

#include "plugin_api.h"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <filesystem>

namespace fs = std::filesystem;

namespace genomic {

// Forward declarations
class DynamicLibrary;

// Loaded plugin metadata
struct LoadedPlugin {
    std::string name;
    std::string version;
    std::string filepath;
    PluginInfo info;
    
    // Function pointers
    PluginInfoFunc info_func = nullptr;
    PluginCreateFunc create_func = nullptr;
    PluginDestroyFunc destroy_func = nullptr;
    PluginProcessFunc process_func = nullptr;
    PluginFreeResultFunc free_result_func = nullptr;
    
    // Dynamic library handle
    std::unique_ptr<DynamicLibrary> library;
    
    // Active instances
    std::unordered_map<PluginHandle, bool> instances;
    
    bool isValid() const {
        return info_func && create_func && destroy_func && process_func;
    }
};

// Plugin registry for hot-loading
class PluginRegistry {
public:
    PluginRegistry();
    ~PluginRegistry();
    
    // Load a plugin from file
    bool loadPlugin(const fs::path& filepath);
    
    // Unload a plugin
    bool unloadPlugin(const std::string& name);
    
    // Reload a plugin (hot-reload)
    bool reloadPlugin(const std::string& name);
    
    // Discover and load all plugins in directory
    size_t discoverPlugins(const fs::path& directory);
    
    // Get plugin by name
    LoadedPlugin* getPlugin(const std::string& name);
    
    // Get all loaded plugins
    std::vector<std::string> getPluginNames() const;
    
    // Create plugin instance
    PluginHandle createInstance(const std::string& plugin_name);
    
    // Destroy plugin instance
    void destroyInstance(const std::string& plugin_name, PluginHandle handle);
    
    // Process with plugin
    ProcessResult process(
        const std::string& plugin_name,
        PluginHandle handle,
        const InputData& input
    );
    
    // Free process result
    void freeResult(const std::string& plugin_name, ProcessResult* result);
    
    // Watch for changes and auto-reload (call periodically)
    void checkForChanges();
    
    // Set auto-reload enabled
    void setAutoReload(bool enabled) { auto_reload_ = enabled; }
    
private:
    std::unordered_map<std::string, std::unique_ptr<LoadedPlugin>> plugins_;
    std::unordered_map<std::string, fs::file_time_type> last_modified_;
    bool auto_reload_ = true;
    
    void unloadPluginInternal(const std::string& name);
};

// Global registry access
PluginRegistry& getGlobalRegistry();

// RAII wrapper for plugin instances
class PluginInstanceRAII {
public:
    PluginInstanceRAII(const std::string& plugin_name, PluginHandle handle);
    ~PluginInstanceRAII();
    
    PluginInstanceRAII(const PluginInstanceRAII&) = delete;
    PluginInstanceRAII& operator=(const PluginInstanceRAII&) = delete;
    
    PluginInstanceRAII(PluginInstanceRAII&& other) noexcept;
    PluginInstanceRAII& operator=(PluginInstanceRAII&& other) noexcept;
    
    PluginHandle get() const { return handle_; }
    bool isValid() const { return handle_ != nullptr; }
    
    ProcessResult process(const InputData& input);
    
private:
    std::string plugin_name_;
    PluginHandle handle_;
};

} // namespace genomic
