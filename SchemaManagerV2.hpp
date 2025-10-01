#ifndef __SCHEMAMANAGERV2_HPP__
#define __SCHEMAMANAGERV2_HPP__



#include "ISchemaV2.hpp"
#include "StatefulSchema.hpp"
#include "SchemaRegistry.hpp"
#include <unordered_map>
#include <shared_mutex>
#include <atomic>
#include <memory>
#include <string>
#include <vector>



/**
 * @brief Updated SchemaManager using new stateless/stateful architecture
 *
 * This manager provides the same functionality as the original SchemaManager
 * but uses the new ISchemaV2 interface and stateless SchemaToolbox for
 * all operations. It integrates with the SchemaRegistry for interprocess
 * schema sharing.
 */
class SchemaManagerV2 {
private:
    // ============================================================================
    // Internal State
    // ============================================================================

    static std::unordered_map<std::string, std::shared_ptr<ISchemaV2>> schemas_;
    static std::shared_mutex manager_mutex_;
    static std::atomic<bool> initialized_;
    static std::atomic<int64_t> last_cleanup_time_;

    // Registry integration
    static SchemaRegistry::RegistryConfig registry_config_;

    // Private constructor for static class
    SchemaManagerV2() = delete;
    ~SchemaManagerV2() = delete;

    // ============================================================================
    // Internal Helper Methods
    // ============================================================================

    /**
     * @brief Initializes predefined schemas using stateless toolbox
     */
    static void InitializePredefinedSchemas();

    /**
     * @brief Cleanup unused schemas
     */
    static void CleanupUnusedSchemas();

    /**
     * @brief Validates schema compatibility
     */
    static bool ValidateSchemaCompatibility(const ISchemaV2* schema,
                                           std::string& error_message);

public:
    // ============================================================================
    // Lifecycle Management
    // ============================================================================

    /**
     * @brief Initializes the schema manager with optional registry integration
     * @param enable_registry Whether to enable interprocess registry
     * @param registry_config Registry configuration if enabled
     * @return true if initialization successful
     */
    static bool Initialize(
        bool enable_registry = true,
        const SchemaRegistry::RegistryConfig& registry_config = SchemaRegistry::RegistryConfig());

    /**
     * @brief Shuts down the manager and cleans up resources
     */
    static void Shutdown();

    /**
     * @brief Checks if manager is initialized
     */
    static bool IsInitialized();

    // ============================================================================
    // Schema Factory Methods
    // ============================================================================

    /**
     * @brief Gets predefined TickData schema
     * @return TickData schema instance
     */
    static std::shared_ptr<ISchemaV2> GetTickSchema();

    /**
     * @brief Gets predefined Signal schema
     * @return Signal schema instance
     */
    static std::shared_ptr<ISchemaV2> GetSignalSchema();

    /**
     * @brief Gets predefined Order schema
     * @return Order schema instance
     */
    static std::shared_ptr<ISchemaV2> GetOrderSchema();

    /**
     * @brief Gets predefined Report schema
     * @return Report schema instance
     */
    static std::shared_ptr<ISchemaV2> GetReportSchema();

    /**
     * @brief Gets schema by name
     * @param name Schema name
     * @return Schema instance or nullptr if not found
     */
    static std::shared_ptr<ISchemaV2> GetSchema(const std::string& name);

    // ============================================================================
    // Schema Creation Methods
    // ============================================================================

    /**
     * @brief Creates custom schema with default parameters
     * @param name Schema name
     * @param version Schema version (default: "1.0")
     * @return New schema instance
     */
    static std::shared_ptr<ISchemaV2> CreateCustomSchema(
        const std::string& name,
        const std::string& version = "1.0");

    /**
     * @brief Creates schema from JSON using stateless parsing
     * @param json_str JSON schema definition
     * @return New schema instance or nullptr if parsing fails
     */
    static std::shared_ptr<ISchemaV2> CreateSchemaFromJson(const std::string& json_str);

    /**
     * @brief Creates clone of existing schema
     * @param source_schema Schema to clone
     * @return Cloned schema instance
     */
    static std::shared_ptr<ISchemaV2> CreateCloneSchema(const ISchemaV2& source_schema);

    // ============================================================================
    // Schema Registration Methods
    // ============================================================================

    /**
     * @brief Registers schema with manager and optionally with registry
     * @param name Schema name
     * @param schema Schema to register
     * @param register_with_registry Whether to register with interprocess registry
     * @return true if registration successful
     */
    static bool RegisterSchema(
        const std::string& name,
        std::shared_ptr<ISchemaV2> schema,
        bool register_with_registry = true);

    /**
     * @brief Unregisters schema
     * @param name Schema name to unregister
     * @return true if unregistration successful
     */
    static bool UnregisterSchema(const std::string& name);

    /**
     * @brief Gets list of registered schema names
     * @return Vector of registered schema names
     */
    static std::vector<std::string> ListRegisteredSchemas();

    /**
     * @brief Unregisters all schemas
     */
    static void UnregisterAllSchemas();

    // ============================================================================
    // Utility Methods
    // ============================================================================

    /**
     * @brief Checks if schema is registered
     * @param name Schema name to check
     * @return true if schema is registered
     */
    static bool IsSchemaRegistered(const std::string& name);

    /**
     * @brief Gets registered schema count
     * @return Number of registered schemas
     */
    static size_t GetRegisteredSchemaCount();

    /**
     * @brief Gets all schema names
     * @return Vector of all schema names
     */
    static std::vector<std::string> GetSchemaNames();

    // ============================================================================
    // Advanced Utility Methods
    // ============================================================================

    /**
     * @brief Validates schema using stateless validation
     * @param name Schema name
     * @param error_message Output error message if invalid
     * @return true if schema is valid
     */
    static bool ValidateSchema(const std::string& name, std::string& error_message);

    /**
     * @brief Exports schema to JSON using stateless serialization
     * @param name Schema name
     * @return JSON representation of schema
     */
    static std::string ExportSchemaToJson(const std::string& name);

    /**
     * @brief Imports schema from JSON
     * @param name Schema name for registration
     * @param json_str JSON schema definition
     * @return true if import successful
     */
    static bool ImportSchemaFromJson(const std::string& name, const std::string& json_str);

    // ============================================================================
    // Performance Methods
    // ============================================================================

    /**
     * @brief Reserves capacity for expected schema count
     * @param capacity Expected number of schemas
     */
    static void ReserveSchemaCapacity(size_t capacity);

    /**
     * @brief Clears unused schemas from memory
     */
    static void ClearUnusedSchemas();

    // ============================================================================
    // Registry Integration Methods
    // ============================================================================

    /**
     * @brief Enables registry integration for interprocess sharing
     * @param config Registry configuration
     * @return true if integration successful
     */
    static bool EnableRegistryIntegration(const SchemaRegistry::RegistryConfig& config);

    /**
     * @brief Disables registry integration
     */
    static void DisableRegistryIntegration();

    /**
     * @brief Checks if registry integration is enabled
     * @return true if registry integration is active
     */
    static bool IsRegistryIntegrationEnabled();

    /**
     * @brief Synchronizes manager schemas with registry
     * @return true if synchronization successful
     */
    static bool SynchronizeWithRegistry();

    // ============================================================================
    // Debug Methods
    // ============================================================================

    /**
     * @brief Prints schema information for debugging
     */
    static void PrintSchemaInfo();

    /**
     * @brief Gets manager status information
     * @return Status string with manager information
     */
    static std::string GetManagerStatus();

    /**
     * @brief Gets performance statistics
     * @return Performance statistics structure
     */
    struct PerformanceStats {
        size_t total_schemas;
        size_t memory_usage_bytes;
        int64_t avg_schema_size;
        size_t registry_sync_count;
        double avg_validation_time_ms;
    };

    static PerformanceStats GetPerformanceStats();
};



#endif // __SCHEMAMANAGERV2_HPP__