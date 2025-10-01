

#include "PredefinedTickSchema.hpp"
#include "../../Logger/FrameworkLogger.hpp"
#include "Schema.hpp"
#include <stdexcept>


const PredefinedTickSchema& PredefinedTickSchema::GetInstance() {
    static PredefinedTickSchema instance;  // RAII - تهيئة تلقائية
    return instance;
}

PredefinedTickSchema::PredefinedTickSchema() 
    : total_size_(88), version_("1.0"), endianness_("little"), alignment_(8), is_valid_(true) {
    InitializeFields();
}

void PredefinedTickSchema::InitializeFields() {
    auto logger = Logger::getInstance();
    
    try {
        // Initialize the predefined fields for NuruTickData
        fields_ = {
            Field("time_msc", "int64", 8, 0, 8),
            Field("bid", "double", 8, 8, 8),
            Field("ask", "double", 8, 16, 8),
            Field("last", "double", 8, 24, 8),
            Field("volume", "int64", 8, 32, 8),
            Field("open_interest", "int64", 8, 40, 8),
            Field("volume_real", "double", 8, 48, 8),
            Field("flags", "struct", 8, 56, 8),  // TickFlags struct
            Field("padding", "uchar[8]", 8, 64, 1)
        };
        
        if (logger && logger->isConfigured()) {
            logger->info("PredefinedTickSchema initialized with {} fields, total size: {}", 
                        fields_.size(), total_size_);
        }
    } catch (const std::exception& e) {
        if (logger && logger->isConfigured()) {
            logger->error("Failed to initialize PredefinedTickSchema: {}", e.what());
        }
        throw;
    }
}

// Implementation of ISchema methods
std::string PredefinedTickSchema::ExportToJson() const {
    auto logger = Logger::getInstance();
    try {
        json j;
        j["version"] = version_;
        j["total_size"] = total_size_;
        j["alignment"] = alignment_;
        j["endianness"] = endianness_;
        j["is_valid"] = is_valid_;
        j["fields"] = json::array();
        
        for (const auto& field : fields_) {
            json field_json;
            field_json["name"] = field.name;
            field_json["type"] = field.type;
            field_json["offset"] = field.offset;
            field_json["size"] = field.size;
            field_json["alignment"] = field.alignment;
            j["fields"].push_back(field_json);
        }
        
        if (logger && logger->isConfigured()) {
            logger->debug("PredefinedTickSchema exported to JSON successfully");
        }
        
        return j.dump();
    } catch (const std::exception& e) {
        if (logger && logger->isConfigured()) {
            logger->error("Failed to export PredefinedTickSchema to JSON: {}", e.what());
        }
        throw;
    }
}

void PredefinedTickSchema::ImportFromJson(const std::string& json_str) {
    auto logger = Logger::getInstance();
    
    // For predefined schema, this operation is not supported
    std::string error_msg = "ImportFromJson not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

bool PredefinedTickSchema::ValidateSchema(std::string& error_message) const {
    auto logger = Logger::getInstance();
    
    // Predefined schema is always valid
    if (fields_.size() == 9 && total_size_ == 88) {
        if (logger && logger->isConfigured()) {
            logger->debug("PredefinedTickSchema validation passed");
        }
        return true;
    }
    
    error_message = "PredefinedTickSchema validation failed - structure mismatch";
    if (logger && logger->isConfigured()) {
        logger->warn(error_message);
    }
    return false;
}

const std::vector<ISchema::Field>& PredefinedTickSchema::GetFields() const {
    return fields_;
}

size_t PredefinedTickSchema::GetSize() const {
    return total_size_;
}

size_t PredefinedTickSchema::GetAlignment() const {
    return alignment_;
}

const std::string& PredefinedTickSchema::GetVersion() const {
    return version_;
}

const std::string& PredefinedTickSchema::GetEndianness() const {
    return endianness_;
}

void PredefinedTickSchema::SetEndianness(const std::string& endianness) {
    if (endianness != "little" && endianness != "big") {
        auto logger = Logger::getInstance();
        if (logger && logger->isConfigured()) {
            logger->error("Invalid endianness: {}", endianness);
        }
        throw std::invalid_argument("Invalid endianness: " + endianness);
    }
    endianness_ = endianness;
    
    auto logger = Logger::getInstance();
    if (logger && logger->isConfigured()) {
        logger->debug("PredefinedTickSchema endianness set to: {}", endianness);
    }
}

bool PredefinedTickSchema::IsValid() const {
    return is_valid_;
}

// Implementation of virtual methods (mostly empty for predefined schema)
void PredefinedTickSchema::AddField(const std::string& name, const std::string& type, size_t size,
                                   const std::map<std::string, std::any>& validation_rules,
                                   size_t alignment) {
    auto logger = Logger::getInstance();
    std::string error_msg = "AddField not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

void PredefinedTickSchema::AddSubField(const std::string& parent_path, const std::string& name,
                                      const std::string& type, size_t size,
                                      const std::map<std::string, std::any>& validation_rules,
                                      size_t alignment) {
    auto logger = Logger::getInstance();
    std::string error_msg = "AddSubField not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

void PredefinedTickSchema::SetEnumValues(const std::string& field_path,
                                        const std::vector<std::pair<std::string, int>>& values) {
    auto logger = Logger::getInstance();
    std::string error_msg = "SetEnumValues not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

void PredefinedTickSchema::SetArrayLength(const std::string& field_path, size_t length,
                                         const std::string& element_type, size_t element_size) {
    auto logger = Logger::getInstance();
    std::string error_msg = "SetArrayLength not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

void PredefinedTickSchema::SetFieldAlignment(const std::string& field_path, size_t alignment) {
    auto logger = Logger::getInstance();
    std::string error_msg = "SetFieldAlignment not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

void PredefinedTickSchema::RemoveField(const std::string& field_path) {
    auto logger = Logger::getInstance();
    std::string error_msg = "RemoveField not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

void PredefinedTickSchema::UpdateField(const std::string& field_path,
                                      const std::map<std::string, std::any>& updates) {
    auto logger = Logger::getInstance();
    std::string error_msg = "UpdateField not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

std::unique_ptr<ISchema> PredefinedTickSchema::CloneSchema() const {
    auto logger = Logger::getInstance();
    
    try {
        // For predefined schema, we create a new Schema with the same structure
        auto cloned_schema = std::make_unique<Schema>(version_);
        
        // Copy all fields
        for (const auto& field : fields_) {
            cloned_schema->AddField(field.name, field.type, field.size, 
                                  field.validation_rules, field.alignment);
        }
        
        if (logger && logger->isConfigured()) {
            logger->debug("PredefinedTickSchema cloned to regular Schema successfully");
        }
        
        return cloned_schema;
    } catch (const std::exception& e) {
        std::string error_msg = "Failed to clone PredefinedTickSchema: " + std::string(e.what());
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
}

void PredefinedTickSchema::MergeSchema(const ISchema& other) {
    auto logger = Logger::getInstance();
    std::string error_msg = "MergeSchema not supported for predefined schema";
    if (logger && logger->isConfigured()) {
        logger->warn(error_msg);
    }
    throw std::runtime_error(error_msg);
}

ISchema::Field* PredefinedTickSchema::FindField(const std::string& path, std::vector<Field>& fields) {
    auto dot_pos = path.find('.');
    std::string first = dot_pos == std::string::npos ? path : path.substr(0, dot_pos);
    std::string rest = dot_pos == std::string::npos ? "" : path.substr(dot_pos + 1);
    
    for (auto& field : fields) {
        if (field.name == first) {
            if (rest.empty()) {
                return &field;
            }
            return FindField(rest, field.sub_fields);
        }
    }
    return nullptr;
}

const ISchema::Field* PredefinedTickSchema::FindField(const std::string& path, const std::vector<Field>& fields) const {
    auto dot_pos = path.find('.');
    std::string first = dot_pos == std::string::npos ? path : path.substr(0, dot_pos);
    std::string rest = dot_pos == std::string::npos ? "" : path.substr(dot_pos + 1);
    
    for (const auto& field : fields) {
        if (field.name == first) {
            if (rest.empty()) {
                return &field;
            }
            return FindField(rest, field.sub_fields);
        }
    }
    return nullptr;
}

// Implementation of additional utility methods
const ISchema::Field* PredefinedTickSchema::GetField(const std::string& name) const {
    return FindField(name, fields_);
}

ISchema::Field* PredefinedTickSchema::GetField(const std::string& name) {
    return FindField(name, fields_);
}

bool PredefinedTickSchema::HasField(const std::string& name) const {
    return FindField(name, fields_) != nullptr;
}

size_t PredefinedTickSchema::GetFieldSize(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? field->size : 0;
}

size_t PredefinedTickSchema::GetFieldOffset(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? field->offset : 0;
}

size_t PredefinedTickSchema::GetFieldCount() const {
    return fields_.size();
}

// Implementation of advanced utility methods
std::string PredefinedTickSchema::GetFieldType(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? field->type : "";
}

const std::map<std::string, std::any>* PredefinedTickSchema::GetFieldValidationRules(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? &field->validation_rules : nullptr;
}

bool PredefinedTickSchema::IsFieldValid(const std::string& name, const std::any& value) const {
    const Field* field = FindField(name, fields_);
    if (!field) return false;
    
    // Check basic type validation
    if (field->type == "int64") {
        return value.type() == typeid(long) || value.type() == typeid(int64_t);
    } else if (field->type == "double") {
        return value.type() == typeid(double);
    } else if (field->type == "uchar" || field->type == "uchar[8]") {
        return value.type() == typeid(unsigned char);
    }
    
    return true; // Default validation
}