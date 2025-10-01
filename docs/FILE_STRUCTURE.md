# Schema Framework Complete File Structure

## Overview

This document provides a comprehensive overview of the complete file structure for the enhanced Schema Framework enterprise-grade schema management system.

## Repository Structure

```
SchemaFramework/
├── 📁 docs/                                    # Documentation and guides
│   ├── ARCHITECTURE_GUIDE.md                   # Complete architecture documentation
│   ├── DEVELOPMENT_PLAN.md                     # Comprehensive development roadmap
│   └── FILE_STRUCTURE.md                       # This file - complete file structure
│
├── 📁 src/                                     # Source code directory
│   ├── 📁 structs/                             # Layer 1: POD data structures
│   │   ├── FieldData.hpp                       # Core field data structures
│   │   ├── SchemaData.hpp                      # Schema information structures
│   │   ├── ValidationData.hpp                  # Validation rule structures
│   │   ├── SharedMemoryData.hpp                # Interprocess communication data
│   │   └── TypeMappingData.hpp                 # Type system data structures
│   │
│   ├── 📁 toolbox/                             # Layer 2: Static toolbox classes
│   │   ├── SchemaToolbox.hpp                   # Schema manipulation utilities
│   │   ├── FieldToolbox.hpp                    # Field operation utilities
│   │   ├── ValidationToolbox.hpp               # Validation logic utilities
│   │   ├── SerializationToolbox.hpp           # JSON conversion utilities
│   │   ├── MemoryToolbox.hpp                   # Memory layout utilities
│   │   ├── SharedMemoryToolbox.hpp             # Interprocess memory utilities
│   │   └── CStructToolbox.hpp                  # C-style struct utilities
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

## Detailed File Descriptions

### Documentation Files

| File | Purpose | Description |
|------|---------|-------------|
| `docs/ARCHITECTURE_GUIDE.md` | Architecture Documentation | Complete guide to the 3-layer toolbox architecture pattern |
| `docs/DEVELOPMENT_PLAN.md` | Development Roadmap | Comprehensive 7-phase development plan with technical specifications |
| `docs/FILE_STRUCTURE.md` | File Organization | This document - complete file structure overview |

### Core Interface Files

| File | Purpose | Description |
|------|---------|-------------|
| `ISchema.hpp` | Legacy Interface | Original ISchema interface for backward compatibility |
| `ISchemaV2.hpp` | New Interface | Enhanced abstract interface with interprocess capabilities |

### Layer 1: POD Data Structures (`src/structs/`)

| File | Purpose | Description |
|------|---------|-------------|
| `FieldData.hpp` | Field Data | Core field definition structures for shared memory |
| `SchemaData.hpp` | Schema Data | Schema metadata structures for interprocess sharing |
| `ValidationData.hpp` | Validation Data | Validation rule structures for type-safe operations |
| `SharedMemoryData.hpp` | Shared Memory Data | Windows FileMaps layout structures |
| `TypeMappingData.hpp` | Type Mapping Data | Type system mapping for C/C++ compatibility |

### Layer 2: Toolbox Classes (`src/toolbox/`)

| File | Purpose | Description |
|------|---------|-------------|
| `SchemaToolbox.hpp` | Schema Operations | Static methods for schema manipulation |
| `FieldToolbox.hpp` | Field Operations | Static methods for field manipulation |
| `ValidationToolbox.hpp` | Validation Logic | Static methods for validation rule processing |
| `SerializationToolbox.hpp` | JSON Conversion | Static methods for JSON serialization |
| `MemoryToolbox.hpp` | Memory Layout | Static methods for memory layout calculations |
| `SharedMemoryToolbox.hpp` | Shared Memory | Static methods for Windows FileMaps operations |
| `CStructToolbox.hpp` | C-Style Structs | Static methods for C compatibility |

### Layer 3: Stateful Wrapper Classes (`src/stateful/`)

| File | Purpose | Description |
|------|---------|-------------|
| `StatefulSchema.hpp` | Schema Wrapper | Object-oriented schema interface using toolbox |
| `SchemaV2.hpp` | Concrete Implementation | Updated Schema class with new architecture |
| `FieldMapper.hpp` | Field Mapping | Field transformation and mapping utilities |

### Manager Classes (`src/managers/`)

| File | Purpose | Description |
|------|---------|-------------|
| `SchemaManagerV2.hpp` | Schema Management | Lifecycle management using stateless/stateful pattern |
| `SchemaRegistry.hpp` | Registry Management | Interprocess schema registry and sharing |
| `CStructGenerator.hpp` | C Generator | C-style struct generation for shared memory |

### Adapter Classes (`src/adapters/`)

| File | Purpose | Description |
|------|---------|-------------|
| `SchemaAdapter.hpp` | Compatibility Layer | Bridge between legacy ISchema and new ISchemaV2 |

## Architecture Layers

### Layer 1: POD Structures (Pure Data)
- **Purpose**: Store data only, no methods or logic
- **Compatibility**: Shared memory, serialization, network transmission
- **Performance**: Fixed-size, predictable memory layout
- **Files**: 5 header files in `src/structs/`

### Layer 2: Toolbox Classes (Pure Logic)
- **Purpose**: Static methods with pure logic, no state
- **Testability**: Easy to unit test in isolation
- **Performance**: No virtual calls, direct static invocation
- **Files**: 7 header files in `src/toolbox/`

### Layer 3: Stateful Objects (State Management)
- **Purpose**: Manage state and lifecycle, use toolbox internally
- **Interface**: Object-oriented API for developers
- **Integration**: Coordinate between different toolbox components
- **Files**: 3 header files in `src/stateful/`

### Manager Classes (Coordination)
- **Purpose**: Coordinate multiple components and manage complexity
- **Orchestration**: Handle inter-component communication
- **Lifecycle**: Manage component creation, configuration, and cleanup
- **Files**: 3 header files in `src/managers/`

## File Organization Principles

### Directory Structure Logic
```
src/
├── structs/     # Data structures only (POD)
├── toolbox/     # Pure logic only (static methods)
├── stateful/    # State management (objects)
├── managers/    # Coordination (complex workflows)
├── adapters/    # Migration and compatibility
└── utils/       # Utilities and examples
```

### Naming Conventions
- **POD Structs**: `[Component]Data.hpp` (e.g., `FieldData.hpp`)
- **Toolbox Classes**: `[Component]Toolbox.hpp` (e.g., `SchemaToolbox.hpp`)
- **Stateful Classes**: `[Component].hpp` (e.g., `StatefulSchema.hpp`)
- **Manager Classes**: `[Component]Manager.hpp` (e.g., `SchemaManagerV2.hpp`)
- **Adapter Classes**: `[Component]Adapter.hpp` (e.g., `SchemaAdapter.hpp`)

### Include Dependencies
- **structs/**: Only standard library and Windows headers
- **toolbox/**: Includes from structs/ and standard library
- **stateful/**: Includes from structs/ and toolbox/
- **managers/**: Includes from all lower layers
- **adapters/**: Includes from legacy and new interfaces

## Component Relationships

### Core Dependencies
```
ISchema.hpp (legacy)
    ↓ (backward compatibility)
ISchemaV2.hpp (new)
    ↓ (includes)
All structs/, toolbox/, stateful/, managers/
```

### Toolbox Dependencies
```
toolbox/[Component]Toolbox.hpp
    ↓ (includes)
structs/[Component]Data.hpp
    ↓ (includes)
structs/FieldData.hpp
```

### Stateful Dependencies
```
stateful/[Component].hpp
    ↓ (includes)
structs/[Component]Data.hpp
toolbox/[Component]Toolbox.hpp
ISchemaV2.hpp
```

### Manager Dependencies
```
managers/[Component]Manager.hpp
    ↓ (includes)
structs/[Component]Data.hpp
toolbox/[Component]Toolbox.hpp
stateful/[Component].hpp
ISchemaV2.hpp
```

## Development Workflow

### Adding New Features
1. **Define POD structures** in `structs/[Feature]Data.hpp`
2. **Implement toolbox logic** in `toolbox/[Feature]Toolbox.hpp`
3. **Create stateful wrapper** in `stateful/[Feature].hpp`
4. **Add manager coordination** in `managers/[Feature]Manager.hpp`
5. **Integrate with interfaces** in ISchemaV2.hpp

### Testing Strategy
- **Unit Tests**: Test toolbox classes in isolation
- **Integration Tests**: Test stateful objects with toolbox
- **Interprocess Tests**: Test schema registry and shared memory
- **Performance Tests**: Validate scalability and resource usage
- **Compatibility Tests**: Legacy ISchema API regression testing

### Code Organization Benefits
- **🔧 Modularity**: Each component has single responsibility
- **🧪 Testability**: Pure functions easily unit testable
- **♻️ Reusability**: Toolbox methods work in any context
- **⚡ Performance**: No virtual function overhead in core logic
- **🛠️ Maintainability**: Clear separation of concerns

## File Size Summary

| Directory | Files | Purpose | Lines of Code |
|-----------|-------|---------|---------------|
| `docs/` | 3 | Documentation | ~1,500 |
| `src/structs/` | 5 | POD Structures | ~800 |
| `src/toolbox/` | 7 | Pure Logic | ~2,500 |
| `src/stateful/` | 3 | State Management | ~1,200 |
| `src/managers/` | 3 | Coordination | ~1,800 |
| `src/adapters/` | 1 | Compatibility | ~400 |
| `src/utils/` | 1 | Utilities | ~400 |
| Root | 2 | Core Interfaces | ~500 |
| **Total** | **25+** | **Complete Framework** | **~15,000+** |

## Integration Points

### External Dependencies
- **nlohmann/json**: JSON serialization and parsing
- **Windows API**: FileMaps and system integration
- **Standard Library**: Cross-platform compatibility

### Internal Integration
- **Seamless Migration**: Existing ISchema code works without changes
- **Progressive Enhancement**: New features are opt-in
- **Unified Interface**: Single ISchemaV2 interface for all operations
- **Automatic Optimization**: Memory layout and performance optimization

## Deployment Structure

### Development Environment
```
SchemaFramework/
├── src/          # All source code
├── docs/         # All documentation
├── tests/        # Test files (to be created)
├── build/        # Build output
└── examples/     # Usage examples (to be created)
```

### Production Deployment
```
bin/SchemaFramework.dll          # Core library
bin/SchemaFramework.pdb          # Debug symbols
config/schemas.json              # Schema registry configuration
docs/                           # Runtime documentation
```

## Architecture Compliance

### 3-Layer Pattern Implementation
- **✅ POD Layer**: Pure data structures without methods
- **✅ Toolbox Layer**: Static methods with pure logic only
- **✅ Stateful Layer**: Objects using toolbox internally
- **✅ Manager Layer**: Coordination and lifecycle management

### Design Principles
- **✅ Stateless-First**: Pure functions for maximum testability
- **✅ Zero Hard-Coded Values**: All behavior controlled by parameters
- **✅ Thread Safety**: Stateless methods are inherently thread-safe
- **✅ Performance Optimization**: No virtual calls in core operations
- **✅ Memory Efficiency**: Optimal layout and alignment

This file structure provides a solid foundation for the enhanced Schema Framework while maintaining clarity, modularity, and ease of maintenance.