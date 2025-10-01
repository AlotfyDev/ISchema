#ifndef __SCHEMAV2_HPP__
#define __SCHEMAV2_HPP__



#include "ISchemaV2.hpp"
#include "SchemaToolbox.hpp"
#include "SchemaAdapter.hpp"
#include <unordered_map>
#include <shared_mutex>



/**
 * @brief Updated Schema class using the new architecture
 *
 * This class implements ISchemaV2 and uses the stateless SchemaToolbox
 * for all operations while maintaining state management capabilities.
 * It provides backward compatibility with the old ISchema interface.
 */
class SchemaV2 : public ISchemaV2 {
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
    mutable std::shared_mutex state_mutex_;

    // Legacy compatibility
    std::unique_ptr<SchemaAdapter> adapter_;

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
     * @brief Recalculates field offsets and validates layout
     */
    bool RecalculateLayout();

public:
    // ============================================================================
    // Constructors and Lifecycle
    // ============================================================================

    /**
     * @brief Default constructor
     */
    SchemaV2();

    /**
     * @brief Constructor with schema info
     */
    explicit SchemaV2(const SchemaInfo& info);

    /**
     * @brief Constructor from JSON string
     */
    explicit SchemaV2(const std::string& json_schema);

    /**
     * @brief Constructor from legacy schema (for migration)
     */
    explicit SchemaV2(std::unique_ptr<ISchema> legacy_schema);

    /**
     * @brief Copy constructor
     */
    SchemaV2(const SchemaV2& other);

    /**
     * @brief Move constructor
     */
    SchemaV2(SchemaV2&& other) noexcept;

    /**
     * @brief Assignment operator
     */
    SchemaV2& operator=(const SchemaV2& other);

    /**
     * @brief Move assignment operator
     */
    SchemaV2& operator=(SchemaV2&& other) noexcept;

    /**
     * @brief Destructor
     */
    ~SchemaV2() override = default;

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
     * @brief Adds field with automatic offset calculation using Toolbox
     */
    bool AddFieldWithAutoOffset(const std::string& name, const std::string& type,
                               size_t size, const std::map<std::string, std::any>& rules = {},
                               size_t alignment = 0);

    /**
     * @brief Removes field by name
     */
    bool RemoveField(const std::string& field_name);

    /**
     * @brief Updates field properties using Toolbox logic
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
    size_t GetFieldCount() const override;
    std::unique_ptr<ISchemaV2> Clone() const override;
    bool MergeWith(const ISchemaV2* other) override;

    // ============================================================================
    // Additional Operations Using Toolbox
    // ============================================================================

    /**
     * @brief Optimizes field order using Toolbox
     */
    void OptimizeFieldOrder();

    /**
     * @brief Validates field value using Toolbox
     */
    bool ValidateFieldValue(const std::string& field_name,
                           const std::any& value) const;

    /**
     * @brief Gets memory usage statistics using Toolbox calculations
     */
    struct MemoryStats {
        size_t total_size;
        size_t used_size;
        size_t padding_size;
        size_t field_count;
        double efficiency_ratio;
    };

    MemoryStats GetMemoryStats() const;

    /**
     * @brief Exports schema in legacy format for backward compatibility
     */
    std::unique_ptr<ISchema> ExportToLegacyFormat() const;

    // ============================================================================
    // Static Factory Methods
    // ============================================================================

    /**
     * @brief Creates schema for TickData compatibility
     */
    static std::unique_ptr<SchemaV2> CreateForTickData();

    /**
     * @brief Creates schema from JSON with validation
     */
    static std::unique_ptr<SchemaV2> CreateFromJson(const std::string& json_str);

    /**
     * @brief Creates schema from field definitions
     */
    static std::unique_ptr<SchemaV2> CreateFromFields(
        const std::vector<Field>& fields,
        const SchemaInfo& info = SchemaInfo());
};



#endif // __SCHEMAV2_HPP__