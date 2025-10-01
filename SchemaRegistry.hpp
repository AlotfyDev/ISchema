#ifndef __SCHEMAREGISTRY_HPP__
#define __SCHEMAREGISTRY_HPP__



#include "ISchemaV2.hpp"
#include <unordered_map>
#include <shared_mutex>
#include <atomic>
#include <memory>
#include <string>
#include <vector>
#include <functional>



/**
 * @brief Interprocess schema registry for shared memory schema management
 *
 * This registry enables multiple processes to share and discover schemas
 * without JSON parsing overhead. It supports:
 * - Schema registration and discovery by name/hash
 * - Shared memory segment management
 * - Process lifecycle management
 * - Schema compatibility checking
 * - Zero-copy schema operations
 */
class SchemaRegistry {
public:
    // ============================================================================
    // Registry Entry Structure
    // ============================================================================

    struct RegistryEntry {
        std::string schema_name;                 // Human-readable name
        std::string schema_hash;                 // Unique hash for lookup
        std::shared_ptr<ISchemaV2> schema;       // Schema instance
        std::string shared_memory_name;          // Shared memory segment name
        size_t segment_size;                     // Size of shared segment
        std::vector<std::string> process_ids;    // Processes using this schema
        std::atomic<int64_t> last_access_time;   // Last access timestamp
        bool is_locked;                          // Prevent deletion while in use
        std::string owner_process;               // Process that registered schema

        RegistryEntry() : segment_size(0), last_access_time(0),
                         is_locked(false) {}
    };

    // ============================================================================
    // Process Information
    // ============================================================================

    struct ProcessInfo {
        std::string process_id;                  // Unique process identifier
        std::string process_name;                // Human-readable process name
        std::vector<std::string> registered_schemas; // Schemas registered by this process
        std::vector<std::string> used_schemas;   // Schemas used by this process
        int64_t registration_time;               // When process registered
        bool is_active;                          // Process activity status

        ProcessInfo() : registration_time(0), is_active(true) {}
    };

    // ============================================================================
    // Registry Configuration
    // ============================================================================

    struct RegistryConfig {
        std::string registry_name;               // Registry identifier
        size_t max_schemas;                      // Maximum schemas to store
        size_t max_processes;                    // Maximum tracked processes
        int64_t cleanup_interval_ms;             // Cleanup interval in milliseconds
        int64_t schema_timeout_ms;               // Schema timeout for cleanup
        bool enable_notifications;               // Enable change notifications
        std::string storage_path;                // Persistent storage path

        RegistryConfig() : max_schemas(10000), max_processes(1000),
                          cleanup_interval_ms(30000), schema_timeout_ms(300000),
                          enable_notifications(true) {}
    };

private:
    // ============================================================================
    // Internal State
    // ============================================================================

    static std::unordered_map<std::string, RegistryEntry> schema_registry_;
    static std::unordered_map<std::string, ProcessInfo> process_registry_;
    static RegistryConfig config_;
    static std::shared_mutex registry_mutex_;
    static std::atomic<bool> initialized_;
    static std::atomic<int64_t> last_cleanup_time_;

    // Private constructor for static class
    SchemaRegistry() = delete;
    ~SchemaRegistry() = delete;

    // ============================================================================
    // Internal Helper Methods
    // ============================================================================

    /**
     * @brief Generates unique schema hash
     */
    static std::string GenerateSchemaHash(const ISchemaV2* schema);

    /**
     * @brief Updates process information
     */
    static void UpdateProcessInfo(const std::string& process_id,
                                 const std::string& schema_name,
                                 bool is_registration);

    /**
     * @brief Cleanup expired schemas and processes
     */
    static void CleanupExpiredEntries();

    /**
     * @brief Validates process access to schema
     */
    static bool ValidateProcessAccess(const std::string& process_id,
                                     const std::string& schema_name);

public:
    // ============================================================================
    // Lifecycle Management
    // ============================================================================

    /**
     * @brief Initializes the registry with configuration
     */
    static bool Initialize(const RegistryConfig& config = RegistryConfig());

    /**
     * @brief Shuts down the registry and cleans up resources
     */
    static void Shutdown();

    /**
     * @brief Checks if registry is initialized
     */
    static bool IsInitialized();

    // ============================================================================
    // Schema Registration and Discovery
    // ============================================================================

    /**
     * @brief Registers a schema for interprocess sharing
     * @param schema_name Human-readable schema name
     * @param schema Schema to register
     * @param process_id Process registering the schema
     * @param shared_memory_name Optional shared memory segment name
     * @return true if registration successful
     */
    static bool RegisterSchema(const std::string& schema_name,
                              std::shared_ptr<ISchemaV2> schema,
                              const std::string& process_id,
                              const std::string& shared_memory_name = "");

    /**
     * @brief Unregisters a schema
     * @param schema_name Schema to unregister
     * @param process_id Process unregistering the schema
     * @return true if unregistration successful
     */
    static bool UnregisterSchema(const std::string& schema_name,
                                const std::string& process_id);

    /**
     * @brief Finds schema by name
     * @param schema_name Schema name to find
     * @return Schema pointer or nullptr if not found
     */
    static std::shared_ptr<ISchemaV2> FindSchemaByName(const std::string& schema_name);

    /**
     * @brief Finds schema by hash (faster lookup)
     * @param schema_hash Schema hash to find
     * @return Schema pointer or nullptr if not found
     */
    static std::shared_ptr<ISchemaV2> FindSchemaByHash(const std::string& schema_hash);

    /**
     * @brief Gets all registered schema names
     * @return Vector of schema names
     */
    static std::vector<std::string> GetRegisteredSchemaNames();

    /**
     * @brief Gets schema information by name
     * @param schema_name Schema name
     * @return Registry entry or nullptr if not found
     */
    static const RegistryEntry* GetSchemaInfo(const std::string& schema_name);

    // ============================================================================
    // Process Management
    // ============================================================================

    /**
     * @brief Registers a process with the registry
     * @param process_id Unique process identifier
     * @param process_name Human-readable process name
     * @return true if registration successful
     */
    static bool RegisterProcess(const std::string& process_id,
                               const std::string& process_name = "");

    /**
     * @brief Unregisters a process
     * @param process_id Process to unregister
     * @return true if unregistration successful
     */
    static bool UnregisterProcess(const std::string& process_id);

    /**
     * @brief Updates process activity status
     * @param process_id Process to update
     * @param is_active New activity status
     */
    static void UpdateProcessActivity(const std::string& process_id, bool is_active);

    /**
     * @brief Gets process information
     * @param process_id Process to get info for
     * @return Process info or nullptr if not found
     */
    static const ProcessInfo* GetProcessInfo(const std::string& process_id);

    /**
     * @brief Gets all registered processes
     * @return Vector of process IDs
     */
    static std::vector<std::string> GetRegisteredProcesses();

    // ============================================================================
    // Schema Compatibility and Validation
    // ============================================================================

    /**
     * @brief Checks if two schemas are compatible for interprocess sharing
     * @param schema1 First schema
     * @param schema2 Second schema
     * @return true if compatible
     */
    static bool AreSchemasCompatible(const ISchemaV2* schema1, const ISchemaV2* schema2);

    /**
     * @brief Finds compatible schemas for a given schema
     * @param schema Schema to find compatible schemas for
     * @return Vector of compatible schema names
     */
    static std::vector<std::string> FindCompatibleSchemas(const ISchemaV2* schema);

    /**
     * @brief Validates schema usability for interprocess communication
     * @param schema Schema to validate
     * @param error_message Output error message if invalid
     * @return true if schema is usable for IPC
     */
    static bool ValidateSchemaForIPC(const ISchemaV2* schema,
                                    std::string& error_message);

    // ============================================================================
    // Shared Memory Management
    // ============================================================================

    /**
     * @brief Creates shared memory segment for schema
     * @param schema_name Schema to create shared memory for
     * @param process_id Process creating the segment
     * @param segment_size Size of the segment
     * @return true if creation successful
     */
    static bool CreateSharedMemorySegment(const std::string& schema_name,
                                         const std::string& process_id,
                                         size_t segment_size);

    /**
     * @brief Gets shared memory segment name for schema
     * @param schema_name Schema name
     * @return Shared memory segment name or empty string if not found
     */
    static std::string GetSharedMemorySegment(const std::string& schema_name);

    /**
     * @brief Releases shared memory segment
     * @param schema_name Schema name
     * @param process_id Process releasing the segment
     * @return true if release successful
     */
    static bool ReleaseSharedMemorySegment(const std::string& schema_name,
                                          const std::string& process_id);

    // ============================================================================
    // Advanced Registry Operations
    // ============================================================================

    /**
     * @brief Locks schema for exclusive access
     * @param schema_name Schema to lock
     * @param process_id Process requesting lock
     * @return true if lock acquired
     */
    static bool LockSchema(const std::string& schema_name,
                          const std::string& process_id);

    /**
     * @brief Unlocks schema
     * @param schema_name Schema to unlock
     * @param process_id Process releasing lock
     * @return true if unlock successful
     */
    static bool UnlockSchema(const std::string& schema_name,
                            const std::string& process_id);

    /**
     * @brief Gets registry statistics
     * @return Registry statistics structure
     */
    struct RegistryStats {
        size_t total_schemas;
        size_t active_schemas;
        size_t total_processes;
        size_t active_processes;
        size_t shared_memory_segments;
        int64_t registry_uptime_ms;
        size_t memory_usage_bytes;
    };

    static RegistryStats GetRegistryStats();

    /**
     * @brief Sets cleanup callback for custom cleanup logic
     * @param callback Callback function for cleanup
     */
    static void SetCleanupCallback(std::function<void(const std::string&)> callback);

    // ============================================================================
    // Utility Methods
    // ============================================================================

    /**
     * @brief Generates unique process ID
     * @return Unique process identifier
     */
    static std::string GenerateProcessId();

    /**
     * @brief Gets current timestamp in milliseconds
     * @return Current timestamp
     */
    static int64_t GetCurrentTimestamp();

    /**
     * @brief Checks if schema exists
     * @param schema_name Schema name to check
     * @return true if schema exists
     */
    static bool SchemaExists(const std::string& schema_name);

    /**
     * @brief Gets schema count
     * @return Number of registered schemas
     */
    static size_t GetSchemaCount();
};



#endif // __SCHEMAREGISTRY_HPP__