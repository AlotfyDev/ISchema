#ifndef __SCHEMAADAPTER_HPP__
#define __SCHEMAADAPTER_HPP__



#include "ISchema.hpp"
#include "ISchemaV2.hpp"
#include "StatefulSchema.hpp"
#include <memory>
#include <map>



/**
 * @brief Adapter bridge between old ISchema and new ISchemaV2 architecture
 *
 * This adapter enables existing code using the old ISchema interface
 * to work with the new ISchemaV2 architecture without modification.
 * It provides:
 * - Bidirectional conversion between old and new interfaces
 * - Backward compatibility for existing implementations
 * - Forward compatibility for new features
 */
class SchemaAdapter {
private:
    // ============================================================================
    // Internal State
    // ============================================================================

    std::shared_ptr<ISchemaV2> new_schema_;
    std::unique_ptr<ISchema> legacy_schema_;  // For backward compatibility
    bool owns_legacy_schema_;

    // Conversion caches
    mutable std::map<std::string, size_t> field_offset_cache_;
    mutable std::map<std::string, size_t> field_size_cache_;
    mutable bool caches_valid_;

    // ============================================================================
    // Helper Methods
    // ============================================================================

    /**
     * @brief Converts ISchema::Field to ISchemaV2::Field
     */
    static ISchemaV2::Field ConvertLegacyField(const ISchema::Field& legacy_field);

    /**
     * @brief Converts ISchemaV2::Field to ISchema::Field
     */
    static ISchema::Field ConvertNewField(const ISchemaV2::Field& new_field);

    /**
     * @brief Updates conversion caches
     */
    void UpdateCaches() const;

    /**
     * @brief Validates cache state
     */
    bool IsCacheValid() const;

public:
    // ============================================================================
    // Constructors
    // ============================================================================

    /**
     * @brief Constructor from new schema interface
     * @param new_schema New schema implementation
     */
    explicit SchemaAdapter(std::shared_ptr<ISchemaV2> new_schema);

    /**
     * @brief Constructor from legacy schema interface
     * @param legacy_schema Legacy schema implementation
     * @param take_ownership Whether to take ownership of legacy schema
     */
    explicit SchemaAdapter(std::unique_ptr<ISchema> legacy_schema,
                          bool take_ownership = true);

    /**
     * @brief Copy constructor
     */
    SchemaAdapter(const SchemaAdapter& other);

    /**
     * @brief Move constructor
     */
    SchemaAdapter(SchemaAdapter&& other) noexcept;

    /**
     * @brief Assignment operator
     */
    SchemaAdapter& operator=(const SchemaAdapter& other);

    /**
     * @brief Move assignment operator
     */
    SchemaAdapter& operator=(SchemaAdapter&& other) noexcept;

    /**
     * @brief Destructor
     */
    ~SchemaAdapter() = default;

    // ============================================================================
    // Schema Access
    // ============================================================================

    /**
     * @brief Gets the new schema interface
     * @return New schema interface pointer
     */
    std::shared_ptr<ISchemaV2> GetNewSchema() const;

    /**
     * @brief Gets the legacy schema interface (if available)
     * @return Legacy schema interface pointer or nullptr
     */
    ISchema* GetLegacySchema() const;

    /**
     * @brief Checks if adapter has new schema
     * @return true if new schema is available
     */
    bool HasNewSchema() const;

    /**
     * @brief Checks if adapter has legacy schema
     * @return true if legacy schema is available
     */
    bool HasLegacySchema() const;

    // ============================================================================
    // Bidirectional Conversion
    // ============================================================================

    /**
     * @brief Converts to new schema interface
     * @return New schema interface, creates if necessary
     */
    std::shared_ptr<ISchemaV2> ToNewSchema();

    /**
     * @brief Converts to legacy schema interface
     * @return Legacy schema interface, creates if necessary
     */
    std::unique_ptr<ISchema> ToLegacySchema();

    /**
     * @brief Synchronizes changes between interfaces
     * @param direction Direction of synchronization ("new_to_legacy" or "legacy_to_new")
     * @return true if synchronization successful
     */
    bool Synchronize(const std::string& direction = "bidirectional");

    // ============================================================================
    // Unified Interface Implementation
    // ============================================================================

    /**
     * @brief Gets schema information (unified interface)
     * @return Schema information structure
     */
    ISchemaV2::SchemaInfo GetUnifiedSchemaInfo() const;

    /**
     * @brief Gets all fields (unified interface)
     * @return Vector of all fields
     */
    std::vector<ISchemaV2::Field> GetUnifiedFields() const;

    /**
     * @brief Validates schema (unified interface)
     * @param error_message Output error message if invalid
     * @return true if schema is valid
     */
    bool ValidateUnifiedSchema(std::string& error_message) const;

    /**
     * @brief Serializes to JSON (unified interface)
     * @return JSON string representation
     */
    std::string SerializeToJsonUnified() const;

    /**
     * @brief Deserializes from JSON (unified interface)
     * @param json_str JSON string to deserialize
     * @return true if deserialization successful
     */
    bool DeserializeFromJsonUnified(const std::string& json_str);

    // ============================================================================
    // Advanced Adapter Features
    // ============================================================================

    /**
     * @brief Merges two adapters
     * @param other Other adapter to merge with
     * @return New merged adapter
     */
    std::unique_ptr<SchemaAdapter> MergeWith(const SchemaAdapter& other) const;

    /**
     * @brief Clones the adapter
     * @return New adapter instance
     */
    std::unique_ptr<SchemaAdapter> Clone() const;

    /**
     * @brief Checks compatibility between adapters
     * @param other Other adapter to check compatibility with
     * @return true if adapters are compatible
     */
    bool IsCompatibleWith(const SchemaAdapter& other) const;

    /**
     * @brief Gets adapter capabilities
     * @return Map of capability flags
     */
    std::map<std::string, bool> GetCapabilities() const;

    // ============================================================================
    // Static Factory Methods
    // ============================================================================

    /**
     * @brief Creates adapter from JSON
     * @param json_str JSON schema definition
     * @param use_new_architecture Whether to use new architecture
     * @return New adapter instance
     */
    static std::unique_ptr<SchemaAdapter> CreateFromJson(
        const std::string& json_str,
        bool use_new_architecture = true);

    /**
     * @brief Creates adapter from schema info and fields
     * @param info Schema information
     * @param fields Schema fields
     * @return New adapter instance
     */
    static std::unique_ptr<SchemaAdapter> CreateFromFields(
        const ISchemaV2::SchemaInfo& info,
        const std::vector<ISchemaV2::Field>& fields);

    /**
     * @brief Creates adapter for TickData compatibility
     * @param include_tick_fields Whether to include TickData fields
     * @return New adapter instance configured for TickData
     */
    static std::unique_ptr<SchemaAdapter> CreateForTickData(bool include_tick_fields = true);

    // ============================================================================
    // Migration Utilities
    // ============================================================================

    /**
     * @brief Migrates legacy schema to new architecture
     * @param legacy_schema Legacy schema to migrate
     * @return New adapter with migrated schema
     */
    static std::unique_ptr<SchemaAdapter> MigrateFromLegacy(
        std::unique_ptr<ISchema> legacy_schema);

    /**
     * @brief Exports to new architecture format
     * @param target_path Path to export to (optional)
     * @return JSON representation in new format
     */
    std::string ExportToNewFormat(const std::string& target_path = "") const;

    /**
     * @brief Validates migration compatibility
     * @param error_message Output error message if incompatible
     * @return true if migration is possible
     */
    bool CanMigrate(std::string& error_message) const;
};



#endif // __SCHEMAADAPTER_HPP__