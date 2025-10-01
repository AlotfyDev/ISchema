

#include "Schema.hpp"
#include "../../Logger/FrameworkLogger.hpp"
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <set>

#include <sstream>






Schema::Schema() 
    : version_("1.0"), total_size_(0), alignment_(8), endianness_("little"), is_valid_(true) {}

Schema::Schema(const std::string& version) 
    : version_(version), total_size_(0), alignment_(8), endianness_("little"), is_valid_(true) {}

Schema::Schema(const Schema& other)
    : version_(other.version_), total_size_(other.total_size_), alignment_(other.alignment_),
      endianness_(other.endianness_), is_valid_(other.is_valid_), fields_(other.fields_) {}

Schema& Schema::operator=(const Schema& other) {
    if (this != &other) {
        version_ = other.version_;
        total_size_ = other.total_size_;
        alignment_ = other.alignment_;
        endianness_ = other.endianness_;
        is_valid_ = other.is_valid_;
        fields_ = other.fields_;
    }
    return *this;
}

// Implementation of pure virtual methods
std::string Schema::ExportToJson() const {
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
            
            // Export validation rules
            json validation_rules_json;
            for (const auto& [key, value] : field.validation_rules) {
                if (value.type() == typeid(int)) {
                    validation_rules_json[key] = std::any_cast<int>(value);
                } else if (value.type() == typeid(double)) {
                    validation_rules_json[key] = std::any_cast<double>(value);
                } else if (value.type() == typeid(bool)) {
                    validation_rules_json[key] = std::any_cast<bool>(value);
                } else if (value.type() == typeid(std::string)) {
                    validation_rules_json[key] = std::any_cast<std::string>(value);
                } else if (value.type() == typeid(std::vector<std::string>)) {
                    validation_rules_json[key] = std::any_cast<std::vector<std::string>>(value);
                }
            }
            field_json["validation_rules"] = validation_rules_json;
            
            // Export sub fields
            if (!field.sub_fields.empty()) {
                field_json["sub_fields"] = json::array();
                for (const auto& sub_field : field.sub_fields) {
                    json sub_field_json;
                    sub_field_json["name"] = sub_field.name;
                    sub_field_json["type"] = sub_field.type;
                    sub_field_json["offset"] = sub_field.offset;
                    sub_field_json["size"] = sub_field.size;
                    sub_field_json["alignment"] = sub_field.alignment;
                    field_json["sub_fields"].push_back(sub_field_json);
                }
            }
            
            // Export enum values
            if (!field.enum_values.empty()) {
                field_json["enum_values"] = json::array();
                for (const auto& [name, value] : field.enum_values) {
                    field_json["enum_values"].push_back({{"name", name}, {"value", value}});
                }
            }
            
            // Export array info
            if (field.type == "array") {
                field_json["element_type"] = field.element_type;
                field_json["element_size"] = field.element_size;
                field_json["array_length"] = field.array_length;
            }
            
            j["fields"].push_back(field_json);
        }
        
        if (logger && logger->isConfigured()) {
            logger->debug("Schema exported to JSON successfully");
        }
        
        return j.dump();
    } catch (const std::exception& e) {
        if (logger && logger->isConfigured()) {
            logger->error("Failed to export schema to JSON: {}", e.what());
        }
        throw;
    }
}

void Schema::ImportFromJson(const std::string& json_str) {
    auto logger = Logger::getInstance();
    try {
        json j = json::parse(json_str);
        version_ = j["version"].get<std::string>();
        total_size_ = j["total_size"].get<size_t>();
        alignment_ = j["alignment"].get<size_t>();
        endianness_ = j["endianness"].get<std::string>();
        is_valid_ = j["is_valid"].get<bool>();
        fields_.clear();
        
        for (const auto& field_json : j["fields"]) {
            Field field;
            field.name = field_json["name"].get<std::string>();
            field.type = field_json["type"].get<std::string>();
            field.offset = field_json["offset"].get<size_t>();
            field.size = field_json["size"].get<size_t>();
            field.alignment = field_json["alignment"].get<size_t>();
            
            // Import validation rules
            if (field_json.contains("validation_rules")) {
                for (auto it = field_json["validation_rules"].begin(); it != field_json["validation_rules"].end(); ++it) {
                    if (it.value().is_number_integer()) {
                        field.validation_rules[it.key()] = it.value().get<int>();
                    } else if (it.value().is_number_float()) {
                        field.validation_rules[it.key()] = it.value().get<double>();
                    } else if (it.value().is_boolean()) {
                        field.validation_rules[it.key()] = it.value().get<bool>();
                    } else if (it.value().is_string()) {
                        field.validation_rules[it.key()] = it.value().get<std::string>();
                    } else if (it.value().is_array()) {
                        field.validation_rules[it.key()] = it.value().get<std::vector<std::string>>();
                    }
                }
            }
            
            // Import sub fields
            if (field_json.contains("sub_fields")) {
                for (const auto& sub_field_json : field_json["sub_fields"]) {
                    Field sub_field;
                    sub_field.name = sub_field_json["name"].get<std::string>();
                    sub_field.type = sub_field_json["type"].get<std::string>();
                    sub_field.offset = sub_field_json["offset"].get<size_t>();
                    sub_field.size = sub_field_json["size"].get<size_t>();
                    sub_field.alignment = sub_field_json["alignment"].get<size_t>();
                    field.sub_fields.push_back(sub_field);
                }
            }
            
            // Import enum values
            if (field_json.contains("enum_values")) {
                for (const auto& ev : field_json["enum_values"]) {
                    field.enum_values.emplace_back(ev["name"].get<std::string>(), ev["value"].get<int>());
                }
            }
            
            // Import array info
            if (field.type == "array") {
                field.element_type = field_json["element_type"].get<std::string>();
                field.element_size = field_json["element_size"].get<size_t>();
                field.array_length = field_json["array_length"].get<size_t>();
            }
            
            fields_.push_back(field);
        }
        
        if (logger && logger->isConfigured()) {
            logger->info("Schema imported from JSON successfully, {} fields loaded", fields_.size());
        }
    } catch (const json::exception& e) {
        std::string error_msg = "Failed to parse JSON schema: " + std::string(e.what());
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
}

bool Schema::ValidateSchema(std::string& error_message) const {
    auto logger = Logger::getInstance();
    try {
        size_t current_offset = 0;
        for (const auto& field : fields_) {
            // Check offset alignment
            if (field.offset % field.alignment != 0) {
                error_message = "Alignment violation for field: " + field.name;
                if (logger && logger->isConfigured()) {
                    logger->warn("Schema validation failed: {}", error_message);
                }
                return false;
            }
            
            // Validate struct fields
            if (field.type == "struct") {
                size_t struct_size = 0;
                for (const auto& sub_field : field.sub_fields) {
                    if (sub_field.offset % sub_field.alignment != 0) {
                        error_message = "Alignment violation for sub-field: " + sub_field.name;
                        if (logger && logger->isConfigured()) {
                            logger->warn("Schema validation failed: {}", error_message);
                        }
                        return false;
                    }
                    struct_size += sub_field.size;
                    size_t padding = (sub_field.alignment - (struct_size % sub_field.alignment)) % sub_field.alignment;
                    struct_size += padding;
                }
                if (struct_size != field.size) {
                    error_message = "Size mismatch for struct: " + field.name;
                    if (logger && logger->isConfigured()) {
                        logger->warn("Schema validation failed: {}", error_message);
                    }
                    return false;
                }
            }
            
            // Validate array fields
            if (field.type == "array" && (field.size != field.array_length * field.element_size)) {
                error_message = "Array size mismatch for field: " + field.name;
                if (logger && logger->isConfigured()) {
                    logger->warn("Schema validation failed: {}", error_message);
                }
                return false;
            }
            
            // Validate enum values
            if (field.type == "enum" && !field.enum_values.empty()) {
                std::set<int> unique_values;
                for (const auto& [name, value] : field.enum_values) {
                    if (name.empty()) {
                        error_message = "Empty enum name for field: " + field.name;
                        if (logger && logger->isConfigured()) {
                            logger->warn("Schema validation failed: {}", error_message);
                        }
                        return false;
                    }
                    if (!unique_values.insert(value).second) {
                        error_message = "Duplicate enum value for field: " + field.name;
                        if (logger && logger->isConfigured()) {
                            logger->warn("Schema validation failed: {}", error_message);
                        }
                        return false;
                    }
                }
            }
            
            current_offset += field.size;
            current_offset += (field.alignment - (current_offset % field.alignment)) % field.alignment;
        }
        
        if (current_offset != total_size_) {
            error_message = "Total size mismatch";
            if (logger && logger->isConfigured()) {
                logger->warn("Schema validation failed: {}", error_message);
            }
            return false;
        }
        
        if (logger && logger->isConfigured()) {
            logger->debug("Schema validation passed successfully");
        }
        return true;
    } catch (const std::exception& e) {
        error_message = "Validation error: " + std::string(e.what());
        if (logger && logger->isConfigured()) {
            logger->error("Schema validation failed with exception: {}", e.what());
        }
        return false;
    }
}

const std::vector<ISchema::Field>& Schema::GetFields() const {
    return fields_;
}

size_t Schema::GetSize() const {
    return total_size_;
}

size_t Schema::GetAlignment() const {
    return alignment_;
}

const std::string& Schema::GetVersion() const {
    return version_;
}

const std::string& Schema::GetEndianness() const {
    return endianness_;
}

void Schema::SetEndianness(const std::string& endianness) {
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
        logger->debug("Endianness set to: {}", endianness);
    }
}

bool Schema::IsValid() const {
    return is_valid_;
}

// Implementation of virtual methods
void Schema::AddField(const std::string& name, const std::string& type, size_t size,
                     const std::map<std::string, std::any>& validation_rules,
                     size_t alignment) {
    auto logger = Logger::getInstance();
    
    if (name.empty() || type.empty() || size == 0 || alignment == 0) {
        std::string error_msg = "Invalid field parameters: name, type, size, or alignment";
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::invalid_argument(error_msg);
    }
    
    Field field(name, type, size, 0, alignment);
    field.validation_rules = validation_rules;
    fields_.push_back(field);
    CalculatePaddingAndOffsets(fields_, total_size_);
    
    if (logger && logger->isConfigured()) {
        logger->info("Field '{}' added to schema", name);
    }
}

void Schema::AddSubField(const std::string& parent_path, const std::string& name,
                        const std::string& type, size_t size,
                        const std::map<std::string, std::any>& validation_rules,
                        size_t alignment) {
    auto logger = Logger::getInstance();
    
    if (parent_path.empty() || name.empty() || type.empty() || size == 0 || alignment == 0) {
        std::string error_msg = "Invalid sub-field parameters: parent_path, name, type, size, or alignment";
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::invalid_argument(error_msg);
    }
    
    Field* parent = FindField(parent_path, fields_);
    if (!parent) {
        std::string error_msg = "Parent field not found: " + parent_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    if (parent->type != "struct") {
        std::string error_msg = "Parent field is not a struct: " + parent_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    Field field(name, type, size, 0, alignment);
    field.validation_rules = validation_rules;
    parent->sub_fields.push_back(field);
    CalculatePaddingAndOffsets(parent->sub_fields, parent->size);
    CalculatePaddingAndOffsets(fields_, total_size_);
    
    if (logger && logger->isConfigured()) {
        logger->info("Sub-field '{}' added to parent '{}'", name, parent_path);
    }
}

void Schema::SetEnumValues(const std::string& field_path,
                          const std::vector<std::pair<std::string, int>>& values) {
    auto logger = Logger::getInstance();
    
    Field* field = FindField(field_path, fields_);
    if (!field) {
        std::string error_msg = "Field not found: " + field_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    if (field->type != "enum") {
        std::string error_msg = "Field is not an enum: " + field_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    field->enum_values = values;
    
    if (logger && logger->isConfigured()) {
        logger->info("Enum values set for field '{}', {} values", field_path, values.size());
    }
}

void Schema::SetArrayLength(const std::string& field_path, size_t length,
                           const std::string& element_type, size_t element_size) {
    auto logger = Logger::getInstance();
    
    Field* field = FindField(field_path, fields_);
    if (!field) {
        std::string error_msg = "Field not found: " + field_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    if (field->type != "array") {
        std::string error_msg = "Field is not an array: " + field_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    field->array_length = length;
    field->element_type = element_type;
    field->element_size = element_size;
    field->size = length * element_size;
    CalculatePaddingAndOffsets(fields_, total_size_);
    
    if (logger && logger->isConfigured()) {
        logger->info("Array length set for field '{}', length={}, element_size={}", 
                    field_path, length, element_size);
    }
}

void Schema::SetFieldAlignment(const std::string& field_path, size_t alignment) {
    auto logger = Logger::getInstance();
    
    Field* field = FindField(field_path, fields_);
    if (!field) {
        std::string error_msg = "Field not found: " + field_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    if (alignment == 0) {
        std::string error_msg = "Invalid alignment value";
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::invalid_argument(error_msg);
    }
    
    field->alignment = alignment;
    CalculatePaddingAndOffsets(fields_, total_size_);
    
    if (logger && logger->isConfigured()) {
        logger->info("Field alignment set for '{}', alignment={}", field_path, alignment);
    }
}

void Schema::RemoveField(const std::string& field_path) {
    auto logger = Logger::getInstance();
    
    auto dot_pos = field_path.find('.');
    if (dot_pos == std::string::npos) {
        auto it = std::find_if(fields_.begin(), fields_.end(),
                               [&](const Field& f) { return f.name == field_path; });
        if (it == fields_.end()) {
            std::string error_msg = "Field not found: " + field_path;
            if (logger && logger->isConfigured()) {
                logger->error(error_msg);
            }
            throw std::runtime_error(error_msg);
        }
        fields_.erase(it);
        CalculatePaddingAndOffsets(fields_, total_size_);
    } else {
        std::string parent_path = field_path.substr(0, dot_pos);
        std::string field_name = field_path.substr(dot_pos + 1);
        Field* parent = FindField(parent_path, fields_);
        if (!parent) {
            std::string error_msg = "Parent field not found: " + parent_path;
            if (logger && logger->isConfigured()) {
                logger->error(error_msg);
            }
            throw std::runtime_error(error_msg);
        }
        auto it = std::find_if(parent->sub_fields.begin(), parent->sub_fields.end(),
                               [&](const Field& f) { return f.name == field_name; });
        if (it == parent->sub_fields.end()) {
            std::string error_msg = "Sub-field not found: " + field_name;
            if (logger && logger->isConfigured()) {
                logger->error(error_msg);
            }
            throw std::runtime_error(error_msg);
        }
        parent->sub_fields.erase(it);
        CalculatePaddingAndOffsets(parent->sub_fields, parent->size);
        CalculatePaddingAndOffsets(fields_, total_size_);
    }
    
    if (logger && logger->isConfigured()) {
        logger->info("Field '{}' removed from schema", field_path);
    }
}

void Schema::UpdateField(const std::string& field_path,
                        const std::map<std::string, std::any>& updates) {
    auto logger = Logger::getInstance();
    
    Field* field = FindField(field_path, fields_);
    if (!field) {
        std::string error_msg = "Field not found: " + field_path;
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
    
    for (const auto& [key, value] : updates) {
        try {
            if (key == "validation_rules") {
                field->validation_rules = std::any_cast<std::map<std::string, std::any>>(value);
            } else if (key == "type") {
                field->type = std::any_cast<std::string>(value);
            } else if (key == "size") {
                field->size = std::any_cast<size_t>(value);
            } else if (key == "alignment") {
                field->alignment = std::any_cast<size_t>(value);
            }
        } catch (const std::bad_any_cast& e) {
            std::string error_msg = "Invalid update type for field: " + field_path;
            if (logger && logger->isConfigured()) {
                logger->error(error_msg);
            }
            throw std::runtime_error(error_msg);
        }
    }
    CalculatePaddingAndOffsets(fields_, total_size_);
    
    if (logger && logger->isConfigured()) {
        logger->info("Field '{}' updated", field_path);
    }
}

std::unique_ptr<ISchema> Schema::CloneSchema() const {
    auto logger = Logger::getInstance();
    
    try {
        auto cloned_schema = std::make_unique<Schema>(*this);
        
        if (logger && logger->isConfigured()) {
            logger->debug("Schema cloned successfully");
        }
        
        return cloned_schema;
    } catch (const std::exception& e) {
        std::string error_msg = "Failed to clone schema: " + std::string(e.what());
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
}

void Schema::MergeSchema(const ISchema& other) {
    auto logger = Logger::getInstance();
    
    try {
        for (const auto& field : other.GetFields()) {
            auto it = std::find_if(fields_.begin(), fields_.end(),
                                   [&](const Field& f) { return f.name == field.name; });
            if (it != fields_.end()) {
                std::string error_msg = "Field already exists: " + field.name;
                if (logger && logger->isConfigured()) {
                    logger->error(error_msg);
                }
                throw std::runtime_error(error_msg);
            }
            fields_.push_back(field);
        }
        CalculatePaddingAndOffsets(fields_, total_size_);
        
        if (logger && logger->isConfigured()) {
            logger->info("Schema merged successfully, {} fields added", other.GetFields().size());
        }
    } catch (const std::exception& e) {
        std::string error_msg = "Failed to merge schema: " + std::string(e.what());
        if (logger && logger->isConfigured()) {
            logger->error(error_msg);
        }
        throw std::runtime_error(error_msg);
    }
}

ISchema::Field* Schema::FindField(const std::string& path, std::vector<Field>& fields) {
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

const ISchema::Field* Schema::FindField(const std::string& path, const std::vector<Field>& fields) const {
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

void Schema::CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset) {
    size_t offset = 0;
    for (auto& field : fields) {
        offset += (field.alignment - (offset % field.alignment)) % field.alignment;
        field.offset = offset;
        offset += field.size;
        if (field.type == "struct") {
            size_t struct_size = 0;
            CalculatePaddingAndOffsets(field.sub_fields, struct_size);
            field.size = struct_size;
        }
    }
    current_offset = offset;
    current_offset += (alignment_ - (current_offset % alignment_)) % alignment_;
}

void Schema::CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset) const {
    size_t offset = 0;
    for (const auto& field : fields) {
        offset += (field.alignment - (offset % field.alignment)) % field.alignment;
        offset += field.size;
    }
    current_offset = offset;
    current_offset += (alignment_ - (current_offset % alignment_)) % alignment_;
}

// Implementation of additional utility methods
const ISchema::Field* Schema::GetField(const std::string& name) const {
    return FindField(name, fields_);
}

ISchema::Field* Schema::GetField(const std::string& name) {
    return FindField(name, fields_);
}

bool Schema::HasField(const std::string& name) const {
    return FindField(name, fields_) != nullptr;
}

size_t Schema::GetFieldSize(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? field->size : 0;
}

size_t Schema::GetFieldOffset(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? field->offset : 0;
}

size_t Schema::GetFieldCount() const {
    return fields_.size();
}

// Implementation of advanced utility methods
std::string Schema::GetFieldType(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? field->type : "";
}

const std::map<std::string, std::any>* Schema::GetFieldValidationRules(const std::string& name) const {
    const Field* field = FindField(name, fields_);
    return field ? &field->validation_rules : nullptr;
}

bool Schema::IsFieldValid(const std::string& name, const std::any& value) const {
    const Field* field = FindField(name, fields_);
    if (!field) return false;
    
    // Check basic type validation
    if (field->type == "int32" || field->type == "int64") {
        return value.type() == typeid(int) || value.type() == typeid(long);
    } else if (field->type == "double" || field->type == "float") {
        return value.type() == typeid(double) || value.type() == typeid(float);
    } else if (field->type == "string") {
        return value.type() == typeid(std::string);
    } else if (field->type == "bool") {
        return value.type() == typeid(bool);
    }
    
    return true; // Default validation
}




