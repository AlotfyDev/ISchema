#ifndef ISCHEMA_H
#define ISCHEMA_H




#include <string>
#include <vector>
#include <map>
#include <any>
#include <stdexcept>
#include <cstdint>
#include "nlohmann/json.hpp"

using json = nlohmann::json;


class EndianConverter;




class ISchema {
public:
    struct Field {
        std::string name;
        std::string type; // e.g., "int32", "double", "string", "struct", "array", "datetime", "enum"
        size_t offset;
        size_t size;
        size_t alignment; // 1, 4, 8, etc.
        std::map<std::string, std::any> validation_rules;
        std::vector<Field> sub_fields; // For structs
        std::vector<std::pair<std::string, int>> enum_values; // For enums
        std::string element_type; // For arrays
        size_t element_size; // For arrays
        size_t array_length; // For arrays
        
        // Default constructor
        Field() : offset(0), size(0), alignment(1), element_size(0), array_length(0) {}
        
        // Constructor with parameters
        Field(const std::string& n, const std::string& t, size_t s, size_t off = 0, size_t align = 1)
            : name(n), type(t), offset(off), size(s), alignment(align), element_size(0), array_length(0) {}
            
        // Copy constructor
        Field(const Field& other) 
            : name(other.name), type(other.type), offset(other.offset), size(other.size),
              alignment(other.alignment), validation_rules(other.validation_rules),
              sub_fields(other.sub_fields), enum_values(other.enum_values),
              element_type(other.element_type), element_size(other.element_size),
              array_length(other.array_length) {}
              
        // Assignment operator
        Field& operator=(const Field& other) {
            if (this != &other) {
                name = other.name;
                type = other.type;
                offset = other.offset;
                size = other.size;
                alignment = other.alignment;
                validation_rules = other.validation_rules;
                sub_fields = other.sub_fields;
                enum_values = other.enum_values;
                element_type = other.element_type;
                element_size = other.element_size;
                array_length = other.array_length;
            }
            return *this;
        }

        // Comparison operators
        bool operator==(const Field& other) const {
            return name == other.name && type == other.type && 
                   offset == other.offset && size == other.size &&
                   alignment == other.alignment && element_type == other.element_type &&
                   element_size == other.element_size && array_length == other.array_length;
        }   
        
        bool operator!=(const Field& other) const {
            return !(*this == other);
        }
    };

    // Virtual destructor
    virtual ~ISchema() = default;

    // الـ Interface Methods (Pure Virtual)
    virtual std::string ExportToJson() const = 0;
    virtual void ImportFromJson(const std::string& json_str) = 0;
    virtual bool ValidateSchema(std::string& error_message) const = 0;
    virtual const std::vector<Field>& GetFields() const = 0;
    virtual size_t GetSize() const = 0;
    virtual size_t GetAlignment() const = 0;
    virtual const std::string& GetVersion() const = 0;
    virtual const std::string& GetEndianness() const = 0;
    virtual void SetEndianness(const std::string& endianness) = 0;
    virtual bool IsValid() const = 0;

    // Virtual methods (ممكن تُ overridden)
    virtual void AddField(const std::string& name, const std::string& type, size_t size,
                         const std::map<std::string, std::any>& validation_rules = {},
                         size_t alignment = 1) = 0;
    
    virtual void AddSubField(const std::string& parent_path, const std::string& name,
                            const std::string& type, size_t size,
                            const std::map<std::string, std::any>& validation_rules = {},
                            size_t alignment = 1) = 0;
    
    virtual void SetEnumValues(const std::string& field_path,
                              const std::vector<std::pair<std::string, int>>& values) = 0;
    
    virtual void SetArrayLength(const std::string& field_path, size_t length,
                               const std::string& element_type, size_t element_size) = 0;
    
    virtual void SetFieldAlignment(const std::string& field_path, size_t alignment) = 0;
    
    virtual void RemoveField(const std::string& field_path) = 0;
    
    virtual void UpdateField(const std::string& field_path,
                            const std::map<std::string, std::any>& updates) = 0;
    
    virtual std::unique_ptr<ISchema> CloneSchema() const = 0;
    virtual void MergeSchema(const ISchema& other) = 0;
    
    // Helper methods (ممكن تُ overridden)
    virtual Field* FindField(const std::string& path, std::vector<Field>& fields) = 0;
    virtual const Field* FindField(const std::string& path, const std::vector<Field>& fields) const = 0;

    // Additional utility methods
    virtual const Field* GetField(const std::string& name) const = 0;
    virtual Field* GetField(const std::string& name) = 0;
    virtual bool HasField(const std::string& name) const = 0;
    virtual size_t GetFieldSize(const std::string& name) const = 0;
    virtual size_t GetFieldOffset(const std::string& name) const = 0;
    virtual size_t GetFieldCount() const = 0;
    
    // Advanced utility methods
    virtual std::string GetFieldType(const std::string& name) const = 0;
    virtual const std::map<std::string, std::any>* GetFieldValidationRules(const std::string& name) const = 0;
    virtual bool IsFieldValid(const std::string& name, const std::any& value) const = 0;
};






























/*
class ISchema {
public:
    struct Field {
        std::string name;
        std::string type; // e.g., "int32", "double", "string", "struct", "array", "datetime", "enum"
        size_t offset;
        size_t size;
        size_t alignment; // 1, 4, 8, etc.
        std::map<std::string, std::any> validation_rules;
        std::vector<Field> sub_fields; // For structs
        std::vector<std::pair<std::string, int>> enum_values; // For enums
        std::string element_type; // For arrays
        size_t element_size; // For arrays
        size_t array_length; // For arrays
    };

    // Constructor with version
    ISchema(const std::string& version);

    // Default constructor
    ISchema() : version_("1.0"), total_size_(0), alignment_(8), endianness_("little"), is_valid_(true) {}

    void AddField(const std::string& name, const std::string& type, size_t size,
                  const std::map<std::string, std::any>& validation_rules = {},
                  size_t alignment = 1);
    void AddSubField(const std::string& parent_path, const std::string& name,
                     const std::string& type, size_t size,
                     const std::map<std::string, std::any>& validation_rules = {},
                     size_t alignment = 1);
    void SetEnumValues(const std::string& field_path,
                       const std::vector<std::pair<std::string, int>>& values);
    void SetArrayLength(const std::string& field_path, size_t length,
                        const std::string& element_type, size_t element_size);
    void SetFieldAlignment(const std::string& field_path, size_t alignment);
    void RemoveField(const std::string& field_path);
    void UpdateField(const std::string& field_path,
                     const std::map<std::string, std::any>& updates);
    ISchema CloneSchema() const;
    void MergeSchema(const ISchema& other);
    bool ValidateSchema(std::string& error_message) const;
    std::string ExportToJson() const;
    void ImportFromJson(const std::string& json_str);
    bool IsValid() const { return is_valid_; }
    const std::vector<Field>& GetFields() const { return fields_; }
    size_t GetSize() const { return total_size_; }
    size_t GetAlignment() const { return alignment_; }
    const std::string& GetVersion() const { return version_; }
    const std::string& GetEndianness() const { return endianness_; }
    void SetEndianness(const std::string& endianness) { // New setter
        if (endianness != "little" && endianness != "big") {
            throw std::invalid_argument("Invalid endianness: " + endianness);
        }
        endianness_ = endianness;
    }

    Field* FindField(const std::string& path, std::vector<Field>& fields);
    const Field* FindField(const std::string& path, const std::vector<Field>& fields) const;

private:
    std::string version_;
    size_t total_size_;
    size_t alignment_;
    std::string endianness_;
    bool is_valid_;
    std::vector<Field> fields_;

    void CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset) const;
};













#include <string>
#include <vector>
#include <map>
#include <any>
#include <stdexcept>
#include <cstdint>
#include "nlohmann/json.hpp"

using json = nlohmann::json;



class ISchema {
public:
    struct Field {
        std::string name;
        std::string type; // e.g., "int32", "double", "string", "struct", "array", "datetime"
        size_t offset;
        size_t size;
        size_t alignment; // 1, 4, 8, etc.
        std::map<std::string, std::any> validation_rules;
        std::vector<Field> sub_fields; // For structs
        std::vector<std::pair<std::string, int>> enum_values; // For enums
        std::string element_type; // For arrays
        size_t element_size; // For arrays
        size_t array_length; // For arrays
    };

    ISchema() : version_("1.0"), total_size_(0), alignment_(8), endianness_("little"), is_valid_(true) {}

    void CreateSchema(const std::string& version);
    void AddField(const std::string& name, const std::string& type, size_t size,
                  const std::map<std::string, std::any>& validation_rules = {},
                  size_t alignment = 1);
    void AddSubField(const std::string& parent_path, const std::string& name,
                     const std::string& type, size_t size,
                     const std::map<std::string, std::any>& validation_rules = {},
                     size_t alignment = 1);
    void SetEnumValues(const std::string& field_path,
                       const std::vector<std::pair<std::string, int>>& values);
    void SetArrayLength(const std::string& field_path, size_t length,
                        const std::string& element_type, size_t element_size);
    void SetFieldAlignment(const std::string& field_path, size_t alignment);
    void RemoveField(const std::string& field_path);
    void UpdateField(const std::string& field_path,
                     const std::map<std::string, std::any>& updates);
    ISchema CloneSchema() const;
    void MergeSchema(const ISchema& other);
    bool ValidateSchema(std::string& error_message) const;
    std::string ExportToJson() const;
    void ImportFromJson(const std::string& json_str);
    bool IsValid() const { return is_valid_; }
    const std::vector<Field>& GetFields() const { return fields_; }
    size_t GetSize() const { return total_size_; }
    size_t GetAlignment() const { return alignment_; }
    const std::string& GetVersion() const { return version_; }
    const std::string& GetEndianness() const { return endianness_; }

    // Moved from private to public
    Field* FindField(const std::string& path, std::vector<Field>& fields);
    const Field* FindField(const std::string& path, const std::vector<Field>& fields) const;

private:
    std::string version_;
    size_t total_size_;
    size_t alignment_;
    std::string endianness_;
    bool is_valid_;
    std::vector<Field> fields_;

    void CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset) const;
};

class EndianConverter {
public:
    static std::string DetectSystemEndianness();
    static void ConvertToLittleEndian(void* data, const std::string& type, size_t size);
    static void ConvertToBigEndian(void* data, const std::string& type, size_t size);
    static void ApplyFieldConversion(void* data, const ISchema::Field& field,
                                    const std::string& target_endianness);
    static void ApplySchemaConversion(void* data, const ISchema& schema,
                                     const std::string& target_endianness);

private:
    static bool IsConversionNeeded(const std::string& type, size_t size);
};



*/






#endif // ISCHEMA_H