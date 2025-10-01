

#include "SchemaManager.hpp"
#include "PredefinedTickSchema.hpp"
#include "Schema.hpp"
#include "../../Logger/FrameworkLogger.hpp"

#include <stdexcept>
#include <algorithm>
#include <sstream>
#include <iostream>



std::map<std::string, std::unique_ptr<ISchema>> SchemaManager::schemas_;
std::mutex SchemaManager::mutex_;


// Static member definitions
std::map<std::string, std::unique_ptr<ISchema>> SchemaManager::schemas_;
std::mutex SchemaManager::mutex_;
std::atomic<bool> SchemaManager::initialized_{false};
std::atomic<bool> SchemaManager::cleanup_registered_{false};

void SchemaManager::Initialize() {
    // Double-checked locking pattern for thread safety
    if (initialized_.load(std::memory_order_acquire)) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    if (initialized_.load(std::memory_order_relaxed)) {
        return;
    }
    
    auto logger = Logger::getInstance();
    
    try {
        // Initialize predefined schemas
        InitializePredefinedSchemas();
        
        // Register cleanup handler
        RegisterCleanupHandler();
        
        initialized_.store(true, std::memory_order_release);
        
        if (logger && logger->isConfigured()) {
            logger->info("SchemaManager initialized successfully with {} schemas", schemas_.size());
        }
    } catch (const std::exception& e) {
        if (logger && logger->isConfigured()) {
            logger->error("Failed to initialize SchemaManager: {}", e.what());
        }
        throw;
    }
}

void SchemaManager::InitializePredefinedSchemas() {
    // Register predefined schemas
    schemas_["tick"] = std::make_unique<Schema>("1.0");
    schemas_["signal"] = std::make_unique<Schema>("1.0");
    schemas_["order"] = std::make_unique<Schema>("1.0");
    schemas_["report"] = std::make_unique<Schema>("1.0");
    
    // The tick schema can also reference the predefined one
    // This is just for demonstration - in practice, you might want to register it too
}

void SchemaManager::RegisterCleanupHandler() {
    if (!cleanup_registered_.load(std::memory_order_acquire)) {
        // Register cleanup function to be called at program exit
        std::atexit(Cleanup);
        cleanup_registered_.store(true, std::memory_order_release);
    }
}

void SchemaManager::Cleanup() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto logger = Logger::getInstance();
    
    if (logger && logger->isConfigured()) {
        logger->info("Cleaning up SchemaManager with {} registered schemas", schemas_.size());
    }
    
    schemas_.clear();
    initialized_.store(false, std::memory_order_release);
    
    if (logger && logger->isConfigured()) {
        logger->info("SchemaManager cleanup completed");
    }
}

// Factory methods للحصول على schemas
const ISchema& SchemaManager::GetTickSchema() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    return PredefinedTickSchema::GetInstance();
}

const ISchema& SchemaManager::GetSignalSchema() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = schemas_.find("signal");
    if (it != schemas_.end()) {
        return *(it->second);
    }
    
    throw std::runtime_error("Signal schema not found");
}

const ISchema& SchemaManager::GetOrderSchema() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = schemas_.find("order");
    if (it != schemas_.end()) {
        return *(it->second);
    }
    
    throw std::runtime_error("Order schema not found");
}

const ISchema& SchemaManager::GetReportSchema() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = schemas_.find("report");
    if (it != schemas_.end()) {
        return *(it->second);
    }
    
    throw std::runtime_error("Report schema not found");
}

const ISchema& SchemaManager::GetSchema(const std::string& name) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = schemas_.find(name);
    if (it != schemas_.end()) {
        return *(it->second);
    }
    
    throw std::runtime_error("Schema not found: " + name);
}

// Factory methods لإنشاء schemas جديدة
std::unique_ptr<ISchema> SchemaManager::CreateCustomSchema(const std::string& version) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    return std::make_unique<Schema>(version);
}

std::unique_ptr<ISchema> SchemaManager::CreateSchemaFromJson(const std::string& json_str) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    auto schema = std::make_unique<Schema>();
    schema->ImportFromJson(json_str);
    return schema;
}

std::unique_ptr<ISchema> SchemaManager::CreateCloneSchema(const ISchema& source_schema) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    return source_schema.CloneSchema();
}

// Registration methods
void SchemaManager::RegisterSchema(const std::string& name, std::unique_ptr<ISchema> schema) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    if (!schema) {
        auto logger = Logger::getInstance();
        if (logger && logger->isConfigured()) {
            logger->error("Cannot register null schema with name: {}", name);
        }
        throw std::invalid_argument("Cannot register null schema");
    }
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto logger = Logger::getInstance();
    
    // Check if schema already exists
    if (schemas_.find(name) != schemas_.end()) {
        if (logger && logger->isConfigured()) {
            logger->warn("Schema '{}' already registered, overwriting", name);
        }
    }
    
    schemas_[name] = std::move(schema);
    
    if (logger && logger->isConfigured()) {
        logger->info("Schema '{}' registered successfully", name);
    }
}

bool SchemaManager::UnregisterSchema(const std::string& name) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = schemas_.find(name);
    if (it != schemas_.end()) {
        schemas_.erase(it);
        
        auto logger = Logger::getInstance();
        if (logger && logger->isConfigured()) {
            logger->info("Schema '{}' unregistered successfully", name);
        }
        
        return true;
    }
    
    auto logger = Logger::getInstance();
    if (logger && logger->isConfigured()) {
        logger->warn("Schema '{}' not found for unregistration", name);
    }
    
    return false;
}

std::vector<std::string> SchemaManager::ListRegisteredSchemas() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::vector<std::string> schema_names;
    schema_names.reserve(schemas_.size());
    
    for (const auto& pair : schemas_) {
        schema_names.push_back(pair.first);
    }
    
    std::sort(schema_names.begin(), schema_names.end());
    
    return schema_names;
}

void SchemaManager::UnregisterAllSchemas() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto logger = Logger::getInstance();
    size_t count = schemas_.size();
    
    schemas_.clear();
    
    if (logger && logger->isConfigured()) {
        logger->info("All {} schemas unregistered successfully", count);
    }
}

// Utility methods
bool SchemaManager::IsSchemaRegistered(const std::string& name) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    return schemas_.find(name) != schemas_.end();
}

size_t SchemaManager::GetRegisteredSchemaCount() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    return schemas_.size();
}

std::vector<std::string> SchemaManager::GetSchemaNames() {
    return ListRegisteredSchemas();
}

// Advanced utility methods
bool SchemaManager::ValidateSchema(const std::string& name, std::string& error_message) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = schemas_.find(name);
    if (it != schemas_.end()) {
        return it->second->ValidateSchema(error_message);
    }
    
    error_message = "Schema not found: " + name;
    return false;
}

std::string SchemaManager::ExportSchemaToJson(const std::string& name) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = schemas_.find(name);
    if (it != schemas_.end()) {
        return it->second->ExportToJson();
    }
    
    throw std::runtime_error("Schema not found: " + name);
}

bool SchemaManager::ImportSchemaFromJson(const std::string& name, const std::string& json_str) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto it = schemas_.find(name);
    if (it != schemas_.end()) {
        try {
            it->second->ImportFromJson(json_str);
            return true;
        } catch (const std::exception& e) {
            auto logger = Logger::getInstance();
            if (logger && logger->isConfigured()) {
                logger->error("Failed to import schema '{}': {}", name, e.what());
            }
            return false;
        }
    }
    
    throw std::runtime_error("Schema not found: " + name);
}

// Performance methods
void SchemaManager::ReserveSchemaCapacity(size_t capacity) {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    // Note: std::map doesn't have reserve() method like std::vector or std::unordered_map
    // For std::map, memory allocation is handled automatically
    // This method is kept for API consistency but has no effect on std::map
    
    auto logger = Logger::getInstance();
    if (logger && logger->isConfigured()) {
        logger->debug("ReserveSchemaCapacity called with capacity={}, no effect on std::map", capacity);
    }
}

void SchemaManager::ClearUnusedSchemas() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    // In a real implementation, you might want to track usage
    // For now, this is just a placeholder
    auto logger = Logger::getInstance();
    if (logger && logger->isConfigured()) {
        logger->debug("ClearUnusedSchemas called - no unused schemas to clear");
    }
}

// Debug methods
void SchemaManager::PrintSchemaInfo() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    auto logger = Logger::getInstance();
    if (logger && logger->isConfigured()) {
        logger->info("=== SchemaManager Status ===");
        logger->info("Initialized: {}", initialized_.load() ? "Yes" : "No");
        logger->info("Registered Schemas: {}", schemas_.size());
        
        for (const auto& pair : schemas_) {
            logger->info("  - {}: size={} bytes", pair.first, pair.second->GetSize());
        }
        logger->info("============================");
    }
}

std::string SchemaManager::GetManagerStatus() {
    static std::once_flag flag;
    std::call_once(flag, []() {
        Initialize();
    });
    
    std::lock_guard<std::mutex> lock(mutex_);
    
    std::ostringstream oss;
    oss << "SchemaManager Status:\n";
    oss << "  Initialized: " << (initialized_.load() ? "Yes" : "No") << "\n";
    oss << "  Registered Schemas: " << schemas_.size() << "\n";
    
    for (const auto& pair : schemas_) {
        oss << "    - " << pair.first << ": " << pair.second->GetSize() << " bytes\n";
    }
    
    return oss.str();
}