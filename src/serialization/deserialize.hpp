#pragma once

#include "silkit_someip/SomeIpTypes.hpp"
#include "silkit_someip/SomeIpError.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace SilKitSomeIp
{

// ==================================================
// SOME/IP Payload Deserializer
// ==================================================

class Deserializer
{
public:

    // --------------------------------------------------
    // 1. Constructor
    // --------------------------------------------------

    explicit Deserializer(
        const Payload& payload
    );

    explicit Deserializer(
        Payload&& payload
    );


    // --------------------------------------------------
    // 2. Read Unsigned Integers
    // --------------------------------------------------

    std::uint8_t ReadUint8();

    std::uint16_t ReadUint16();

    std::uint32_t ReadUint32();

    std::uint64_t ReadUint64();


    // --------------------------------------------------
    // 3. Read Signed Integers
    // --------------------------------------------------

    std::int8_t ReadInt8();

    std::int16_t ReadInt16();

    std::int32_t ReadInt32();

    std::int64_t ReadInt64();


    // --------------------------------------------------
    // 4. Read Boolean
    // --------------------------------------------------

    bool ReadBool();


    // --------------------------------------------------
    // 5. Read Floating-Point Values
    // --------------------------------------------------

    float ReadFloat();

    double ReadDouble();


    // --------------------------------------------------
    // 6. Read String
    // --------------------------------------------------

    std::string ReadString();


    // --------------------------------------------------
    // 7. Read Raw Bytes
    // --------------------------------------------------

    Payload ReadBytes(
        std::size_t byteCount
    );


    // --------------------------------------------------
    // 8. Read Byte Array
    // --------------------------------------------------

    Payload ReadByteArray();


    // --------------------------------------------------
    // 9. Cursor and Buffer Operations
    // --------------------------------------------------

    const Payload& GetPayload() const noexcept;

    std::size_t Offset() const noexcept;

    std::size_t Remaining() const noexcept;

    bool AtEnd() const noexcept;

    void Reset() noexcept;


private:

    Payload _payload;
    std::size_t _offset{0};

    std::uint64_t ReadUnsigned(
        std::size_t byteCount
    );

    void RequireBytes(
        std::size_t byteCount
    ) const;

};

} // namespace SilKitSomeIp
