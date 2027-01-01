#include "serialize.hpp"

#include <cstring>
#include <limits>
#include <stdexcept>

namespace SilKitSomeIp
{

void Serializer::WriteUnsigned(
    std::uint64_t value,
    std::size_t byteCount
)
{
    if (byteCount == 0 ||
        byteCount > sizeof(value))
    {
        throw SomeIpError(
            ErrorCode::SerializationFailed,
            "Invalid unsigned integer byte width"
        );
    }

    if (byteCount > 1 &&
        byteCount != 2 &&
        byteCount != 4 &&
        byteCount != 8)
    {
        throw SomeIpError(
            ErrorCode::SerializationFailed,
            "Unsigned integer width must be 1, 2, 4, or 8 bytes"
        );
    }

    if (byteCount < sizeof(value))
    {
        const std::uint64_t allowedMask =
            (std::uint64_t{1} << (byteCount * 8)) - 1;

        if ((value & ~allowedMask) != 0)
        {
            throw SomeIpError(
                ErrorCode::SerializationFailed,
                "Unsigned integer value exceeds serializer width"
            );
        }
    }

    try
    {
        _buffer.reserve(_buffer.size() + byteCount);

        for (std::size_t index = byteCount; index > 0; --index)
        {
            _buffer.push_back(
                static_cast<std::uint8_t>(
                    (value >> ((index - 1) * 8)) & 0xFF
                )
            );
        }
    }
    catch (const std::bad_alloc&)
    {
        throw SomeIpError(
            ErrorCode::SerializationFailed,
            "Unable to allocate serialized payload"
        );
    }
}

void Serializer::WriteUint8(std::uint8_t value)
{
    WriteUnsigned(value, 1);
}

void Serializer::WriteUint16(std::uint16_t value)
{
    WriteUnsigned(value, 2);
}

void Serializer::WriteUint32(std::uint32_t value)
{
    WriteUnsigned(value, 4);
}

void Serializer::WriteUint64(std::uint64_t value)
{
    WriteUnsigned(value, 8);
}

void Serializer::WriteInt8(std::int8_t value)
{
    WriteUnsigned(
        static_cast<std::uint8_t>(value),
        1
    );
}

void Serializer::WriteInt16(std::int16_t value)
{
    WriteUnsigned(
        static_cast<std::uint16_t>(value),
        2
    );
}

void Serializer::WriteInt32(std::int32_t value)
{
    WriteUnsigned(
        static_cast<std::uint32_t>(value),
        4
    );
}

void Serializer::WriteInt64(std::int64_t value)
{
    WriteUnsigned(
        static_cast<std::uint64_t>(value),
        8
    );
}

void Serializer::WriteBool(bool value)
{
    WriteUnsigned(value ? 1 : 0, 1);
}

void Serializer::WriteFloat(float value)
{
    static_assert(
        sizeof(float) == sizeof(std::uint32_t),
        "Serializer requires a 32-bit float"
    );
    static_assert(
        std::numeric_limits<float>::is_iec559,
        "Serializer requires IEEE-754 float representation"
    );

    std::uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    WriteUnsigned(bits, 4);
}

void Serializer::WriteDouble(double value)
{
    static_assert(
        sizeof(double) == sizeof(std::uint64_t),
        "Serializer requires a 64-bit double"
    );
    static_assert(
        std::numeric_limits<double>::is_iec559,
        "Serializer requires IEEE-754 double representation"
    );

    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    WriteUnsigned(bits, 8);
}

void Serializer::WriteString(const std::string& value)
{
    if (value.size() >
        std::numeric_limits<std::uint32_t>::max())
    {
        throw SomeIpError(
            ErrorCode::SerializationFailed,
            "String length exceeds uint32_t"
        );
    }

    WriteUint32(
        static_cast<std::uint32_t>(value.size())
    );

    try
    {
        _buffer.insert(
            _buffer.end(),
            value.begin(),
            value.end()
        );
    }
    catch (const std::bad_alloc&)
    {
        throw SomeIpError(
            ErrorCode::SerializationFailed,
            "Unable to allocate serialized string"
        );
    }
}

void Serializer::WriteBytes(const Payload& bytes)
{
    try
    {
        _buffer.insert(
            _buffer.end(),
            bytes.begin(),
            bytes.end()
        );
    }
    catch (const std::bad_alloc&)
    {
        throw SomeIpError(
            ErrorCode::SerializationFailed,
            "Unable to allocate serialized bytes"
        );
    }
}

void Serializer::WriteByteArray(const Payload& bytes)
{
    if (bytes.size() >
        std::numeric_limits<std::uint32_t>::max())
    {
        throw SomeIpError(
            ErrorCode::SerializationFailed,
            "Byte array length exceeds uint32_t"
        );
    }

    WriteUint32(
        static_cast<std::uint32_t>(bytes.size())
    );
    WriteBytes(bytes);
}

const Payload& Serializer::GetPayload() const noexcept
{
    return _buffer;
}

Payload Serializer::TakePayload()
{
    Payload result;
    result.swap(_buffer);
    return result;
}

std::size_t Serializer::Size() const noexcept
{
    return _buffer.size();
}

void Serializer::Clear() noexcept
{
    _buffer.clear();
}

} // namespace SilKitSomeIp
