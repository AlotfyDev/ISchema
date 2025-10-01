# Schema Framework Architecture Guide

## Overview

The refactored Schema Framework follows a **3-layer architecture** that separates concerns for maximum testability, reusability, and maintainability:

1. **POD Layer**: Pure data structures (Plain Old Data)
2. **Toolbox Layer**: Static stateless methods with pure logic
3. **Stateful Layer**: Objects that internally use toolbox methods

## Architecture Principles

### 🎯 Core Philosophy
- **Testability First**: Pure functions are easily unit testable
- **Reusability**: Toolbox methods work in any context
- **Performance**: No virtual function overhead in core operations
- **Thread Safety**: Stateless methods are inherently thread-safe
- **Maintainability**: Clear separation of data, logic, and state

### 🚫 Strict Prohibitions
- ❌ **No logic in POD structs** - Data only, no methods
- ❌ **No state in toolbox classes** - Pure functions only
- ❌ **No direct data manipulation** - Always use toolbox methods
- ❌ **No virtual methods in toolbox** - Direct static calls only

### 🎛️ Three-Level Usage Pattern

#### **Level 1: Schema Definition** 🏗️
**Where**: Framework initialization, schema design phase
**Purpose**: Define and configure schema structures
**Components**: Schema definitions, type mappings, validation rules
```cpp
// ✅ CORRECT: Schema definition level
auto& registry = SchemaRegistry::GetGlobalRegistry();
auto& config_manager = GetGlobalSchemaConfigurationManager();

// Define schema structure
SchemaInfo info = {
    "TickDataSchema",
    "2.0",
    "little",
    8,
    true,
    "High-performance tick data schema"
};

registry.registerSchema("TickData", info);
```

#### **Level 2: Application Setup** ⚙️
**Where**: Application components that need schema functionality
**Purpose**: Get configured schema instances for consumption
**Components**: Schema instances, application-specific configuration
```cpp
// ✅ CORRECT: Application setup level
class TradingEngine {
private:
    std::shared_ptr<ISchemaV2> tick_schema_;
    std::shared_ptr<ISchemaV2> order_schema_;

public:
    TradingEngine() {
        // Get pre-configured schemas
        auto& manager = SchemaManagerV2::GetInstance();
        tick_schema_ = manager.getSchema("TickData");
        order_schema_ = manager.getSchema("OrderData");
    }
};
```

#### **Level 3: Runtime Usage** 📝
**Where**: Actual data processing operations during runtime
**Purpose**: Use schemas with minimal overhead
**Components**: Simple schema method calls
```cpp
// ✅ CORRECT: Runtime usage level
void TradingEngine::ProcessTickData(const TickData& tick) {
    // Simple, fast schema operations
    if (tick_schema_->validateFieldValue("price", tick.price)) {
        // Process valid tick data
        size_t offset = tick_schema_->getFieldOffset("timestamp");
        // Direct memory access for performance
    }
}
```

### 🚫 Incorrect Usage Patterns
```cpp
// ❌ WRONG: Schema creation in data processing
void ProcessTickData(const TickData& tick) {
    auto schema = SchemaV2::createFromJson("schema.json");  // Schema creation in processing!
    auto registry = SchemaRegistry::initialize();           // Initialization in processing!
    schema->addField("price", "double", 8);                 // Schema modification in processing!
    // Mixed levels!
}

// ❌ WRONG: Heavy operations in schema usage
void ProcessTickData(const TickData& tick) {
    auto& manager = SchemaManagerV2::GetInstance();         // Heavy operation in usage!
    auto schema = manager.createCustomSchema("Temp");       // Heavy operation in usage!
    schema->addField("temp", "double", 8);                  // Schema building in usage!
}
```

## Layer Definitions

### Layer 1: POD (Plain Old Data) Structures

#### Purpose
- Store data only (no logic)
- Compatible with shared memory and serialization
- Fixed-size for predictable memory layout
- No methods, no virtual functions

#### Coding Standards
```cpp
// ✅ CORRECT: Pure data structure
struct FieldData {
    char name[128];           // Fixed size for shared memory
    char type[32];            // Fixed size for shared memory
    size_t offset;            // Data only
    size_t size;              // Data only
    size_t alignment;         // Data only
    // No methods allowed!
};

// ✅ CORRECT: Simple data container
struct SchemaInfoData {
    char name[256];           // Schema identifier
    char version[16];         // Version string
    char endianness[8];       // "little" or "big"
    size_t alignment;         // Memory alignment
    size_t total_size;        // Total schema size
    bool is_valid;            // Validation flag
    // No methods allowed!
};

// ❌ INCORRECT: Methods in POD struct
struct BadFieldData {
    char name[128];
    size_t getOffset() const { return offset; }  // VIOLATION!
};
```

#### File Organization
- `structs/[Component]Data.hpp` - Pure data structures
- No implementation files needed for POD structs

### Layer 2: Toolbox Classes (Static Methods)

#### Purpose
- Pure logic without state
- Static methods only
- No instance variables or hard-coded values
- Thread-safe by design
- All behavior controlled by parameters

#### Coding Standards
```cpp
// ✅ CORRECT: Pure toolbox class with no hard-coded values
class SchemaToolbox {
private:
    // Only static variables for shared state (counters, etc.)
    static std::atomic<size_t> schema_counter_;

public:
    // Pure functions - same input = same output, no hard-coded behavior
    static size_t CalculateOptimalOffset(const std::vector<Field>& previous_fields,
                                        size_t alignment) {
        size_t current_offset = 0;
        for (const auto& field : previous_fields) {
            current_offset += field.size;
        }
        return (current_offset + alignment - 1) & ~(alignment - 1);
    }

    static bool ValidateFieldType(const std::string& type) {
        static const std::unordered_set<std::string> valid_types = {
            "int8", "int16", "int32", "int64",
            "uint8", "uint16", "uint32", "uint64",
            "float", "double", "char", "bool"
        };
        return valid_types.count(type) > 0;
    }

    static std::string FieldToJson(const Field& field,
                                   const std::string& format = "compact") {
        // Format controlled by parameter, not hard-coded
        std::ostringstream oss;
        if (format == "compact") {
            oss << "{\"name\":\"" << field.name << "\",\"type\":\"" << field.type << "\"}";
        } else {
            oss << "{\n  \"name\": \"" << field.name << "\",\n  \"type\": \"" << field.type << "\"\n}";
        }
        return oss.str();
    }

    // Factory methods with all behavior controlled by parameters
    static Field CreateField(const std::string& name,
                           const std::string& type,
                           size_t size,
                           const std::map<std::string, std::any>& validation_rules = {},
                           size_t alignment = 1) {
        Field field;
        strncpy_s(field.name, name.c_str(), sizeof(field.name) - 1);
        strncpy_s(field.type, type.c_str(), sizeof(field.type) - 1);
        field.size = size;
        field.alignment = alignment;
        field.offset = 0;  // Calculated later
        // All fields populated based on parameters
        return field;
    }

    // ❌ NEVER DO THIS:
    // SchemaToolbox toolbox;                    // No instances!
    // int instance_var_;                        // No instance variables!
    // virtual size_t calculateOffset();         // No virtual methods!
    // static std::string format = "{}";         // No hard-coded format strings!
    // static const size_t MAX_SIZE = 1024;      // No hard-coded constants!
};
```

#### File Organization
- `toolbox/[Component]Toolbox.hpp` - Toolbox class declarations
- `toolbox/[Component]Toolbox.cpp` - Toolbox implementations
- `toolbox/[Operation]Toolbox.hpp` - Specialized operation toolboxes

### Layer 3: Stateful Objects

#### Purpose
- Manage state and lifecycle
- Internally use toolbox methods
- Provide object-oriented interface
- Handle resource management

#### Coding Standards
```cpp
// ✅ CORRECT: Stateful object using toolbox internally
class StatefulSchema : public ISchemaV2 {
private:
    SchemaInfo schema_info_;           // POD data only
    std::vector<Field> fields_;        // Collection of POD data

public:
    StatefulSchema() {
        // Initialize with defaults using toolbox
        schema_info_ = SchemaToolbox::CreateDefaultSchemaInfo();
    }

    // Public interface uses toolbox internally
    size_t getFieldOffset(const std::string& field_name) const override {
        return SchemaToolbox::CalculateFieldOffset(fields_, field_name);
    }

    bool addField(const std::string& name, const std::string& type, size_t size) override {
        if (!SchemaToolbox::ValidateFieldType(type)) {
            return false;
        }

        Field field = SchemaToolbox::CreateField(name, type, size);
        size_t offset = SchemaToolbox::CalculateOptimalOffset(fields_, field.alignment);
        field.offset = offset;

        fields_.push_back(field);
        return true;
    }

    std::string serializeToJson() const override {
        return SchemaToolbox::SchemaToJson(fields_, schema_info_.version,
                                          schema_info_.endianness, schema_info_.alignment);
    }

    // ❌ NEVER DO THIS:
    // static size_t CalculateOffset();          // Logic should be in toolbox
    // size_t ValidateField();                   // Should use toolbox
};
```

#### File Organization
- `stateful/[Component].hpp` - Stateful class declarations
- `stateful/[Component].cpp` - Stateful class implementations
- `managers/[Component]Manager.hpp` - Collection and lifecycle management

## Implementation Patterns

### Factory Pattern with Toolbox
```cpp
// Creating objects using toolbox
Field field = Field::Create(
    SchemaToolbox::CreateField("price", "double", 8)
);

// Or using toolbox directly
Field field = SchemaToolbox::CreateField("price", "double", 8);
```

### Builder Pattern for Complex Schemas
```cpp
class SchemaBuilder {
private:
    std::vector<Field> fields_;
    SchemaInfo info_;

public:
    SchemaBuilder& setName(const std::string& name) {
        strncpy_s(info_.name, name.c_str(), sizeof(info_.name) - 1);
        return *this;
    }

    SchemaBuilder& addField(const std::string& name, const std::string& type, size_t size) {
        Field field = SchemaToolbox::CreateField(name, type, size);
        size_t offset = SchemaToolbox::CalculateOptimalOffset(fields_, 8);
        field.offset = offset;
        fields_.push_back(field);
        return *this;
    }

    std::unique_ptr<ISchemaV2> build() const {
        auto schema = std::make_unique<StatefulSchema>();
        schema->SetSchemaInfo(info_);
        for (const auto& field : fields_) {
            schema->AddField(field);
        }
        return schema;
    }
};

// Usage
auto schema = SchemaBuilder()
    .setName("TickData")
    .addField("time", "int64", 8)
    .addField("price", "double", 8)
    .addField("volume", "int64", 8)
    .build();
```

### Strategy Pattern for Validation
```cpp
// Different validation strategies using toolbox
class ValidationStrategy {
public:
    virtual bool validate(const std::any& value, const Field& field) = 0;
    virtual ~ValidationStrategy() = default;
};

class RangeValidation : public ValidationStrategy {
public:
    bool validate(const std::any& value, const Field& field) override {
        return SchemaToolbox::ValidateFieldRange(value, field);
    }
};

class TypeValidation : public ValidationStrategy {
public:
    bool validate(const std::any& value, const Field& field) override {
        return SchemaToolbox::ValidateFieldType(value, field);
    }
};
```

## Testing Strategy

### Toolbox Testing (Unit Tests)
```cpp
TEST(SchemaToolboxTest, CalculateOptimalOffset) {
    std::vector<Field> fields;
    Field field1 = SchemaToolbox::CreateField("test1", "int32", 4);
    fields.push_back(field1);

    size_t offset = SchemaToolbox::CalculateOptimalOffset(fields, 8);
    EXPECT_EQ(offset, 8);  // Should be aligned to 8 bytes
}

TEST(SchemaToolboxTest, ValidateFieldType) {
    EXPECT_TRUE(SchemaToolbox::ValidateFieldType("int64"));
    EXPECT_TRUE(SchemaToolbox::ValidateFieldType("double"));
    EXPECT_FALSE(SchemaToolbox::ValidateFieldType("invalid_type"));
}

TEST(SchemaToolboxTest, FieldToJson) {
    Field field = SchemaToolbox::CreateField("price", "double", 8);
    std::string json = SchemaToolbox::FieldToJson(field, "compact");

    EXPECT_NE(json.find("price"), std::string::npos);
    EXPECT_NE(json.find("double"), std::string::npos);
}
```

### Stateful Object Testing (Integration Tests)
```cpp
TEST(StatefulSchemaTest, AddFieldAndGetOffset) {
    StatefulSchema schema;

    bool added = schema.addField("price", "double", 8);
    EXPECT_TRUE(added);

    size_t offset = schema.getFieldOffset("price");
    EXPECT_EQ(offset, 0);  // First field should be at offset 0
}

TEST(StatefulSchemaTest, SerializeToJson) {
    StatefulSchema schema;
    schema.addField("time", "int64", 8);
    schema.addField("price", "double", 8);

    std::string json = schema.serializeToJson();
    EXPECT_NE(json.length(), 0);
    EXPECT_NE(json.find("time"), std::string::npos);
    EXPECT_NE(json.find("price"), std::string::npos);
}
```

## Performance Considerations

### Toolbox Performance Benefits
- **No virtual calls**: Direct static method invocation
- **Better inlining**: Static methods can be inlined more aggressively
- **No this pointer**: Less register pressure
- **Cache friendly**: No object instances to cache

### Memory Layout Optimization
```cpp
// POD structs for optimal memory layout
struct OptimizedSchemaData {
    char name[256];           // Fixed size for shared memory
    size_t field_count;       // 8 bytes
    size_t total_size;        // 8 bytes
    Field fields[100];        // Fixed array for shared memory
    // Total: predictable size, no padding issues
};
```

## Migration Guide

### From Object-Oriented to Toolbox Pattern

#### Before (Object-Oriented)
```cpp
// ❌ OLD WAY: Logic mixed with data
class Schema {
    std::string name_;
    std::vector<Field> fields_;

public:
    size_t calculateOffset(const std::string& field_name) {
        // Logic in object method
        size_t offset = 0;
        for (const auto& field : fields_) {
            if (field.name == field_name) break;
            offset += field.size;
        }
        return offset;
    }

    bool validate() const {
        // State-dependent validation
        return !fields_.empty() && !name_.empty();
    }
};
```

#### After (Toolbox Pattern)
```cpp
// ✅ NEW WAY: Separated concerns
struct SchemaData {  // Pure data
    char name[256];
    size_t field_count;
    Field fields[100];
};

class SchemaToolbox {  // Pure logic
    static size_t CalculateFieldOffset(const std::vector<Field>& fields,
                                      const std::string& field_name);
    static bool ValidateSchema(const SchemaData& data);
    static std::string SchemaToJson(const SchemaData& data);
};

class StatefulSchema {  // Stateful object
    SchemaData data_;
public:
    StatefulSchema(const std::string& name) {
        strncpy_s(data_.name, name.c_str(), sizeof(data_.name) - 1);
    }

    size_t getFieldOffset(const std::string& field_name) const {
        return SchemaToolbox::CalculateFieldOffset(
            std::vector<Field>(data_.fields, data_.fields + data_.field_count),
            field_name);
    }

    std::string serializeToJson() const {
        return SchemaToolbox::SchemaToJson(data_);
    }
};
```

## Best Practices

### Toolbox Design
1. **Single Responsibility**: Each toolbox class handles one concern
2. **Pure Functions**: Same input always produces same output
3. **No Side Effects**: Toolbox methods don't modify global state (except for counters)
4. **Thread Safe**: Stateless methods are inherently thread-safe
5. **Well Tested**: High test coverage for all toolbox methods

### Stateful Object Design
1. **Composition Over Inheritance**: Use toolbox internally, not inheritance
2. **RAII Compliance**: Proper resource management
3. **Const Correctness**: Use const methods where possible
4. **Exception Safety**: Strong exception guarantee
5. **Performance Conscious**: Minimal overhead over toolbox usage

### General Guidelines
1. **Prefer Toolbox**: Use toolbox methods for all logic operations
2. **Immutable Data**: Treat POD structs as immutable where possible
3. **Factory Methods**: Use toolbox factory methods for object creation
4. **Validation**: Always validate using toolbox before using data
5. **Documentation**: Document the layer each class belongs to

## Codebase Organization Principles

### 📁 Implementation Structure
```
SchemaFramework/
├── src/                          # Core implementation
│   ├── structs/                  # Layer 1: Data structures only
│   ├── toolbox/                  # Layer 2: Pure logic only
│   ├── stateful/                 # Layer 3: State management
│   ├── managers/                 # Coordination layer
│   ├── adapters/                 # Migration and compatibility
│   └── utils/                    # Utility classes
├── wrappers/                     # Multi-language bindings
├── docs/                         # Documentation
└── [config files]               # Configuration templates
```

### 🔗 Dependency Flow
```
Configuration Files → Managers → Stateful Objects → Toolbox → POD Structs
                                 ↓
                           Enhanced Schema → External APIs
```

### 📊 Layer Responsibilities

#### **POD Structs Layer** (Pure Data)
```cpp
// ✅ Only data, no behavior
struct FieldData {
    char name[128];           // Data only
    char type[32];            // Data only
    size_t offset;            // Data only
    // No methods!
};
```

#### **Toolbox Layer** (Pure Logic)
```cpp
// ✅ Only logic, no state, no hard-coded values
class SchemaToolbox {
public:
    static size_t CalculateOffset(const std::vector<Field>& fields,
                                 size_t alignment);  // Pure logic
    static bool ValidateField(const Field& field);     // Pure logic
    static std::string ToJson(const Field& field,
                             const std::string& format);  // Parameter-driven
};
```

#### **Stateful Layer** (State + Toolbox Usage)
```cpp
// ✅ State management using toolbox
class StatefulSchema {
private:
    std::vector<Field> fields_;  // State
public:
    size_t getFieldOffset(const std::string& name) const {
        return SchemaToolbox::CalculateOffset(fields_, 8);  // Uses toolbox
    }
};
```

#### **Manager Layer** (Coordination)
```cpp
// ✅ Coordinates multiple components
class SchemaManagerV2 {
public:
    std::shared_ptr<ISchemaV2> getSchema(const std::string& name) {
        // Coordinates schema creation and registration
        return SchemaToolbox::CreateSchema(name);
    }
};
```

## File Structure

```
SchemaFramework/
├── 📁 docs/                                    # Documentation and guides
│   ├── ARCHITECTURE_GUIDE.md                   # Complete architecture documentation
│   ├── DEVELOPMENT_PLAN.md                     # Comprehensive development roadmap
│   └── FILE_STRUCTURE.md                       # Complete file structure overview
│
├── 📁 src/                                     # Source code directory
│   ├── 📁 structs/                             # Layer 1: POD data structures
│   │   ├── FieldData.hpp                       # Core field data structures
│   │   ├── SchemaData.hpp                      # Schema information structures
│   │   ├── ValidationData.hpp                  # Validation rule structures
│   │   └── SharedMemoryData.hpp                # Interprocess communication data
│   │
│   ├── 📁 toolbox/                             # Layer 2: Static toolbox classes
│   │   ├── SchemaToolbox.hpp                   # Schema manipulation utilities
│   │   ├── FieldToolbox.hpp                    # Field operation utilities
│   │   ├── ValidationToolbox.hpp               # Validation logic utilities
│   │   ├── SerializationToolbox.hpp           # JSON conversion utilities
│   │   ├── MemoryToolbox.hpp                   # Memory layout utilities
│   │   └── SharedMemoryToolbox.hpp             # Interprocess memory utilities
│   │
│   ├── 📁 stateful/                            # Layer 3: Stateful wrapper classes
│   │   ├── StatefulSchema.hpp                  # Stateful schema wrapper
│   │   ├── SchemaV2.hpp                        # Updated concrete implementation
│   │   └── FieldMapper.hpp                     # Field mapping utilities
│   │
│   ├── 📁 managers/                            # Manager and coordinator classes
│   │   ├── SchemaManagerV2.hpp                 # Schema lifecycle management
│   │   ├── SchemaRegistry.hpp                  # Interprocess schema registry
│   │   └── CStructGenerator.hpp                # C-style struct generator
│   │
│   ├── 📁 adapters/                            # Migration and compatibility
│   │   └── SchemaAdapter.hpp                   # Legacy compatibility adapter
│   │
│   └── 📁 utils/                               # Utility and helper classes
│       └── SchemaUsageExample.hpp              # Usage examples and demos
│
├── 📄 ISchema.hpp                             # Legacy interface (backward compatibility)
├── 📄 ISchemaV2.hpp                           # New abstract interface
└── 📄 README.md                               # Updated project documentation
```

This architecture ensures the Schema Framework is maintainable, testable, and performant while providing clear separation of concerns and maximum reusability.