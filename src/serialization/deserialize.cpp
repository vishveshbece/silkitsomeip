#include "deserialize.hpp"

#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>

namespace SilKitSomeIp
{

Deserializer::Deserializer(
    const Payload& payload
)
{
    try
    {
        _payload = payload;
    }
    catch (const std::bad_alloc&)
    {
        throw SomeIpError(
            ErrorCode::DeserializationFailed,
            "Unable to allocate deserialization payload"
        );
    }
}

Deserializer::Deserializer(
    Payload&& payload
)
    : _payload(std::move(payload))
{
}

void Deserializer::RequireBytes(
    std::size_t byteCount
) const
{
    if (byteCount > _payload.size() - _offset)
    {
        throw SomeIpError(
            ErrorCode::DeserializationFailed,
            "Insufficient bytes in deserialization payload"
        );
    }
}

std::uint64_t Deserializer::ReadUnsigned(
    std::size_t byteCount
)
{
    if (byteCount == 0 ||
        byteCount > sizeof(std::uint64_t) ||
        (byteCount != 1 &&
         byteCount != 2 &&
         byteCount != 4 &&
         byteCount != 8))
    {
        throw SomeIpError(
            ErrorCode::DeserializationFailed,
            "Invalid unsigned integer byte width"
        );
    }

    RequireBytes(byteCount);

    std::uint64_t value = 0;

    for (std::size_t index = 0; index < byteCount; ++index)
    {
        value = (value << 8) |
            static_cast<std::uint64_t>(
                _payload[_offset + index]
            );
    }

    _offset += byteCount;
    return value;
}

std::uint8_t Deserializer::ReadUint8()
{
    return static_cast<std::uint8_t>(
        ReadUnsigned(1)
    );
}

std::uint16_t Deserializer::ReadUint16()
{
    return static_cast<std::uint16_t>(
        ReadUnsigned(2)
    );
}

std::uint32_t Deserializer::ReadUint32()
{
    return static_cast<std::uint32_t>(
        ReadUnsigned(4)
    );
}

std::uint64_t Deserializer::ReadUint64()
{
    return ReadUnsigned(8);
}

std::int8_t Deserializer::ReadInt8()
{
    const std::uint8_t value =
        ReadUint8();

    if ((value & 0x80) != 0)
        return static_cast<std::int8_t>(
            static_cast<std::int16_t>(value) - 256
        );

    return static_cast<std::int8_t>(value);
}

std::int16_t Deserializer::ReadInt16()
{
    const std::uint16_t value =
        ReadUint16();

    if ((value & 0x8000) != 0)
        return static_cast<std::int16_t>(
            static_cast<std::int32_t>(value) - 65536
        );

    return static_cast<std::int16_t>(value);
}

std::int32_t Deserializer::ReadInt32()
{
    const std::uint32_t value =
        ReadUint32();

    if ((value & 0x80000000U) != 0)
        return static_cast<std::int32_t>(
            static_cast<std::int64_t>(value) -
            4294967296LL
        );

    return static_cast<std::int32_t>(value);
}

std::int64_t Deserializer::ReadInt64()
{
    const std::uint64_t value =
        ReadUint64();

    if ((value & (std::uint64_t{1} << 63)) != 0)
    {
        const std::uint64_t magnitude =
            (~value) + 1;

        if (magnitude == 0x8000000000000000ULL)
            return std::numeric_limits<std::int64_t>::min();

        return -static_cast<std::int64_t>(magnitude);
    }

    return static_cast<std::int64_t>(value);
}

bool Deserializer::ReadBool()
{
    const std::uint8_t value =
        ReadUint8();

    if (value == 0)
        return false;

    if (value == 1)
        return true;

    throw SomeIpError(
        ErrorCode::DeserializationFailed,
        "Boolean value must be 0 or 1"
    );
}

float Deserializer::ReadFloat()
{
    static_assert(
        sizeof(float) == sizeof(std::uint32_t),
        "Deserializer requires a 32-bit float"
    );
    static_assert(
        std::numeric_limits<float>::is_iec559,
        "Deserializer requires IEEE-754 float representation"
    );

    const std::uint32_t bits =
        ReadUint32();

    float value = 0.0F;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

double Deserializer::ReadDouble()
{
    static_assert(
        sizeof(double) == sizeof(std::uint64_t),
        "Deserializer requires a 64-bit double"
    );
    static_assert(
        std::numeric_limits<double>::is_iec559,
        "Deserializer requires IEEE-754 double representation"
    );

    const std::uint64_t bits =
        ReadUint64();

    double value = 0.0;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

std::string Deserializer::ReadString()
{
    const std::uint32_t byteCount =
        ReadUint32();

    if (byteCount > Remaining())
    {
        throw SomeIpError(
            ErrorCode::DeserializationFailed,
            "String length exceeds remaining payload"
        );
    }

    try
    {
        std::string value(
            reinterpret_cast<const char*>(
                _payload.data() + _offset
            ),
            byteCount
        );

        _offset += byteCount;
        return value;
    }
    catch (const std::bad_alloc&)
    {
        throw SomeIpError(
            ErrorCode::DeserializationFailed,
            "Unable to allocate deserialized string"
        );
    }
}

Payload Deserializer::ReadBytes(
    std::size_t byteCount
)
{
    RequireBytes(byteCount);

    try
    {
        Payload value(
            _payload.begin() + _offset,
            _payload.begin() + _offset + byteCount
        );

        _offset += byteCount;
        return value;
    }
    catch (const std::bad_alloc&)
    {
        throw SomeIpError(
            ErrorCode::DeserializationFailed,
            "Unable to allocate deserialized bytes"
        );
    }
}

Payload Deserializer::ReadByteArray()
{
    const std::uint32_t byteCount =
        ReadUint32();

    if (static_cast<std::size_t>(byteCount) >
        Remaining())
    {
        throw SomeIpError(
            ErrorCode::DeserializationFailed,
            "Byte array length exceeds remaining payload"
        );
    }

    return ReadBytes(byteCount);
}

const Payload& Deserializer::GetPayload() const noexcept
{
    return _payload;
}

std::size_t Deserializer::Offset() const noexcept
{
    return _offset;
}

std::size_t Deserializer::Remaining() const noexcept
{
    return _payload.size() - _offset;
}

bool Deserializer::AtEnd() const noexcept
{
    return _offset == _payload.size();
}

void Deserializer::Reset() noexcept
{
    _offset = 0;
}

} // namespace SilKitSomeIp
