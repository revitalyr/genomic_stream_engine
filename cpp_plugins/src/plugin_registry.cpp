#include "plugin_registry.h"
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <dlfcn.h>
#endif

namespace genomic {

// Platform-specific dynamic library wrapper
class DynamicLibrary {
public:
#ifdef _WIN32
    using Handle = HMODULE;
#else
    using Handle = void*;
#endif
    
    explicit DynamicLibrary(const fs::path& path) : handle_(nullptr), path_(path) {
#ifdef _WIN32
        handle_ = LoadLibraryW(path.wstring().c_str());
#else
        handle_ = dlopen(path.string().c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
    }
    
    ~DynamicLibrary() {
        if (handle_) {
#ifdef _WIN32
            FreeLibrary(handle_);
#else
            dlclose(handle_);
#endif
        }
    }
    
    bool isValid() const { return handle_ != nullptr; }
    
    template<typename T>
    T getSymbol(const char* name) {
#ifdef _WIN32
        return reinterpret_cast<T>(GetProcAddress(handle_, name));
#else
        return reinterpret_cast<T>(dlsym(handle_, name));
#endif
    }
    
    fs::file_time_type lastModified() const {
        try {
            return fs::last_write_time(path_);
        } catch (...) {
            return fs::file_time_type::min();
        }
    }
    
    Handle getHandle() const { return handle_; }
    
private:
    Handle handle_;
    fs::path path_;
};

PluginRegistry::PluginRegistry() = default;
PluginRegistry::~PluginRegistry() = default;

bool PluginRegistry::loadPlugin(const fs::path& filepath) {
    if (!fs::exists(filepath)) {
        std::cerr << "Plugin file not found: " << filepath << std::endl;
        return false;
    }
    
    auto lib = std::make_unique<DynamicLibrary>(filepath);
    if (!lib->isValid()) {
        std::cerr << "Failed to load plugin library: " << filepath << std::endl;
#ifdef _WIN32
        DWORD error = GetLastError();
        std::cerr << "Error code: " << error << std::endl;
#endif
        return false;
    }
    
    // Get function pointers
    auto info_func = lib->getSymbol<PluginInfoFunc>(PLUGIN_INFO_FUNC);
    auto create_func = lib->getSymbol<PluginCreateFunc>(PLUGIN_CREATE_FUNC);
    auto destroy_func = lib->getSymbol<PluginDestroyFunc>(PLUGIN_DESTROY_FUNC);
    auto process_func = lib->getSymbol<PluginProcessFunc>(PLUGIN_PROCESS_FUNC);
    auto free_result_func = lib->getSymbol<PluginFreeResultFunc>(PLUGIN_FREE_RESULT_FUNC);
    
    if (!info_func || !create_func || !destroy_func || !process_func) {
        std::cerr << "Plugin missing required functions: " << filepath << std::endl;
        return false;
    }
    
    // Get plugin info
    const PluginInfo* info = info_func();
    if (!info || info->api_version != GENOMIC_PLUGIN_API_VERSION) {
        std::cerr << "Plugin API version mismatch: " << filepath << std::endl;
        return false;
    }
    
    std::string name = info->name ? info->name : filepath.stem().string();
    
    // Unload existing plugin with same name
    if (plugins_.count(name)) {
        unloadPluginInternal(name);
    }
    
    // Create loaded plugin record
    auto plugin = std::make_unique<LoadedPlugin>();
    plugin->name = name;
    plugin->version = info->version ? info->version : "unknown";
    plugin->filepath = filepath.string();
    plugin->info = *info;
    plugin->info_func = info_func;
    plugin->create_func = create_func;
    plugin->destroy_func = destroy_func;
    plugin->process_func = process_func;
    plugin->free_result_func = free_result_func;
    plugin->library = std::move(lib);
    
    last_modified_[name] = plugin->library->lastModified();
    plugins_[name] = std::move(plugin);
    
    std::cout << "Loaded plugin: " << name << " v" << info->version << std::endl;
    return true;
}

void PluginRegistry::unloadPluginInternal(const std::string& name) {
    auto it = plugins_.find(name);
    if (it == plugins_.end()) return;
    
    // Destroy all instances first
    for (auto& [handle, _] : it->second->instances) {
        it->second->destroy_func(handle);
    }
    it->second->instances.clear();
    
    plugins_.erase(it);
    last_modified_.erase(name);
    
    std::cout << "Unloaded plugin: " << name << std::endl;
}

bool PluginRegistry::unloadPlugin(const std::string& name) {
    if (!plugins_.count(name)) {
        return false;
    }
    unloadPluginInternal(name);
    return true;
}

bool PluginRegistry::reloadPlugin(const std::string& name) {
    auto it = plugins_.find(name);
    if (it == plugins_.end()) {
        return false;
    }
    
    fs::path filepath = it->second->filepath;
    unloadPluginInternal(name);
    return loadPlugin(filepath);
}

size_t PluginRegistry::discoverPlugins(const fs::path& directory) {
    if (!fs::exists(directory) || !fs::is_directory(directory)) {
        std::cerr << "Plugin directory not found: " << directory << std::endl;
        return 0;
    }
    
    size_t loaded = 0;
    
    for (const auto& entry : fs::directory_iterator(directory)) {
        if (!entry.is_regular_file()) continue;
        
        auto ext = entry.path().extension();
        bool is_plugin = false;
        
#ifdef _WIN32
        is_plugin = (ext == ".dll");
#elif __APPLE__
        is_plugin = (ext == ".dylib");
#else
        is_plugin = (ext == ".so");
#endif
        
        if (is_plugin) {
            if (loadPlugin(entry.path())) {
                ++loaded;
            }
        }
    }
    
    return loaded;
}

LoadedPlugin* PluginRegistry::getPlugin(const std::string& name) {
    auto it = plugins_.find(name);
    return (it != plugins_.end()) ? it->second.get() : nullptr;
}

std::vector<std::string> PluginRegistry::getPluginNames() const {
    std::vector<std::string> names;
    for (const auto& [name, _] : plugins_) {
        names.push_back(name);
    }
    return names;
}

PluginHandle PluginRegistry::createInstance(const std::string& plugin_name) {
    auto plugin = getPlugin(plugin_name);
    if (!plugin || !plugin->create_func) {
        return nullptr;
    }
    
    PluginHandle handle = plugin->create_func();
    if (handle) {
        plugin->instances[handle] = true;
    }
    return handle;
}

void PluginRegistry::destroyInstance(const std::string& plugin_name, PluginHandle handle) {
    auto plugin = getPlugin(plugin_name);
    if (!plugin || !plugin->destroy_func) return;
    
    plugin->instances.erase(handle);
    plugin->destroy_func(handle);
}

ProcessResult PluginRegistry::process(
    const std::string& plugin_name,
    PluginHandle handle,
    const InputData& input
) {
    auto plugin = getPlugin(plugin_name);
    if (!plugin || !plugin->process_func) {
        return ProcessResult{0, "Plugin not found or invalid", nullptr, 0, OutputFormat::Default};
    }
    
    return plugin->process_func(handle, &input);
}

void PluginRegistry::freeResult(const std::string& plugin_name, ProcessResult* result) {
    auto plugin = getPlugin(plugin_name);
    if (plugin && plugin->free_result_func && result) {
        plugin->free_result_func(result);
    }
}

void PluginRegistry::checkForChanges() {
    if (!auto_reload_) return;
    
    for (const auto& [name, plugin] : plugins_) {
        auto current_time = plugin->library->lastModified();
        auto it = last_modified_.find(name);
        
        if (it != last_modified_.end() && current_time > it->second) {
            std::cout << "Plugin changed, reloading: " << name << std::endl;
            reloadPlugin(name);
        }
    }
}

// Global registry
PluginRegistry& getGlobalRegistry() {
    static PluginRegistry registry;
    return registry;
}

// RAII wrapper
PluginInstanceRAII::PluginInstanceRAII(const std::string& plugin_name, PluginHandle handle)
    : plugin_name_(plugin_name), handle_(handle) {}

PluginInstanceRAII::~PluginInstanceRAII() {
    if (handle_) {
        getGlobalRegistry().destroyInstance(plugin_name_, handle_);
    }
}

PluginInstanceRAII::PluginInstanceRAII(PluginInstanceRAII&& other) noexcept
    : plugin_name_(std::move(other.plugin_name_)), handle_(other.handle_) {
    other.handle_ = nullptr;
}

PluginInstanceRAII& PluginInstanceRAII::operator=(PluginInstanceRAII&& other) noexcept {
    if (this != &other) {
        if (handle_) {
            getGlobalRegistry().destroyInstance(plugin_name_, handle_);
        }
        plugin_name_ = std::move(other.plugin_name_);
        handle_ = other.handle_;
        other.handle_ = nullptr;
    }
    return *this;
}

ProcessResult PluginInstanceRAII::process(const InputData& input) {
    return getGlobalRegistry().process(plugin_name_, handle_, input);
}

} // namespace genomic
