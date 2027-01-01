#pragma once

#include "silkit_someip/SomeIpTypes.hpp"
#include "silkit_someip/SomeIpError.hpp"

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace SilKitSomeIp
{

// ==================================================
// SOME/IP Payload Serializer
// ==================================================

class Serializer
{
public:

    // --------------------------------------------------
    // 1. Constructor
    // --------------------------------------------------

    Serializer() = default;


    // --------------------------------------------------
    // 2. Write Unsigned Integers
    // --------------------------------------------------

    void WriteUint8(
        std::uint8_t value
    );

    void WriteUint16(
        std::uint16_t value
    );

    void WriteUint32(
        std::uint32_t value
    );

    void WriteUint64(
        std::uint64_t value
    );


    // --------------------------------------------------
    // 3. Write Signed Integers
    // --------------------------------------------------

    void WriteInt8(
        std::int8_t value
    );

    void WriteInt16(
        std::int16_t value
    );

    void WriteInt32(
        std::int32_t value
    );

    void WriteInt64(
        std::int64_t value
    );


    // --------------------------------------------------
    // 4. Write Boolean
    // --------------------------------------------------

    void WriteBool(
        bool value
    );


    // --------------------------------------------------
    // 5. Write Floating-Point Values
    // --------------------------------------------------

    void WriteFloat(
        float value
    );

    void WriteDouble(
        double value
    );


    // --------------------------------------------------
    // 6. Write String
    // --------------------------------------------------

    void WriteString(
        const std::string& value
    );


    // --------------------------------------------------
    // 7. Write Raw Bytes
    // --------------------------------------------------

    void WriteBytes(
        const Payload& bytes
    );


    // --------------------------------------------------
    // 8. Write Byte Array
    // --------------------------------------------------

    void WriteByteArray(
        const Payload& bytes
    );


    // --------------------------------------------------
    // 9. Get Serialized Payload
    // --------------------------------------------------

    const Payload& GetPayload() const noexcept;


    // --------------------------------------------------
    // 10. Move Serialized Payload
    // --------------------------------------------------

    Payload TakePayload();


    // --------------------------------------------------
    // 11. Get Payload Size
    // --------------------------------------------------

    std::size_t Size() const noexcept;


    // --------------------------------------------------
    // 12. Clear Payload
    // --------------------------------------------------

    void Clear() noexcept;


private:

    // --------------------------------------------------
    // Serialized Data Buffer
    // --------------------------------------------------

    Payload _buffer;


    // --------------------------------------------------
    // Write Integer in Big-Endian Format
    // --------------------------------------------------

    void WriteUnsigned(
        std::uint64_t value,
        std::size_t byteCount
    );

};

} // namespace SilKitSomeIp