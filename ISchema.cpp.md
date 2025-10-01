



#include "ISchema.hpp"
#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <set>

ISchema::ISchema(const std::string& version) 
    : version_(version), total_size_(0), alignment_(8), endianness_("little"), is_valid_(true) {}

void ISchema::AddField(const std::string& name, const std::string& type, size_t size,
                       const std::map<std::string, std::any>& validation_rules,
                       size_t alignment) {
    if (name.empty() || type.empty() || size == 0 || alignment == 0) {
        throw std::invalid_argument("Invalid field parameters: name, type, size, or alignment");
    }
    Field field;
    field.name = name;
    field.type = type;
    field.size = size;
    field.alignment = alignment;
    field.validation_rules = validation_rules;
    field.offset = 0;
    fields_.push_back(field);
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::AddSubField(const std::string& parent_path, const std::string& name,
                          const std::string& type, size_t size,
                          const std::map<std::string, std::any>& validation_rules,
                          size_t alignment) {
    if (parent_path.empty() || name.empty() || type.empty() || size == 0 || alignment == 0) {
        throw std::invalid_argument("Invalid sub-field parameters: parent_path, name, type, size, or alignment");
    }
    Field* parent = FindField(parent_path, fields_);
    if (!parent) {
        throw std::runtime_error("Parent field not found: " + parent_path);
    }
    if (parent->type != "struct") {
        throw std::runtime_error("Parent field is not a struct: " + parent_path);
    }
    Field field;
    field.name = name;
    field.type = type;
    field.size = size;
    field.alignment = alignment;
    field.validation_rules = validation_rules;
    field.offset = 0;
    parent->sub_fields.push_back(field);
    CalculatePaddingAndOffsets(parent->sub_fields, parent->size);
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::SetEnumValues(const std::string& field_path,
                            const std::vector<std::pair<std::string, int>>& values) {
    Field* field = FindField(field_path, fields_);
    if (!field) {
        throw std::runtime_error("Field not found: " + field_path);
    }
    if (field->type != "enum") {
        throw std::runtime_error("Field is not an enum: " + field_path);
    }
    field->enum_values = values;
}

void ISchema::SetArrayLength(const std::string& field_path, size_t length,
                             const std::string& element_type, size_t element_size) {
    Field* field = FindField(field_path, fields_);
    if (!field) {
        throw std::runtime_error("Field not found: " + field_path);
    }
    if (field->type != "array") {
        throw std::runtime_error("Field is not an array: " + field_path);
    }
    field->array_length = length;
    field->element_type = element_type;
    field->element_size = element_size;
    field->size = length * element_size;
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::SetFieldAlignment(const std::string& field_path, size_t alignment) {
    Field* field = FindField(field_path, fields_);
    if (!field) {
        throw std::runtime_error("Field not found: " + field_path);
    }
    if (alignment == 0) {
        throw std::invalid_argument("Invalid alignment value");
    }
    field->alignment = alignment;
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::RemoveField(const std::string& field_path) {
    auto dot_pos = field_path.find('.');
    if (dot_pos == std::string::npos) {
        auto it = std::find_if(fields_.begin(), fields_.end(),
                               [&](const Field& f) { return f.name == field_path; });
        if (it == fields_.end()) {
            throw std::runtime_error("Field not found: " + field_path);
        }
        fields_.erase(it);
        CalculatePaddingAndOffsets(fields_, total_size_);
    } else {
        std::string parent_path = field_path.substr(0, dot_pos);
        std::string field_name = field_path.substr(dot_pos + 1);
        Field* parent = FindField(parent_path, fields_);
        if (!parent) {
            throw std::runtime_error("Parent field not found: " + parent_path);
        }
        auto it = std::find_if(parent->sub_fields.begin(), parent->sub_fields.end(),
                               [&](const Field& f) { return f.name == field_name; });
        if (it == parent->sub_fields.end()) {
            throw std::runtime_error("Sub-field not found: " + field_name);
        }
        parent->sub_fields.erase(it);
        CalculatePaddingAndOffsets(parent->sub_fields, parent->size);
        CalculatePaddingAndOffsets(fields_, total_size_);
    }
}

void ISchema::UpdateField(const std::string& field_path,
                          const std::map<std::string, std::any>& updates) {
    Field* field = FindField(field_path, fields_);
    if (!field) {
        throw std::runtime_error("Field not found: " + field_path);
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
            throw std::runtime_error("Invalid update type for field: " + field_path);
        }
    }
    CalculatePaddingAndOffsets(fields_, total_size_);
}

ISchema ISchema::CloneSchema() const {
    ISchema new_schema;
    new_schema.version_ = version_;
    new_schema.total_size_ = total_size_;
    new_schema.alignment_ = alignment_;
    new_schema.endianness_ = endianness_;
    new_schema.is_valid_ = is_valid_;
    new_schema.fields_ = fields_;
    return new_schema;
}

void ISchema::MergeSchema(const ISchema& other) {
    for (const auto& field : other.fields_) {
        auto it = std::find_if(fields_.begin(), fields_.end(),
                               [&](const Field& f) { return f.name == field.name; });
        if (it != fields_.end()) {
            throw std::runtime_error("Field already exists: " + field.name);
        }
        fields_.push_back(field);
    }
    CalculatePaddingAndOffsets(fields_, total_size_);
}

bool ISchema::ValidateSchema(std::string& error_message) const {
    size_t current_offset = 0;
    for (const auto& field : fields_) {
        // Check offset alignment
        if (field.offset != current_offset) {
            error_message = "Offset mismatch for field: " + field.name;
            return false;
        }
        if (field.offset % field.alignment != 0) {
            error_message = "Alignment violation for field: " + field.name;
            return false;
        }
        // Validate struct fields
        if (field.type == "struct") {
            size_t struct_size = 0;
            for (const auto& sub_field : field.sub_fields) {
                if (sub_field.offset % sub_field.alignment != 0) {
                    error_message = "Alignment violation for sub-field: " + sub_field.name;
                    return false;
                }
                struct_size += sub_field.size;
                size_t padding = (sub_field.alignment - (struct_size % sub_field.alignment)) % sub_field.alignment;
                struct_size += padding;
            }
            if (struct_size != field.size) {
                error_message = "Size mismatch for struct: " + field.name;
                return false;
            }
        }
        // Validate array fields
        if (field.type == "array" && (field.size != field.array_length * field.element_size)) {
            error_message = "Array size mismatch for field: " + field.name;
            return false;
        }
        // Validate enum values
        if (field.type == "enum" && !field.enum_values.empty()) {
            std::set<int> unique_values;
            for (const auto& [name, value] : field.enum_values) {
                if (name.empty()) {
                    error_message = "Empty enum name for field: " + field.name;
                    return false;
                }
                if (!unique_values.insert(value).second) {
                    error_message = "Duplicate enum value for field: " + field.name;
                    return false;
                }
            }
        }
        // Validate validation_rules
        for (const auto& [key, value] : field.validation_rules) {
            if (key == "min_value" || key == "max_value") {
                if (value.type() != typeid(int) && value.type() != typeid(double)) {
                    error_message = "Invalid type for " + key + " in field: " + field.name;
                    return false;
                }
            } else if (key == "required" && value.type() != typeid(bool)) {
                error_message = "Invalid type for required in field: " + field.name;
                return false;
            }
        }
        current_offset += field.size;
        current_offset += (field.alignment - (current_offset % field.alignment)) % field.alignment;
    }
    if (current_offset != total_size_) {
        error_message = "Total size mismatch";
        return false;
    }
    return true;
}

std::string ISchema::ExportToJson() const {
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
        if (!field.sub_fields.empty()) {
            field_json["sub_fields"] = json::array();
            for (const auto& sub_field : field.sub_fields) {
                json sub_field_json;
                sub_field_json["name"] = sub_field.name;
                sub_field_json["type"] = sub_field.type;
                sub_field_json["offset"] = sub_field.offset;
                sub_field_json["size"] = sub_field.size;
                sub_field_json["alignment"] = sub_field.alignment;
                json sub_validation_rules_json;
                for (const auto& [key, value] : sub_field.validation_rules) {
                    if (value.type() == typeid(int)) {
                        sub_validation_rules_json[key] = std::any_cast<int>(value);
                    } else if (value.type() == typeid(double)) {
                        sub_validation_rules_json[key] = std::any_cast<double>(value);
                    } else if (value.type() == typeid(bool)) {
                        sub_validation_rules_json[key] = std::any_cast<bool>(value);
                    } else if (value.type() == typeid(std::string)) {
                        sub_validation_rules_json[key] = std::any_cast<std::string>(value);
                    } else if (value.type() == typeid(std::vector<std::string>)) {
                        sub_validation_rules_json[key] = std::any_cast<std::vector<std::string>>(value);
                    }
                }
                sub_field_json["validation_rules"] = sub_validation_rules_json;
                field_json["sub_fields"].push_back(sub_field_json);
            }
        }
        if (!field.enum_values.empty()) {
            field_json["enum_values"] = json::array();
            for (const auto& [name, value] : field.enum_values) {
                field_json["enum_values"].push_back({{"name", name}, {"value", value}});
            }
        }
        if (field.type == "array") {
            field_json["element_type"] = field.element_type;
            field_json["element_size"] = field.element_size;
            field_json["array_length"] = field.array_length;
        }
        j["fields"].push_back(field_json);
    }
    return j.dump();
}

void ISchema::ImportFromJson(const std::string& json_str) {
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
            if (field_json.contains("sub_fields")) {
                for (const auto& sub_field_json : field_json["sub_fields"]) {
                    Field sub_field;
                    sub_field.name = sub_field_json["name"].get<std::string>();
                    sub_field.type = sub_field_json["type"].get<std::string>();
                    sub_field.offset = sub_field_json["offset"].get<size_t>();
                    sub_field.size = sub_field_json["size"].get<size_t>();
                    sub_field.alignment = sub_field_json["alignment"].get<size_t>();
                    if (sub_field_json.contains("validation_rules")) {
                        for (auto it = sub_field_json["validation_rules"].begin(); it != sub_field_json["validation_rules"].end(); ++it) {
                            if (it.value().is_number_integer()) {
                                sub_field.validation_rules[it.key()] = it.value().get<int>();
                            } else if (it.value().is_number_float()) {
                                sub_field.validation_rules[it.key()] = it.value().get<double>();
                            } else if (it.value().is_boolean()) {
                                sub_field.validation_rules[it.key()] = it.value().get<bool>();
                            } else if (it.value().is_string()) {
                                sub_field.validation_rules[it.key()] = it.value().get<std::string>();
                            } else if (it.value().is_array()) {
                                sub_field.validation_rules[it.key()] = it.value().get<std::vector<std::string>>();
                            }
                        }
                    }
                    field.sub_fields.push_back(sub_field);
                }
            }
            if (field_json.contains("enum_values")) {
                for (const auto& ev : field_json["enum_values"]) {
                    field.enum_values.emplace_back(ev["name"].get<std::string>(), ev["value"].get<int>());
                }
            }
            if (field.type == "array") {
                field.element_type = field_json["element_type"].get<std::string>();
                field.element_size = field_json["element_size"].get<size_t>();
                field.array_length = field_json["array_length"].get<size_t>();
            }
            fields_.push_back(field);
        }
    } catch (const json::exception& e) {
        throw std::runtime_error("Failed to parse JSON schema: " + std::string(e.what()));
    }
}

ISchema::Field* ISchema::FindField(const std::string& path, std::vector<Field>& fields) {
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

const ISchema::Field* ISchema::FindField(const std::string& path, const std::vector<Field>& fields) const {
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

void ISchema::CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset) const {
    size_t offset = 0;
    for (auto& field : fields) {
        offset += (field.alignment - (offset % field.alignment)) % field.alignment;
        field.offset = offset;
        offset += field.size;
        if (field.type == "struct") {
            CalculatePaddingAndOffsets(field.sub_fields, field.size);
        }
    }
    current_offset = offset;
    current_offset += (alignment_ - (current_offset % alignment_)) % alignment_;
}




























/*


#include "ISchema.hpp"



#include <algorithm>
#include <cstring>

void ISchema::CreateSchema(const std::string& version) {
    version_ = version;
    total_size_ = 0;
    alignment_ = 8;
    endianness_ = "little";
    is_valid_ = true;
    fields_.clear();
}

void ISchema::AddField(const std::string& name, const std::string& type, size_t size,
                       const std::map<std::string, std::any>& validation_rules,
                       size_t alignment) {
    Field field;
    field.name = name;
    field.type = type;
    field.size = size;
    field.alignment = alignment;
    field.validation_rules = validation_rules;
    field.offset = 0;
    fields_.push_back(field);
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::AddSubField(const std::string& parent_path, const std::string& name,
                          const std::string& type, size_t size,
                          const std::map<std::string, std::any>& validation_rules,
                          size_t alignment) {
    Field* parent = FindField(parent_path, fields_);
    if (!parent || parent->type != "struct") {
        is_valid_ = false;
        return;
    }
    Field field;
    field.name = name;
    field.type = type;
    field.size = size;
    field.alignment = alignment;
    field.validation_rules = validation_rules;
    field.offset = 0;
    parent->sub_fields.push_back(field);
    CalculatePaddingAndOffsets(parent->sub_fields, parent->size);
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::SetEnumValues(const std::string& field_path,
                            const std::vector<std::pair<std::string, int>>& values) {
    Field* field = FindField(field_path, fields_);
    if (!field || field->type != "enum") {
        is_valid_ = false;
        return;
    }
    field->enum_values = values;
}

void ISchema::SetArrayLength(const std::string& field_path, size_t length,
                             const std::string& element_type, size_t element_size) {
    Field* field = FindField(field_path, fields_);
    if (!field || field->type != "array") {
        is_valid_ = false;
        return;
    }
    field->array_length = length;
    field->element_type = element_type;
    field->element_size = element_size;
    field->size = length * element_size;
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::SetFieldAlignment(const std::string& field_path, size_t alignment) {
    Field* field = FindField(field_path, fields_);
    if (!field) {
        is_valid_ = false;
        return;
    }
    field->alignment = alignment;
    CalculatePaddingAndOffsets(fields_, total_size_);
}

void ISchema::RemoveField(const std::string& field_path) {
    auto dot_pos = field_path.find('.');
    if (dot_pos == std::string::npos) {
        auto it = std::find_if(fields_.begin(), fields_.end(),
                               [&](const Field& f) { return f.name == field_path; });
        if (it != fields_.end()) {
            fields_.erase(it);
            CalculatePaddingAndOffsets(fields_, total_size_);
        } else {
            is_valid_ = false;
        }
    } else {
        std::string parent_path = field_path.substr(0, dot_pos);
        std::string field_name = field_path.substr(dot_pos + 1);
        Field* parent = FindField(parent_path, fields_);
        if (parent) {
            auto it = std::find_if(parent->sub_fields.begin(), parent->sub_fields.end(),
                                   [&](const Field& f) { return f.name == field_name; });
            if (it != parent->sub_fields.end()) {
                parent->sub_fields.erase(it);
                CalculatePaddingAndOffsets(parent->sub_fields, parent->size);
                CalculatePaddingAndOffsets(fields_, total_size_);
            } else {
                is_valid_ = false;
            }
        } else {
            is_valid_ = false;
        }
    }
}

void ISchema::UpdateField(const std::string& field_path,
                          const std::map<std::string, std::any>& updates) {
    Field* field = FindField(field_path, fields_);
    if (!field) {
        is_valid_ = false;
        return;
    }
    for (const auto& [key, value] : updates) {
        if (key == "validation_rules") {
            field->validation_rules = std::any_cast<std::map<std::string, std::any>>(value);
        } else if (key == "type") {
            field->type = std::any_cast<std::string>(value);
        } else if (key == "size") {
            field->size = std::any_cast<size_t>(value);
        } else if (key == "alignment") {
            field->alignment = std::any_cast<size_t>(value);
        }
    }
    CalculatePaddingAndOffsets(fields_, total_size_);
}

ISchema ISchema::CloneSchema() const {
    ISchema new_schema;
    new_schema.version_ = version_;
    new_schema.total_size_ = total_size_;
    new_schema.alignment_ = alignment_;
    new_schema.endianness_ = endianness_;
    new_schema.is_valid_ = is_valid_;
    new_schema.fields_ = fields_;
    return new_schema;
}

void ISchema::MergeSchema(const ISchema& other) {
    for (const auto& field : other.fields_) {
        auto it = std::find_if(fields_.begin(), fields_.end(),
                               [&](const Field& f) { return f.name == field.name; });
        if (it == fields_.end()) {
            fields_.push_back(field);
        } else {
            is_valid_ = false;
            return;
        }
    }
    CalculatePaddingAndOffsets(fields_, total_size_);
}

bool ISchema::ValidateSchema(std::string& error_message) const {
    size_t current_offset = 0;
    for (const auto& field : fields_) {
        if (field.offset != current_offset) {
            error_message = "Offset mismatch for field: " + field.name;
            return false;
        }
        if (field.offset % field.alignment != 0) {
            error_message = "Alignment violation for field: " + field.name;
            return false;
        }
        if (field.type == "struct") {
            size_t struct_size = 0;
            for (const auto& sub_field : field.sub_fields) {
                if (sub_field.offset % sub_field.alignment != 0) {
                    error_message = "Alignment violation for sub-field: " + sub_field.name;
                    return false;
                }
                struct_size += sub_field.size;
                size_t padding = (sub_field.alignment - (struct_size % sub_field.alignment)) % sub_field.alignment;
                struct_size += padding;
            }
            if (struct_size != field.size) {
                error_message = "Size mismatch for struct: " + field.name;
                return false;
            }
        }
        if (field.type == "array" && (field.size != field.array_length * field.element_size)) {
            error_message = "Array size mismatch for field: " + field.name;
            return false;
        }
        current_offset += field.size;
        current_offset += (field.alignment - (current_offset % field.alignment)) % field.alignment;
    }
    if (current_offset != total_size_) {
        error_message = "Total size mismatch";
        return false;
    }
    return true;
}

std::string ISchema::ExportToJson() const {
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
        // Manually serialize validation_rules due to std::any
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
            // Add more type checks here if other types are expected in validation_rules
        }
        field_json["validation_rules"] = validation_rules_json;
        if (!field.sub_fields.empty()) {
            field_json["sub_fields"] = json::array();
            for (const auto& sub_field : field.sub_fields) {
                json sub_field_json;
                sub_field_json["name"] = sub_field.name;
                sub_field_json["type"] = sub_field.type;
                sub_field_json["offset"] = sub_field.offset;
                sub_field_json["size"] = sub_field.size;
                sub_field_json["alignment"] = sub_field.alignment;
                // Manually serialize validation_rules due to std::any
                json sub_validation_rules_json;
                for (const auto& [key, value] : sub_field.validation_rules) {
                    if (value.type() == typeid(int)) {
                        sub_validation_rules_json[key] = std::any_cast<int>(value);
                    } else if (value.type() == typeid(double)) {
                        sub_validation_rules_json[key] = std::any_cast<double>(value);
                    } else if (value.type() == typeid(bool)) {
                        sub_validation_rules_json[key] = std::any_cast<bool>(value);
                    } else if (value.type() == typeid(std::string)) {
                        sub_validation_rules_json[key] = std::any_cast<std::string>(value);
                    } else if (value.type() == typeid(std::vector<std::string>)) {
                        sub_validation_rules_json[key] = std::any_cast<std::vector<std::string>>(value);
                    }
                    // Add more type checks here if other types are expected in validation_rules
                }
                sub_field_json["validation_rules"] = sub_validation_rules_json;
                field_json["sub_fields"].push_back(sub_field_json);
            }
        }
        if (!field.enum_values.empty()) {
            field_json["enum_values"] = json::array();
            for (const auto& [name, value] : field.enum_values) {
                field_json["enum_values"].push_back({{"name", name}, {"value", value}});
            }
        }
        if (field.type == "array") {
            field_json["element_type"] = field.element_type;
            field_json["element_size"] = field.element_size;
            field_json["array_length"] = field.array_length;
        }
        j["fields"].push_back(field_json);
    }
    return j.dump();
}

void ISchema::ImportFromJson(const std::string& json_str) {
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
        // Manually deserialize validation_rules due to std::any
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
                    // Assuming array of strings for simplicity, extend as needed
                    field.validation_rules[it.key()] = it.value().get<std::vector<std::string>>();
                }
                // Add more type checks here if other types are expected in validation_rules
            }
        }
        if (field_json.contains("sub_fields")) {
            for (const auto& sub_field_json : field_json["sub_fields"]) {
                Field sub_field;
                sub_field.name = sub_field_json["name"].get<std::string>();
                sub_field.type = sub_field_json["type"].get<std::string>();
                sub_field.offset = sub_field_json["offset"].get<size_t>();
                sub_field.size = sub_field_json["size"].get<size_t>();
                sub_field.alignment = sub_field_json["alignment"].get<size_t>();
                sub_field.validation_rules = sub_field_json["validation_rules"].get<std::map<std::string, std::any>>();
                field.sub_fields.push_back(sub_field);
            }
        }
        if (field_json.contains("enum_values")) {
            for (const auto& ev : field_json["enum_values"]) {
                field.enum_values.emplace_back(ev["name"].get<std::string>(), ev["value"].get<int>());
            }
        }
        if (field.type == "array") {
            field.element_type = field_json["element_type"].get<std::string>();
            field.element_size = field_json["element_size"].get<size_t>();
            field.array_length = field_json["array_length"].get<size_t>();
        }
        fields_.push_back(field);
    }
}

ISchema::Field* ISchema::FindField(const std::string& path, std::vector<Field>& fields) {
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

const ISchema::Field* ISchema::FindField(const std::string& path, const std::vector<Field>& fields) const {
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

void ISchema::CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset) const {
    size_t offset = 0;
    for (auto& field : fields) {
        offset += (field.alignment - (offset % field.alignment)) % field.alignment;
        field.offset = offset;
        offset += field.size;
        if (field.type == "struct") {
            CalculatePaddingAndOffsets(field.sub_fields, field.size);
        }
    }
    current_offset = offset;
    current_offset += (alignment_ - (current_offset % alignment_)) % alignment_;
}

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

















