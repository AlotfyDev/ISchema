#ifndef __SCHEMA_HPP__
#define __SCHEMA_HPP__


#include "ISchema.hpp"
#include <string>
#include <vector>
#include <map>
#include <any>


class Schema : public ISchema {
private:
    std::string version_;
    size_t total_size_;
    size_t alignment_;
    std::string endianness_;
    bool is_valid_;
    std::vector<Field> fields_;

    void CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset);
    void CalculatePaddingAndOffsets(std::vector<Field>& fields, size_t& current_offset) const;

public:
    // Constructors
    Schema();
    Schema(const std::string& version);
    Schema(const Schema& other);
    Schema& operator=(const Schema& other);
    virtual ~Schema() = default;
    
    // Implementation of pure virtual methods
    std::string ExportToJson() const override;
    void ImportFromJson(const std::string& json_str) override;
    bool ValidateSchema(std::string& error_message) const override;
    const std::vector<Field>& GetFields() const override;
    size_t GetSize() const override;
    size_t GetAlignment() const override;
    const std::string& GetVersion() const override;
    const std::string& GetEndianness() const override;
    void SetEndianness(const std::string& endianness) override;
    bool IsValid() const override;
    
    // Implementation of virtual methods
    void AddField(const std::string& name, const std::string& type, size_t size,
                 const std::map<std::string, std::any>& validation_rules = {},
                 size_t alignment = 1) override;
    
    void AddSubField(const std::string& parent_path, const std::string& name,
                    const std::string& type, size_t size,
                    const std::map<std::string, std::any>& validation_rules = {},
                    size_t alignment = 1) override;
    
    void SetEnumValues(const std::string& field_path,
                      const std::vector<std::pair<std::string, int>>& values) override;
    
    void SetArrayLength(const std::string& field_path, size_t length,
                       const std::string& element_type, size_t element_size) override;
    
    void SetFieldAlignment(const std::string& field_path, size_t alignment) override;
    
    void RemoveField(const std::string& field_path) override;
    
    void UpdateField(const std::string& field_path,
                    const std::map<std::string, std::any>& updates) override;
    
    std::unique_ptr<ISchema> CloneSchema() const override;
    void MergeSchema(const ISchema& other) override;
    
    Field* FindField(const std::string& path, std::vector<Field>& fields) override;
    const Field* FindField(const std::string& path, const std::vector<Field>& fields) const override;
    
    // Implementation of additional utility methods
    const Field* GetField(const std::string& name) const override;
    Field* GetField(const std::string& name) override;
    bool HasField(const std::string& name) const override;
    size_t GetFieldSize(const std::string& name) const override;
    size_t GetFieldOffset(const std::string& name) const override;
    size_t GetFieldCount() const override;
    
    // Implementation of advanced utility methods
    std::string GetFieldType(const std::string& name) const override;
    const std::map<std::string, std::any>* GetFieldValidationRules(const std::string& name) const override;
    bool IsFieldValid(const std::string& name, const std::any& value) const override;
};




















#endif // __SCHEMA_HPP__