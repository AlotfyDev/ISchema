#ifndef __SCHEMAUSAGEEXAMPLE_HPP__
#define __SCHEMAUSAGEEXAMPLE_HPP__



#include "ISchemaV2.hpp"
#include "StatefulSchema.hpp"
#include "SchemaRegistry.hpp"
#include "CStructGenerator.hpp"
#include "SchemaAdapter.hpp"
#include <memory>
#include <iostream>



/**
 * @brief Usage examples demonstrating the new schema architecture
 *
 * This file provides comprehensive examples of how to use the refactored
 * schema system, showing the improvements in abstraction and interprocess
 * communication capabilities.
 */
class SchemaUsageExample {
public:
    // ============================================================================
    // Example 1: Basic Schema Creation and Usage
    // ============================================================================

    /**
     * @brief Demonstrates basic schema creation using the new architecture
     */
    static void BasicSchemaExample() {
        std::cout << "=== Basic Schema Example ===" << std::endl;

        // Create a new stateful schema
        auto schema = std::make_shared<StatefulSchema>();

        // Set schema information
        ISchemaV2::SchemaInfo info;
        info.name = "TickDataSchema";
        info.version = "2.0";
        info.description = "High-performance tick data schema";
        info.endianness = "little";
        info.alignment = 8;

        schema->SetSchemaInfo(info);

        // Add fields using the new interface
        schema->AddField("time", "int64", 8);
        schema->AddField("bid", "double", 8);
        schema->AddField("ask", "double", 8);
        schema->AddField("volume", "int64", 8);

        // Demonstrate schema operations
        std::cout << "Schema name: " << schema->GetSchemaInfo().name << std::endl;
        std::cout << "Total size: " << schema->GetStructLayout().total_size << " bytes" << std::endl;
        std::cout << "Field count: " << schema->GetFieldCount() << std::endl;

        // Serialize to JSON
        std::string json = schema->SerializeToJson();
        std::cout << "JSON length: " << json.length() << " characters" << std::endl;

        std::cout << std::endl;
    }

    // ============================================================================
    // Example 2: Interprocess Schema Sharing
    // ============================================================================

    /**
     * @brief Demonstrates interprocess schema sharing using the registry
     */
    static void InterprocessSharingExample() {
        std::cout << "=== Interprocess Schema Sharing Example ===" << std::endl;

        // Initialize the registry
        SchemaRegistry::RegistryConfig config;
        config.registry_name = "TradingSystemRegistry";
        config.max_schemas = 100;
        config.enable_notifications = true;

        if (!SchemaRegistry::Initialize(config)) {
            std::cout << "Failed to initialize registry" << std::endl;
            return;
        }

        // Create a schema for shared use
        auto schema = std::make_shared<StatefulSchema>();

        ISchemaV2::SchemaInfo info;
        info.name = "SharedTickSchema";
        info.version = "2.0";
        info.endianness = "little";
        schema->SetSchemaInfo(info);

        // Add fields
        schema->AddField("timestamp", "int64", 8);
        schema->AddField("price", "double", 8);
        schema->AddField("quantity", "int32", 4);

        // Register schema for interprocess sharing
        std::string process_id = SchemaRegistry::GenerateProcessId();
        std::string schema_name = "TickData";

        if (SchemaRegistry::RegisterSchema(schema_name, schema, process_id)) {
            std::cout << "Schema registered successfully" << std::endl;
            std::cout << "Shared memory key: " << schema->GetSharedMemoryKey() << std::endl;

            // Other processes can now find this schema
            auto found_schema = SchemaRegistry::FindSchemaByName(schema_name);
            if (found_schema) {
                std::cout << "Schema found by other process" << std::endl;
                std::cout << "Schema hash: " << found_schema->GetSchemaHash() << std::endl;
            }
        }

        std::cout << std::endl;
    }

    // ============================================================================
    // Example 3: C-Style Struct Generation
    // ============================================================================

    /**
     * @brief Demonstrates C-style struct generation for shared memory
     */
    static void CStructGenerationExample() {
        std::cout << "=== C-Style Struct Generation Example ===" << std::endl;

        // Create a schema
        auto schema = std::make_shared<StatefulSchema>();

        ISchemaV2::SchemaInfo info;
        info.name = "MarketData";
        schema->SetSchemaInfo(info);

        schema->AddField("symbol", "char", 16);      // 16-byte symbol
        schema->AddField("price", "double", 8);      // 8-byte price
        schema->AddField("volume", "uint64", 8);     // 8-byte volume
        schema->AddField("timestamp", "uint64", 8);  // 8-byte timestamp

        // Generate C-style struct
        auto generated_struct = CStructGenerator::GenerateStruct(
            schema.get(), "MarketDataStruct");

        std::cout << "Generated struct name: " << generated_struct.struct_name << std::endl;
        std::cout << "Total size: " << generated_struct.total_size << " bytes" << std::endl;
        std::cout << "C struct definition:" << std::endl;
        std::cout << generated_struct.c_definition << std::endl;

        // Generate C++ wrapper
        std::string cpp_wrapper = CStructGenerator::GenerateCppWrapper(
            schema.get(), "MarketDataStruct");
        std::cout << "\nC++ wrapper generated (" << cpp_wrapper.length() << " characters)" << std::endl;

        std::cout << std::endl;
    }

    // ============================================================================
    // Example 4: Zero-Copy Operations
    // ============================================================================

    /**
     * @brief Demonstrates zero-copy operations for interprocess communication
     */
    static void ZeroCopyExample() {
        std::cout << "=== Zero-Copy Operations Example ===" << std::endl;

        // Create schema optimized for zero-copy
        auto schema = std::make_shared<StatefulSchema>();

        ISchemaV2::SchemaInfo info;
        info.name = "ZeroCopyTickData";
        schema->SetSchemaInfo(info);

        // Add fields with optimal alignment for zero-copy
        schema->AddField("time", "int64", 8);
        schema->AddField("bid", "double", 8);
        schema->AddField("ask", "double", 8);
        schema->AddField("volume", "int64", 8);

        std::cout << "Schema supports zero-copy: " << schema->SupportsZeroCopy() << std::endl;
        std::cout << "Shared memory key: " << schema->GetSharedMemoryKey() << std::endl;

        // Get memory layout for direct access
        auto layout = schema->GetStructLayout();
        std::cout << "Struct layout size: " << layout.total_size << " bytes" << std::endl;
        std::cout << "Field offsets: ";
        for (size_t offset : layout.field_offsets) {
            std::cout << offset << " ";
        }
        std::cout << std::endl;

        // Demonstrate raw data validation without parsing
        std::vector<uint8_t> raw_data_vec(layout.total_size, 0);
        bool is_valid = schema->ValidateRawData(raw_data_vec.data(), layout.total_size);
        std::cout << "Raw data validation: " << is_valid << std::endl;

        std::cout << std::endl;
    }

    // ============================================================================
    // Example 5: Schema Migration from Legacy
    // ============================================================================

    /**
     * @brief Demonstrates migration from legacy ISchema to new architecture
     */
    static void MigrationExample() {
        std::cout << "=== Schema Migration Example ===" << std::endl;

        // Create legacy schema (simulated)
        auto legacy_schema = std::make_shared<StatefulSchema>();

        ISchemaV2::SchemaInfo info;
        info.name = "LegacyTickSchema";
        info.version = "1.0";
        legacy_schema->SetSchemaInfo(info);

        legacy_schema->AddField("legacy_time", "int64", 8);
        legacy_schema->AddField("legacy_price", "double", 8);

        // Create adapter for migration
        SchemaAdapter adapter(std::move(legacy_schema));

        std::cout << "Legacy schema fields: " << adapter.HasLegacySchema() << std::endl;
        std::cout << "Can migrate: " << adapter.CanMigrate(std::string()) << std::endl;

        // Perform migration
        auto new_schema = adapter.ToNewSchema();
        if (new_schema) {
            std::cout << "Migration successful" << std::endl;
            std::cout << "New schema name: " << new_schema->GetSchemaInfo().name << std::endl;
            std::cout << "New schema fields: " << new_schema->GetFieldNames().size() << std::endl;
        }

        std::cout << std::endl;
    }

    // ============================================================================
    // Example 6: Advanced Schema Operations
    // ============================================================================

    /**
     * @brief Demonstrates advanced schema operations
     */
    static void AdvancedOperationsExample() {
        std::cout << "=== Advanced Schema Operations Example ===" << std::endl;

        // Create complex schema
        auto schema = std::make_shared<StatefulSchema>();

        ISchemaV2::SchemaInfo info;
        info.name = "ComplexTradingSchema";
        info.version = "2.0";
        schema->SetSchemaInfo(info);

        // Add various field types
        schema->AddField("symbol", "char", 32);
        schema->AddField("timestamp", "uint64", 8);
        schema->AddField("bid_price", "double", 8);
        schema->AddField("ask_price", "double", 8);
        schema->AddField("trade_volume", "uint64", 8);
        schema->AddField("flags", "uint32", 4);

        // Demonstrate schema transformation
        auto transformed_schema = schema->TransformSchema([](ISchemaV2::Field& field) {
            // Add validation rules to all fields
            if (field.type == "double" || field.type == "uint64") {
                field.validation_rules["required"] = true;
            }
        });

        if (transformed_schema) {
            std::cout << "Schema transformation successful" << std::endl;
            std::cout << "Transformed schema fields: " << transformed_schema->GetFieldNames().size() << std::endl;
        }

        // Demonstrate field validation with custom logic
        bool is_valid = schema->ValidateFieldWithCustomLogic(
            "bid_price", 100.5, [](const std::any& value) {
                return std::any_cast<double>(value) > 0.0;
            });
        std::cout << "Custom validation result: " << is_valid << std::endl;

        std::cout << std::endl;
    }

    // ============================================================================
    // Example 7: Performance Comparison
    // ============================================================================

    /**
     * @brief Demonstrates performance benefits of new architecture
     */
    static void PerformanceExample() {
        std::cout << "=== Performance Comparison Example ===" << std::endl;

        // Create schema
        auto schema = std::make_shared<StatefulSchema>();

        ISchemaV2::SchemaInfo info;
        info.name = "PerformanceTestSchema";
        schema->SetSchemaInfo(info);

        // Add multiple fields
        for (int i = 0; i < 100; ++i) {
            schema->AddField("field_" + std::to_string(i), "double", 8);
        }

        // Test serialization performance
        auto start = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < 1000; ++i) {
            std::string json = schema->SerializeToJson();
        }
        auto end = std::chrono::high_resolution_clock::now();

        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::cout << "1000 serializations took: " << duration.count() << " microseconds" << std::endl;

        // Test field access performance
        start = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < 10000; ++i) {
            size_t offset = schema->GetFieldOffset("field_50");
        }
        end = std::chrono::high_resolution_clock::now();

        duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        std::cout << "10000 field offset lookups took: " << duration.count() << " microseconds" << std::endl;

        std::cout << std::endl;
    }

    // ============================================================================
    // Main Demonstration Function
    // ============================================================================

    /**
     * @brief Runs all examples to demonstrate the new architecture
     */
    static void RunAllExamples() {
        std::cout << "Schema Architecture Refactoring Examples" << std::endl;
        std::cout << "======================================" << std::endl;

        try {
            BasicSchemaExample();
            InterprocessSharingExample();
            CStructGenerationExample();
            ZeroCopyExample();
            MigrationExample();
            AdvancedOperationsExample();
            PerformanceExample();

            std::cout << "All examples completed successfully!" << std::endl;
        }
        catch (const std::exception& e) {
            std::cout << "Example failed with error: " << e.what() << std::endl;
        }
    }
};



#endif // __SCHEMAUSAGEEXAMPLE_HPP__