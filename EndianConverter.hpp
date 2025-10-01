#ifndef __ENDIANCONVERTER_HPP__
#define __ENDIANCONVERTER_HPP__



#include <string>
#include <vector>
#include <iostream>
#include <cstdint>
#include <map>
#include "ISchema.hpp"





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
    static void ByteSwap(void* data, size_t size);
};




/*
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







#endif // __ENDIANCONVERTER_HPP__