#ifndef __STATEFULSCHEMA_HPP__
#define __STATEFULSCHEMA_HPP__



#include "ISchemaV2.hpp"
#include "SchemaToolbox.hpp"
#include <unordered_map>
#include <mutex>



/**
 * @brief Stateful schema implementation using Toolbox for all operations
 *
 * This class maintains state but delegates all logic to the stateless
 * SchemaToolbox. It provides default parameters and manages schema lifecycle.
 */
class StatefulSchema : public ISchemaV2 {
private:
    // ============================================================================
    // Internal State
    // ============================================================================

    SchemaInfo schema_info_;
    std::vector<Field> fields_;
    mutable std::unordered_map<std::string, size_t> field_offset_cache_;
    mutable std::unordered_map<std::string, const Field*> field_cache_;
    mutable bool layout_cache_valid_;
    mutable StructLayout layout_cache_;

    // Thread safety
    mutable std::mutex state_mutex_;

    // ============================================================================
    // Helper Methods
    // ============================================================================

    /**
     * @brief Updates internal caches when fields change
     */
    void UpdateCaches() const;

    /**
     * @brief Validates and updates schema layout
     */
    void UpdateLayoutCache() const;

    /**
     * @brief Thread-safe field access
     */
    const Field* GetFieldUnsafe(const std::string& field_name) const;

    /**
     * @brief Thread-safe field modification
     */
    bool ModifyFieldUnsafe(const std::string& field_name,
                          std::function<void(Field&)> modifier);

public:
    // ============================================================================
    // Constructors and Lifecycle
    // ============================================================================

    /**
     * @brief Default constructor with sensible defaults
     */
    StatefulSchema();

    /**
     * @brief Constructor with schema info
     */
    explicit StatefulSchema(const SchemaInfo& info);

    /**
     * @brief Constructor from JSON
     */
    explicit StatefulSchema(const std::string& json_schema);

    /**
     * @brief Copy constructor
     */
    StatefulSchema(const StatefulSchema& other);

    /**
     * @brief Move constructor
     */
    StatefulSchema(StatefulSchema&& other) noexcept;

    /**
     * @brief Assignment operator
     */
    StatefulSchema& operator=(const StatefulSchema& other);

    /**
     * @brief Move assignment operator
     */
    StatefulSchema& operator=(StatefulSchema&& other) noexcept;

    /**
     * @brief Destructor
     */
    ~StatefulSchema() override = default;

    // ============================================================================
    // Schema Information Implementation
    // ============================================================================

    const SchemaInfo& GetSchemaInfo() const override;
    void SetSchemaInfo(const SchemaInfo& info) override;

    // ============================================================================
    // Field Management Implementation
    // ============================================================================

    const std::vector<Field>& GetFields() const override;

    bool AddField(const Field& field) override;
    bool AddField(const std::string& name, const std::string& type,
                 size_t size, const std::map<std::string, std::any>& rules = {}) override;

    /**
     * @brief Adds field with automatic offset calculation
     */
    bool AddFieldWithAutoOffset(const std::string& name, const std::string& type,
                               size_t size, const std::map<std::string, std::any>& rules = {},
                               size_t alignment = 0);

    /**
     * @brief Removes field by name
     */
    bool RemoveField(const std::string& field_name);

    /**
     * @brief Updates field properties
     */
    bool UpdateField(const std::string& field_name,
                    const std::map<std::string, std::any>& updates);

    // ============================================================================
    // Schema Operations Implementation
    // ============================================================================

    std::string SerializeToJson() const override;
    bool DeserializeFromJson(const std::string& json_str) override;
    bool ValidateSchema(std::string& error_message) const override;

    // ============================================================================
    // Memory Layout Implementation
    // ============================================================================

    StructLayout GetStructLayout() const override;
    size_t GetFieldOffset(const std::string& field_name) const override;
    size_t GetFieldSize(const std::string& field_name) const override;

    // ============================================================================
    // High-Level Unified Operations Implementation
    // ============================================================================

    std::unique_ptr<ISchemaV2> UnifySchemas(
        const std::vector<const ISchemaV2*>& other_schemas) const override;

    bool IsCompatibleWith(const ISchemaV2* other) const override;
    std::string GetSharedMemoryKey() const override;
    bool ValidateRawData(const void* data, size_t size) const override;

    // ============================================================================
    // Advanced Features Implementation
    // ============================================================================

    std::string GetSchemaHash() const override;
    bool SupportsZeroCopy() const override;
    MemoryMapInfo GetMemoryMapInfo() const override;

    // ============================================================================
    // Template Method Implementation
    // ============================================================================

    bool ValidateFieldWithCustomLogic(
        const std::string& field_name,
        const std::any& value,
        std::function<bool(const std::any&)> validator) const override;

    std::unique_ptr<ISchemaV2> TransformSchema(
        std::function<void(Field&)> transformer) const override;

    // ============================================================================
    // Utility Methods Implementation
    // ============================================================================

    const Field* FindField(const std::string& field_path) const override;
    std::string GetFieldType(const std::string& field_name) const override;
    bool HasField(const std::string& field_name) const override;
    std::vector<std::string> GetFieldNames() const override;
    std::unique_ptr<ISchemaV2> Clone() const override;
    bool MergeWith(const ISchemaV2* other) override;

    // ============================================================================
    // Additional Stateful Operations
    // ============================================================================

    /**
     * @brief Gets field count
     */
    size_t GetFieldCount() const override;

    /**
     * @brief Clears all fields
     */
    void ClearFields();

    /**
     * @brief Optimizes field order for better memory layout
     */
    void OptimizeFieldOrder();

    /**
     * @brief Validates field value using schema rules
     */
    bool ValidateFieldValue(const std::string& field_name,
                           const std::any& value) const;

    /**
     * @brief Gets memory usage statistics
     */
    struct MemoryStats {
        size_t total_size;
        size_t used_size;
        size_t padding_size;
        size_t field_count;
        double efficiency_ratio; // used_size / total_size
    };

    MemoryStats GetMemoryStats() const;
};



#endif // __STATEFULSCHEMA_HPP__