
#ifndef __SCHEMAMANAGER_HPP__
#define __SCHEMAMANAGER_HPP__




#include "ISchema.hpp"
#include "SchemaManager.hpp"
#include "PredefinedTickSchema.hpp"
#include "Schema.hpp"
#include "../../Logger/FrameworkLogger.hpp"

#include <string>
#include <map>
#include <memory>
#include <mutex>


class SchemaManager {
private:
    static std::map<std::string, std::unique_ptr<ISchema>> schemas_;
    static std::mutex mutex_;
    static std::atomic<bool> initialized_;
    static std::atomic<bool> cleanup_registered_;

    SchemaManager() = delete;  // Private constructor - static class only
    ~SchemaManager() = delete; // Private destructor - static class only

    // Helper methods
    static void InitializePredefinedSchemas();
    static void RegisterCleanupHandler();

public:
    // RAII - تهيئة الأشياء لما الكلاس يتشغل
    static void Initialize();
    
    // RAII - تنظيف الأشياء لما الكلاس يتقفل
    static void Cleanup();
    
    // Factory method للحصول على schemas
    static const ISchema& GetTickSchema();
    static const ISchema& GetSignalSchema();
    static const ISchema& GetOrderSchema();
    static const ISchema& GetReportSchema();
    static const ISchema& GetSchema(const std::string& name);
    
    // Factory method لإنشاء schemas جديدة
    static std::unique_ptr<ISchema> CreateCustomSchema(const std::string& version = "1.0");
    static std::unique_ptr<ISchema> CreateSchemaFromJson(const std::string& json_str);
    static std::unique_ptr<ISchema> CreateCloneSchema(const ISchema& source_schema);
    
    // Registration methods
    static void RegisterSchema(const std::string& name, std::unique_ptr<ISchema> schema);
    static bool UnregisterSchema(const std::string& name);
    static std::vector<std::string> ListRegisteredSchemas();
    static void UnregisterAllSchemas();
    
    // Utility methods
    static bool IsSchemaRegistered(const std::string& name);
    static size_t GetRegisteredSchemaCount();
    static std::vector<std::string> GetSchemaNames();
    
    // Advanced utility methods
    static bool ValidateSchema(const std::string& name, std::string& error_message);
    static std::string ExportSchemaToJson(const std::string& name);
    static bool ImportSchemaFromJson(const std::string& name, const std::string& json_str);
    
    // Performance methods
    static void ReserveSchemaCapacity(size_t capacity);
    static void ClearUnusedSchemas();
    
    // Debug methods
    static void PrintSchemaInfo();
    static std::string GetManagerStatus();
};

















#endif // __SCHEMAMANAGER_HPP__