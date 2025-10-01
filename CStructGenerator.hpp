#ifndef __CSTRUCTGENERATOR_HPP__
#define __CSTRUCTGENERATOR_HPP__



#include "ISchemaV2.hpp"
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <functional>



/**
 * @brief C-style struct generator for interprocess shared memory compatibility
 *
 * This class generates C-style struct definitions from schemas and provides
 * utilities for shared memory operations. It enables:
 * - C struct generation from schema definitions
 * - Shared memory layout compatibility
 * - Zero-copy data access across processes
 * - Type-safe struct operations
 */
class CStructGenerator {
public:
    // ============================================================================
    // C Type Mapping
    // ============================================================================

    struct TypeMapping {
        std::string cpp_type;                // C++ type name
        std::string c_type;                  // C type name
        size_t size_bytes;                   // Size in bytes
        size_t alignment;                    // Alignment requirement
        std::string format_specifier;        // printf format specifier
        bool is_signed;                      // Signed/unsigned flag

        TypeMapping() : size_bytes(0), alignment(1), is_signed(true) {}
    };

    // ============================================================================
    // Generated Struct Information
    // ============================================================================

    struct GeneratedStruct {
        std::string struct_name;             // Generated struct name
        std::string c_definition;            // C struct definition
        std::string cpp_definition;          // C++ wrapper definition
        size_t total_size;                   // Total struct size
        size_t alignment;                    // Struct alignment
        std::vector<std::string> field_names; // Field name list
        std::vector<size_t> field_offsets;    // Field offset table
        std::vector<std::string> field_types; // Field type list
        bool is_pod;                         // Plain Old Data compatibility
        std::string shared_memory_key;       // Shared memory identifier

        GeneratedStruct() : total_size(0), alignment(8), is_pod(true) {}
    };

private:
    // ============================================================================
    // Internal State
    // ============================================================================

    static const std::unordered_map<std::string, TypeMapping> type_mappings_;
    static std::string current_namespace_;

    // Private constructor for static class
    CStructGenerator() = delete;
    ~CStructGenerator() = delete;

    // ============================================================================
    // Internal Helper Methods
    // ============================================================================

    /**
     * @brief Gets type mapping for schema field type
     */
    static TypeMapping GetTypeMapping(const std::string& schema_type);

    /**
     * @brief Generates field declaration
     */
    static std::string GenerateFieldDeclaration(const ISchemaV2::Field& field,
                                               bool for_cpp = false);

    /**
     * @brief Calculates struct padding
     */
    static size_t CalculateStructPadding(size_t current_offset, size_t alignment);

    /**
     * @brief Validates struct layout for C compatibility
     */
    static bool ValidateCLayout(const std::vector<ISchemaV2::Field>& fields,
                               std::string& error_message);

public:
    // ============================================================================
    // Type System Management
    // ============================================================================

    /**
     * @brief Registers custom type mapping
     * @param schema_type Schema type name
     * @param mapping Type mapping information
     */
    static void RegisterTypeMapping(const std::string& schema_type,
                                   const TypeMapping& mapping);

    /**
     * @brief Gets all supported types
     * @return Vector of supported type names
     */
    static std::vector<std::string> GetSupportedTypes();

    /**
     * @brief Sets namespace for generated code
     * @param namespace_name Namespace name
     */
    static void SetNamespace(const std::string& namespace_name);

    // ============================================================================
    // Struct Generation
    // ============================================================================

    /**
     * @brief Generates C-style struct from schema
     * @param schema Schema to generate struct from
     * @param struct_name Name for the generated struct
     * @param options Generation options
     * @return Generated struct information
     */
    static GeneratedStruct GenerateStruct(
        const ISchemaV2* schema,
        const std::string& struct_name,
        const std::map<std::string, std::any>& options = {});

    /**
     * @brief Generates C struct definition as string
     * @param schema Schema to generate from
     * @param struct_name Struct name
     * @param pack_value Packing value (1, 2, 4, 8, 16)
     * @return C struct definition string
     */
    static std::string GenerateCStructDefinition(
        const ISchemaV2* schema,
        const std::string& struct_name,
        size_t pack_value = 1);

    /**
     * @brief Generates C++ wrapper for the struct
     * @param schema Schema to generate wrapper for
     * @param struct_name Struct name
     * @param include_validation Include validation methods
     * @return C++ wrapper code
     */
    static std::string GenerateCppWrapper(
        const ISchemaV2* schema,
        const std::string& struct_name,
        bool include_validation = true);

    /**
     * @brief Generates header file content
     * @param schema Schema to generate header for
     * @param header_name Header file name
     * @param struct_name Struct name
     * @return Complete header file content
     */
    static std::string GenerateHeaderFile(
        const ISchemaV2* schema,
        const std::string& header_name,
        const std::string& struct_name);

    // ============================================================================
    // Shared Memory Operations
    // ============================================================================

    /**
     * @brief Generates shared memory segment name
     * @param schema_name Schema name
     * @param process_id Process ID
     * @return Shared memory segment name
     */
    static std::string GenerateSharedMemoryName(const std::string& schema_name,
                                               const std::string& process_id);

    /**
     * @brief Calculates shared memory segment size
     * @param schema Schema to calculate size for
     * @param element_count Number of elements in shared memory
     * @return Required segment size in bytes
     */
    static size_t CalculateSharedMemorySize(const ISchemaV2* schema,
                                          size_t element_count = 1);

    /**
     * @brief Generates memory mapping code for shared memory
     * @param schema Schema to generate mapping for
     * @param struct_name Struct name
     * @param segment_name Shared memory segment name
     * @return Memory mapping code
     */
    static std::string GenerateMemoryMappingCode(
        const ISchemaV2* schema,
        const std::string& struct_name,
        const std::string& segment_name);

    // ============================================================================
    // Data Access Utilities
    // ============================================================================

    /**
     * @brief Generates field accessor functions
     * @param schema Schema to generate accessors for
     * @param struct_name Struct name
     * @return Field accessor function definitions
     */
    static std::string GenerateFieldAccessors(
        const ISchemaV2* schema,
        const std::string& struct_name);

    /**
     * @brief Generates validation functions for struct
     * @param schema Schema to generate validation for
     * @param struct_name Struct name
     * @return Validation function definitions
     */
    static std::string GenerateValidationFunctions(
        const ISchemaV2* schema,
        const std::string& struct_name);

    /**
     * @brief Generates serialization functions
     * @param schema Schema to generate serialization for
     * @param struct_name Struct name
     * @return Serialization function definitions
     */
    static std::string GenerateSerializationFunctions(
        const ISchemaV2* schema,
        const std::string& struct_name);

    // ============================================================================
    // Advanced Features
    // ============================================================================

    /**
     * @brief Generates comparison operators
     * @param schema Schema to generate operators for
     * @param struct_name Struct name
     * @return Comparison operator definitions
     */
    static std::string GenerateComparisonOperators(
        const ISchemaV2* schema,
        const std::string& struct_name);

    /**
     * @brief Generates hash function for struct
     * @param schema Schema to generate hash for
     * @param struct_name Struct name
     * @return Hash function definition
     */
    static std::string GenerateHashFunction(
        const ISchemaV2* schema,
        const std::string& struct_name);

    /**
     * @brief Generates struct initialization function
     * @param schema Schema to generate initialization for
     * @param struct_name Struct name
     * @param default_values Default values for fields
     * @return Initialization function definition
     */
    static std::string GenerateInitializationFunction(
        const ISchemaV2* schema,
        const std::string& struct_name,
        const std::map<std::string, std::any>& default_values = {});

    // ============================================================================
    // Utility Functions
    // ============================================================================

    /**
     * @brief Validates generated struct for C compatibility
     * @param generated_struct Struct to validate
     * @param error_message Output error message if invalid
     * @return true if struct is C compatible
     */
    static bool ValidateGeneratedStruct(const GeneratedStruct& generated_struct,
                                       std::string& error_message);

    /**
     * @brief Gets C type name for schema field type
     * @param schema_type Schema field type
     * @return C type name
     */
    static std::string GetCTypeName(const std::string& schema_type);

    /**
     * @brief Gets C++ type name for schema field type
     * @param schema_type Schema field type
     * @return C++ type name
     */
    static std::string GetCppTypeName(const std::string& schema_type);

    /**
     * @brief Calculates optimal packing for struct
     * @param schema Schema to calculate packing for
     * @return Optimal pack value (1, 2, 4, 8, 16)
     */
    static size_t CalculateOptimalPacking(const ISchemaV2* schema);

    /**
     * @brief Generates struct documentation
     * @param schema Schema to document
     * @param struct_name Struct name
     * @return Documentation comments
     */
    static std::string GenerateDocumentation(
        const ISchemaV2* schema,
        const std::string& struct_name);
};



#endif // __CSTRUCTGENERATOR_HPP__