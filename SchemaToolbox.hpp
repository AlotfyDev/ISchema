#ifndef __SCHEMATOOLBOX_HPP__
#define __SCHEMATOOLBOX_HPP__



#include "ISchema.hpp"
#include <string>
#include <vector>
#include <map>
#include <any>
#include <functional>



/**
 * @brief Stateless toolbox providing pure logic for schema operations
 *
 * This class contains only static methods with no internal state.
 * All operations are pure functions that take inputs and return results.
 * Default parameters enable flexibility while maintaining abstraction.
 */
class SchemaToolbox {
private:
    // Private constructor to prevent instantiation
    SchemaToolbox() = delete;
    ~SchemaToolbox() = delete;

public:
    // ============================================================================
    // Field Manipulation Operations
    // ============================================================================

    /**
     * @brief Creates a new field with specified parameters
     * @param name Field name
     * @param type Field data type
     * @param size Field size in bytes
     * @param validation_rules Validation rules map (default: empty)
     * @param alignment Memory alignment (default: 1)
     * @param offset Memory offset (default: 0)
     * @return Configured Field object
     */
    static ISchema::Field CreateField(
        const std::string& name,
        const std::string& type,
        size_t size,
        const std::map<std::string, std::any>& validation_rules = {},
        size_t alignment = 1,
        size_t offset = 0
    );

    /**
     * @brief Validates a field against its validation rules
     * @param field Field to validate
     * @param value Value to validate against
     * @return true if valid, false otherwise
     */
    static bool ValidateFieldValue(
        const ISchema::Field& field,
        const std::any& value
    );

    /**
     * @brief Calculates optimal field offset based on previous fields and alignment
     * @param previous_fields List of previously placed fields
     * @param alignment Required alignment for new field
     * @return Optimal offset for the field
     */
    static size_t CalculateFieldOffset(
        const std::vector<ISchema::Field>& previous_fields,
        size_t alignment
    );

    // ============================================================================
    // Schema Structure Operations
    // ============================================================================

    /**
     * @brief Calculates total size of schema with proper alignment
     * @param fields Vector of schema fields
     * @param base_alignment Base alignment requirement (default: 8)
     * @return Total size including padding
     */
    static size_t CalculateSchemaSize(
        const std::vector<ISchema::Field>& fields,
        size_t base_alignment = 8
    );

    /**
     * @brief Validates complete schema structure
     * @param fields Vector of schema fields to validate
     * @param error_message Output error message if invalid
     * @return true if schema is valid
     */
    static bool ValidateSchemaStructure(
        const std::vector<ISchema::Field>& fields,
        std::string& error_message
    );

    /**
     * @brief Finds field by name in field vector
     * @param fields Vector of fields to search
     * @param name Field name to find
     * @return Pointer to field or nullptr if not found
     */
    static const ISchema::Field* FindFieldByName(
        const std::vector<ISchema::Field>& fields,
        const std::string& name
    );

    /**
     * @brief Finds field by path (supports nested paths with dot notation)
     * @param fields Vector of fields to search
     * @param path Field path (e.g., "parent.child.field")
     * @return Pointer to field or nullptr if not found
     */
    static const ISchema::Field* FindFieldByPath(
        const std::vector<ISchema::Field>& fields,
        const std::string& path
    );

    // ============================================================================
    // Serialization Operations
    // ============================================================================

    /**
     * @brief Converts schema to JSON string
     * @param fields Schema fields
     * @param version Schema version (default: "1.0")
     * @param endianness Endianness setting (default: "little")
     * @param alignment Schema alignment (default: 8)
     * @return JSON string representation
     */
    static std::string SchemaToJson(
        const std::vector<ISchema::Field>& fields,
        const std::string& version = "1.0",
        const std::string& endianness = "little",
        size_t alignment = 8
    );

    /**
     * @brief Parses schema from JSON string
     * @param json_str JSON string to parse
     * @param fields Output vector to populate with parsed fields
     * @param version Output schema version
     * @param endianness Output endianness setting
     * @param alignment Output alignment setting
     * @return true if parsing successful
     */
    static bool SchemaFromJson(
        const std::string& json_str,
        std::vector<ISchema::Field>& fields,
        std::string& version,
        std::string& endianness,
        size_t& alignment
    );

    // ============================================================================
    // Memory Layout Operations
    // ============================================================================

    /**
     * @brief Calculates padding needed for alignment
     * @param current_offset Current byte offset
     * @param alignment Required alignment
     * @return Padding bytes needed
     */
    static size_t CalculatePadding(
        size_t current_offset,
        size_t alignment
    );

    /**
     * @brief Optimizes field order for better memory layout
     * @param fields Fields to optimize (will be reordered)
     * @param strategy Optimization strategy (default: "size_desc")
     */
    static void OptimizeFieldOrder(
        std::vector<ISchema::Field>& fields,
        const std::string& strategy = "size_desc"
    );

    /**
     * @brief Validates memory layout constraints
     * @param fields Fields to validate
     * @param max_size Maximum allowed size (default: 0 for no limit)
     * @param error_message Output error message if invalid
     * @return true if layout is valid
     */
    static bool ValidateMemoryLayout(
        const std::vector<ISchema::Field>& fields,
        size_t max_size = 0,
        std::string& error_message = std::string()
    );

    // ============================================================================
    // Type System Operations
    // ============================================================================

    /**
     * @brief Gets size of primitive type
     * @param type_name Name of the type
     * @return Size in bytes, 0 if unknown type
     */
    static size_t GetTypeSize(const std::string& type_name);

    /**
     * @brief Validates type name
     * @param type_name Type name to validate
     * @return true if type is supported
     */
    static bool IsValidType(const std::string& type_name);

    /**
     * @brief Gets default alignment for type
     * @param type_name Type name
     * @return Default alignment, 1 if unknown
     */
    static size_t GetDefaultAlignment(const std::string& type_name);

    // ============================================================================
    // Validation Rule Operations
    // ============================================================================

    /**
     * @brief Creates common validation rules
     * @param rule_type Type of rule ("required", "min_value", "max_value", "range")
     * @param parameters Rule parameters
     * @return Validation rule map
     */
    static std::map<std::string, std::any> CreateValidationRule(
        const std::string& rule_type,
        const std::map<std::string, std::any>& parameters = {}
    );

    /**
     * @brief Applies validation rules to value
     * @param rules Validation rules to apply
     * @param value Value to validate
     * @param field_name Field name for error reporting
     * @return true if all rules pass
     */
    static bool ApplyValidationRules(
        const std::map<std::string, std::any>& rules,
        const std::any& value,
        const std::string& field_name = ""
    );

    // ============================================================================
    // Utility Operations
    // ============================================================================

    /**
     * @brief Clones a field vector
     * @param source Source field vector
     * @return New field vector with cloned fields
     */
    static std::vector<ISchema::Field> CloneFields(
        const std::vector<ISchema::Field>& source
    );

    /**
     * @brief Merges two field vectors
     * @param base Base field vector
     * @param overlay Overlay field vector (takes precedence)
     * @return Merged field vector
     */
    static std::vector<ISchema::Field> MergeFields(
        const std::vector<ISchema::Field>& base,
        const std::vector<ISchema::Field>& overlay
    );

    /**
     * @brief Compares two field vectors for equality
     * @param fields1 First field vector
     * @param fields2 Second field vector
     * @return true if vectors are identical
     */
    static bool CompareFields(
        const std::vector<ISchema::Field>& fields1,
        const std::vector<ISchema::Field>& fields2
    );
};



#endif // __SCHEMATOOLBOX_HPP__