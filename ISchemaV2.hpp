#ifndef __ISCHEMAV2_HPP__
#define __ISCHEMAV2_HPP__



#include <string>
#include <vector>
#include <map>
#include <any>
#include <memory>
#include <functional>
#include <cstdint>
#include "nlohmann/json.hpp"
#include "SchemaToolbox.hpp"

using json = nlohmann::json;



/**
 * @brief Abstract high-level schema interface for unified schema operations
 *
 * This interface provides a unified abstraction layer that enables:
 * - Schema unification across different implementations
 * - C-style struct compatibility for interprocess shared memory
 * - Reduced parsing overhead between processes
 * - High-level operations that work with any concrete schema implementation
 */
class ISchemaV2 {
public:
    // ============================================================================
    // Core Schema Information
    // ============================================================================

    struct SchemaInfo {
        std::string name;                    // Schema identifier
        std::string version;                 // Schema version
        std::string endianness;              // "little" or "big"
        size_t alignment;                    // Memory alignment (1, 4, 8, etc.)
        size_t total_size;                   // Total size in bytes
        bool is_valid;                       // Schema validity flag
        std::string description;             // Human-readable description

        SchemaInfo() : alignment(8), total_size(0), is_valid(true) {}
    };

    struct Field {
        std::string name;                    // Field identifier
        std::string type;                    // Data type (int32, double, etc.)
        size_t offset;                       // Offset from struct start
        size_t size;                         // Size in bytes
        size_t alignment;                    // Field alignment requirement
        size_t array_length;                 // For arrays (0 if not array)
        std::string element_type;            // For arrays, type of elements
        std::map<std::string, std::any> validation_rules; // Validation constraints
        std::vector<Field> sub_fields;       // For nested structs
        std::vector<std::pair<std::string, int>> enum_values; // For enums
        bool is_volatile;                    // For frequently changing fields
        bool is_key;                         // For indexing/identification

        Field() : offset(0), size(0), alignment(1), array_length(0),
                  is_volatile(false), is_key(false) {}
    };

    // ============================================================================
    // Memory Layout for C-Style Structs
    // ============================================================================

    /**
     * @brief Gets the C-style struct layout for shared memory compatibility
     * @return StructLayout describing memory layout
     */
    struct StructLayout {
        size_t total_size;                   // Total struct size
        size_t alignment;                    // Struct alignment
        std::vector<size_t> field_offsets;   // Field offset table
        std::vector<size_t> field_sizes;     // Field size table
        std::string struct_name;             // Generated struct name
        bool is_pod;                         // Plain Old Data compatibility

        StructLayout() : total_size(0), alignment(8), is_pod(true) {}
    };

    // ============================================================================
    // Pure Virtual Interface Methods
    // ============================================================================

    virtual ~ISchemaV2() = default;

    // Schema Information
    virtual const SchemaInfo& GetSchemaInfo() const = 0;
    virtual void SetSchemaInfo(const SchemaInfo& info) = 0;

    // Field Management
    virtual const std::vector<Field>& GetFields() const = 0;
    virtual bool AddField(const Field& field) = 0;
    virtual bool AddField(const std::string& name, const std::string& type,
                         size_t size, const std::map<std::string, std::any>& rules = {}) = 0;

    // Schema Operations
    virtual std::string SerializeToJson() const = 0;
    virtual bool DeserializeFromJson(const std::string& json_str) = 0;
    virtual bool ValidateSchema(std::string& error_message) const = 0;

    // Memory Layout
    virtual StructLayout GetStructLayout() const = 0;
    virtual size_t GetFieldOffset(const std::string& field_name) const = 0;
    virtual size_t GetFieldSize(const std::string& field_name) const = 0;

    // ============================================================================
    // High-Level Unified Operations
    // ============================================================================

    /**
     * @brief Unifies multiple schemas into a single compatible layout
     * @param other_schemas Vector of other schemas to unify with
     * @return Unified schema or nullptr if unification fails
     */
    virtual std::unique_ptr<ISchemaV2> UnifySchemas(
        const std::vector<const ISchemaV2*>& other_schemas) const = 0;

    /**
     * @brief Checks compatibility with another schema for interprocess sharing
     * @param other Other schema to check compatibility with
     * @return true if schemas are compatible for shared memory
     */
    virtual bool IsCompatibleWith(const ISchemaV2* other) const = 0;

    /**
     * @brief Gets shared memory key for interprocess communication
     * @return Unique key for this schema layout
     */
    virtual std::string GetSharedMemoryKey() const = 0;

    /**
     * @brief Validates data against schema without full parsing
     * @param data Raw data pointer
     * @param size Data size
     * @return true if data is valid according to schema
     */
    virtual bool ValidateRawData(const void* data, size_t size) const = 0;

    // ============================================================================
    // Advanced Features for Interprocess Communication
    // ============================================================================

    /**
     * @brief Gets schema hash for quick comparison
     * @return Hash string representing schema structure
     */
    virtual std::string GetSchemaHash() const = 0;

    /**
     * @brief Checks if schema supports zero-copy operations
     * @return true if schema layout supports direct memory access
     */
    virtual bool SupportsZeroCopy() const = 0;

    /**
     * @brief Gets memory mapping information for shared memory
     * @return MemoryMapInfo for interprocess memory mapping
     */
    struct MemoryMapInfo {
        std::string mapping_name;            // Shared memory segment name
        size_t segment_size;                 // Size of shared segment
        bool enable_notifications;           // Enable change notifications
        std::vector<std::string> process_list; // List of processes using this mapping
    };

    virtual MemoryMapInfo GetMemoryMapInfo() const = 0;

    // ============================================================================
    // Template Method Pattern for Common Operations
    // ============================================================================

    /**
     * @brief Template method for field validation with custom logic
     * @param field_name Name of field to validate
     * @param value Value to validate
     * @param validator Custom validation function
     * @return true if validation passes
     */
    virtual bool ValidateFieldWithCustomLogic(
        const std::string& field_name,
        const std::any& value,
        std::function<bool(const std::any&)> validator) const = 0;

    /**
     * @brief Template method for schema transformation
     * @param transformer Function to transform field values
     * @return New schema with transformed fields
     */
    virtual std::unique_ptr<ISchemaV2> TransformSchema(
        std::function<void(Field&)> transformer) const = 0;

    // ============================================================================
    // Utility Methods
    // ============================================================================

    /**
     * @brief Finds field by name with path support
     * @param field_path Field path (e.g., "parent.child.field")
     * @return Field pointer or nullptr if not found
     */
    virtual const Field* FindField(const std::string& field_path) const = 0;

    /**
     * @brief Gets field type information
     * @param field_name Field name
     * @return Type string or empty if field not found
     */
    virtual std::string GetFieldType(const std::string& field_name) const = 0;

    /**
     * @brief Checks if field exists
     * @param field_name Field name to check
     * @return true if field exists
     */
    virtual bool HasField(const std::string& field_name) const = 0;

    /**
     * @brief Gets all field names
     * @return Vector of field names
     */
    virtual std::vector<std::string> GetFieldNames() const = 0;

    /**
     * @brief Gets field count
     * @return Number of fields in schema
     */
    virtual size_t GetFieldCount() const = 0;

    /**
     * @brief Clones this schema
     * @return New schema instance identical to this one
     */
    virtual std::unique_ptr<ISchemaV2> Clone() const = 0;

    /**
     * @brief Merges with another schema
     * @param other Schema to merge with
     * @return true if merge successful
     */
    virtual bool MergeWith(const ISchemaV2* other) = 0;
};



#endif // __ISCHEMAV2_HPP__