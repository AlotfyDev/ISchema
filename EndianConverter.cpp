

#include "EndianConverter.hpp"
#include "ISchema.hpp"
#include "../../Logger/FrameworkLogger.hpp"
#include <string>
#include <vector>
#include <cstdint>
#include <stdexcept>
#include <cstring>
#include <algorithm>



std::string EndianConverter::DetectSystemEndianness() {
    uint16_t test = 0x1234;
    unsigned char* bytes = reinterpret_cast<unsigned char*>(&test);
    std::string endianness = bytes[0] == 0x12 ? "big" : "little";
    
    auto logger = Logger::getInstance();
    if (logger && logger->isConfigured()) {
        logger->debug("System endianness detected: {}", endianness);
    }
    
    return endianness;
}

bool EndianConverter::IsConversionNeeded(const std::string& type, size_t size) {
    // أنواع البيانات اللي مفيش محتاجين نحولها
    if (type == "uchar" || type == "char" || type == "bool" || 
        type == "string" || size <= 1) {
        return false;
    }
    
    // أنواع البيانات اللي محتاجين نحولها
    bool needed = (type == "int16" || type == "int32" || type == "int64" ||
                   type == "uint16" || type == "uint32" || type == "uint64" ||
                   type == "float" || type == "double" || type == "datetime" ||
                   type == "enum");
    
    auto logger = Logger::getInstance();
    if (logger && logger->isConfigured()) {
        logger->debug("Endianness conversion needed for type '{}' size {}: {}", 
                     type, size, needed ? "YES" : "NO");
    }
    
    return needed;
}

void EndianConverter::ByteSwap(void* data, size_t size) {
    if (!data || size <= 1) {
        auto logger = Logger::getInstance();
        if (logger && logger->isConfigured()) {
            logger->warn("Invalid parameters for byte swap: data={}, size={}", 
                        data ? "valid" : "null", size);
        }
        return;
    }
    
    char* bytes = static_cast<char*>(data);
    for (size_t i = 0; i < size / 2; ++i) {
        std::swap(bytes[i], bytes[size - 1 - i]);
    }
}

void EndianConverter::ConvertToLittleEndian(void* data, const std::string& type, size_t size) {
    auto logger = Logger::getInstance();
    
    // لو النظام ده little endian أو مفيش محتاجين نحول
    std::string system_endianness = DetectSystemEndianness();
    if (system_endianness == "little" || !IsConversionNeeded(type, size)) {
        if (logger && logger->isConfigured()) {
            logger->debug("Skipping endian conversion for type '{}' - system is little endian or conversion not needed", type);
        }
        return;
    }
    
    if (!data) {
        if (logger && logger->isConfigured()) {
            logger->error("Cannot convert to little endian: null data pointer for type '{}'", type);
        }
        return;
    }
    
    // تحويل محسن حسب حجم البيانات
    if (size == 2) {
        uint16_t* val = reinterpret_cast<uint16_t*>(data);
        *val = (*val >> 8) | (*val << 8);
    } else if (size == 4) {
        uint32_t* val = reinterpret_cast<uint32_t*>(data);
        *val = ((*val >> 24) & 0xFF) | ((*val >> 8) & 0xFF00) |
               ((*val << 8) & 0xFF0000) | ((*val << 24) & 0xFF000000);
    } else if (size == 8) {
        uint64_t* val = reinterpret_cast<uint64_t*>(data);
        *val = ((*val >> 56) & 0xFF) | ((*val >> 40) & 0xFF00) |
               ((*val >> 24) & 0xFF0000) | ((*val >> 8) & 0xFF000000) |
               ((*val << 8) & 0xFF00000000) | ((*val << 24) & 0xFF0000000000) |
               ((*val << 40) & 0xFF000000000000) | ((*val << 56) & 0xFF00000000000000);
    } else {
        // لل_sizes التانية نستخدم الـ byte swap العام
        ByteSwap(data, size);
    }
    
    if (logger && logger->isConfigured()) {
        logger->debug("Converted data to little endian: type='{}', size={}", type, size);
    }
}

void EndianConverter::ConvertToBigEndian(void* data, const std::string& type, size_t size) {
    auto logger = Logger::getInstance();
    
    // لو النظام ده big endian أو مفيش محتاجين نحول
    std::string system_endianness = DetectSystemEndianness();
    if (system_endianness == "big" || !IsConversionNeeded(type, size)) {
        if (logger && logger->isConfigured()) {
            logger->debug("Skipping endian conversion for type '{}' - system is big endian or conversion not needed", type);
        }
        return;
    }
    
    if (!data) {
        if (logger && logger->isConfigured()) {
            logger->error("Cannot convert to big endian: null data pointer for type '{}'", type);
        }
        return;
    }
    
    // في نظام little endian، علشان نحول لـ big endian نستخدم نفس الـ little endian function
    ConvertToLittleEndian(data, type, size);
    
    if (logger && logger->isConfigured()) {
        logger->debug("Converted data to big endian: type='{}', size={}", type, size);
    }
}

void EndianConverter::ApplyFieldConversion(void* data, const ISchema::Field& field,
                                         const std::string& target_endianness) {
    auto logger = Logger::getInstance();
    
    if (!data) {
        if (logger && logger->isConfigured()) {
            logger->error("Cannot apply field conversion: null data pointer for field '{}'", field.name);
        }
        return;
    }
    
    if (field.type == "struct") {
        // تحويل الـ sub fields
        if (logger && logger->isConfigured()) {
            logger->debug("Converting struct field '{}' with {} sub-fields", field.name, field.sub_fields.size());
        }
        
        for (const auto& sub_field : field.sub_fields) {
            void* sub_field_data = static_cast<char*>(data) + sub_field.offset;
            ApplyFieldConversion(sub_field_data, sub_field, target_endianness);
        }
    } else if (field.type == "array") {
        // تحويل عناصر الـ array
        if (logger && logger->isConfigured()) {
            logger->debug("Converting array field '{}' with {} elements of type '{}'", 
                         field.name, field.array_length, field.element_type);
        }
        
        for (size_t i = 0; i < field.array_length; ++i) {
            void* element_data = static_cast<char*>(data) + (i * field.element_size);
            ConvertToLittleEndian(element_data, field.element_type, field.element_size);
        }
    } else if (target_endianness == "little") {
        ConvertToLittleEndian(data, field.type, field.size);
    } else if (target_endianness == "big") {
        ConvertToBigEndian(data, field.type, field.size);
    } else {
        if (logger && logger->isConfigured()) {
            logger->warn("Unknown target endianness '{}' for field '{}'", target_endianness, field.name);
        }
    }
}

void EndianConverter::ApplySchemaConversion(void* data, const ISchema& schema,
                                          const std::string& target_endianness) {
    auto logger = Logger::getInstance();
    
    if (!data) {
        if (logger && logger->isConfigured()) {
            logger->error("Cannot apply schema conversion: null data pointer");
        }
        return;
    }
    
    if (!schema.IsValid()) {
        std::string error_msg = "Invalid schema for endian conversion";
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    if (logger && logger->isConfigured()) {
        logger->info("Applying endian conversion to schema with {} fields, target: {}", 
                    schema.GetFields().size(), target_endianness);
    }
    
    // تحويل كل الـ fields في الـ schema
    for (const auto& field : schema.GetFields()) {
        void* field_data = static_cast<char*>(data) + field.offset;
        ApplyFieldConversion(field_data, field, target_endianness);
    }
    
    if (logger && logger->isConfigured()) {
        logger->info("Endian conversion completed successfully");
    }
}










/*
class EndianConverter {
public:
    static std::string DetectSystemEndianness() {
        uint16_t test = 0x1234;
        unsigned char* bytes = reinterpret_cast<unsigned char*>(&test);
        return bytes[0] == 0x12 ? "big" : "little";
    }

    static void ConvertToLittleEndian(void* data, const std::string& type, size_t size) {
        if (DetectSystemEndianness() == "little" || !IsConversionNeeded(type, size)) {
            return;
        }
        char* bytes = static_cast<char*>(data);
        for (size_t i = 0; i < size / 2; ++i) {
            std::swap(bytes[i], bytes[size - 1 - i]);
        }
    }

    static void ConvertToBigEndian(void* data, const std::string& type, size_t size) {
        if (DetectSystemEndianness() == "big" || !IsConversionNeeded(type, size)) {
            return;
        }
        char* bytes = static_cast<char*>(data);
        for (size_t i = 0; i < size / 2; ++i) {
            std::swap(bytes[i], bytes[size - 1 - i]);
        }
    }

    static void ApplyFieldConversion(void* data, const ISchema::Field& field,
                                    const std::string& target_endianness) {
        if (field.type == "struct") {
            for (const auto& sub_field : field.sub_fields) {
                ApplyFieldConversion(static_cast<char*>(data) + sub_field.offset, sub_field, target_endianness);
            }
        } else if (field.type == "array") {
            for (size_t i = 0; i < field.array_length; ++i) {
                ApplyFieldConversion(
                    static_cast<char*>(data) + i * field.element_size,
                    ISchema::Field{
                                    field.name,              // name
                                    field.element_type,      // type
                                    0,                       // offset (سيتم تحديثه لو لازم)
                                    field.element_size,      // size
                                    field.alignment,         // alignment
                                    field.validation_rules,  // validation_rules
                                    {},                      // sub_fields (فارغ لأن العنصر مش struct بالضرورة)
                                    field.enum_values,       // enum_values
                                    "",                      // element_type (فارغ لأن العنصر مش array)
                                    0,                       // element_size (0 لأن العنصر مش array)
                                    0                        // array_length (0 لأن العنصر مش array)
                                },
                    target_endianness
                );
            }
        } else if (target_endianness == "little") {
            ConvertToLittleEndian(data, field.type, field.size);
        } else if (target_endianness == "big") {
            ConvertToBigEndian(data, field.type, field.size);
        }
    }

    static void ApplySchemaConversion(void* data, const ISchema& schema,
                                     const std::string& target_endianness) {
        if (!schema.IsValid()) {
            throw std::runtime_error("Invalid schema for endian conversion");
        }
        for (const auto& field : schema.GetFields()) {
            ApplyFieldConversion(static_cast<char*>(data) + field.offset, field, target_endianness);
        }
    }

private:
    static bool IsConversionNeeded(const std::string& type, size_t size) {
        if (type == "uchar" || type == "char" || type == "bool" || type == "string") {
            return false;
        }
        return (type == "int16" || type == "int32" || type == "int64" ||
                type == "uint16" || type == "uint32" || type == "uint64" ||
                type == "float" || type == "double" || type == "datetime" ||
                type == "enum") && size > 1;
    }
};






std::string EndianConverter::DetectSystemEndianness() {
    uint16_t test = 0x1234;
    unsigned char* bytes = reinterpret_cast<unsigned char*>(&test);
    return bytes[0] == 0x12 ? "big" : "little";
}


void EndianConverter::ConvertToLittleEndian(void* data, const std::string& type, size_t size) {
    if (DetectSystemEndianness() == "little" || !IsConversionNeeded(type, size)) {
        return;
    }
    if (size == 2) {
        uint16_t* val = reinterpret_cast<uint16_t*>(data);
        *val = (*val >> 8) | (*val << 8);
    } else if (size == 4) {
        uint32_t* val = reinterpret_cast<uint32_t*>(data);
        *val = ((*val >> 24) & 0xFF) | ((*val >> 8) & 0xFF00) |
               ((*val << 8) & 0xFF0000) | ((*val << 24) & 0xFF000000);
    } else if (size == 8) {
        uint64_t* val = reinterpret_cast<uint64_t*>(data);
        *val = ((*val >> 56) & 0xFF) | ((*val >> 40) & 0xFF00) |
               ((*val >> 24) & 0xFF0000) | ((*val >> 8) & 0xFF000000) |
               ((*val << 8) & 0xFF00000000) | ((*val << 24) & 0xFF0000000000) |
               ((*val << 40) & 0xFF000000000000) | ((*val << 56) & 0xFF00000000000000);
    }
}







void EndianConverter::ConvertToBigEndian(void* data, const std::string& type, size_t size) {
    if (DetectSystemEndianness() == "big" || !IsConversionNeeded(type, size)) {
        return;
    }
    ConvertToLittleEndian(data, type, size);
}

void EndianConverter::ApplyFieldConversion(void* data, const ISchema::Field& field,
                                          const std::string& target_endianness) {
    if (field.type == "struct") {
        for (const auto& sub_field : field.sub_fields) {
            ApplyFieldConversion(static_cast<char*>(data) + sub_field.offset, sub_field, target_endianness);
        }
    } else if (field.type == "array") {
        for (size_t i = 0; i < field.array_length; ++i) {
            ConvertToLittleEndian(static_cast<char*>(data) + (i * field.element_size),
                                 field.element_type, field.element_size);
        }
    } else if (target_endianness == "little") {
        ConvertToLittleEndian(data, field.type, field.size);
    } else {
        ConvertToBigEndian(data, field.type, field.size);
    }
}

void EndianConverter::ApplySchemaConversion(void* data, const ISchema& schema,
                                           const std::string& target_endianness) {
    for (const auto& field : schema.GetFields()) {
        ApplyFieldConversion(static_cast<char*>(data) + field.offset, field, target_endianness);
    }
}

bool EndianConverter::IsConversionNeeded(const std::string& type, size_t size) {
    if (type == "uchar" || type == "char" || type == "bool" || type == "string") {
        return false;
    }
    return size > 1;
}

*/