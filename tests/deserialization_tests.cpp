#include "deserialize.hpp"
#include "serialize.hpp"

#include <cassert>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>

using SilKitSomeIp::Deserializer;
using SilKitSomeIp::Payload;
using SilKitSomeIp::Serializer;
using SilKitSomeIp::SomeIpError;


namespace
{

bool ThrowsDeserializationFailed(
    std::function<void()> operation
)
{
    try
    {
        operation();
        return false;
    }
    catch (const SomeIpError& error)
    {
        return error.Code() ==
            SilKitSomeIp::ErrorCode::DeserializationFailed;
    }
}

} // namespace


int main()
{
    Serializer serializer;
    serializer.WriteUint8(0x12);
    serializer.WriteUint16(0x3456);
    serializer.WriteUint32(0x789ABCDE);
    serializer.WriteUint64(0x0123456789ABCDEF);
    serializer.WriteInt8(-1);
    serializer.WriteInt16(-2);
    serializer.WriteInt32(-3);
    serializer.WriteInt64(-4);
    serializer.WriteBool(true);
    serializer.WriteFloat(1.5F);
    serializer.WriteDouble(-1.25);
    serializer.WriteString("ABC");
    serializer.WriteByteArray({0xAA, 0xBB, 0xCC});

    Deserializer deserializer(
        serializer.TakePayload()
    );

    assert(deserializer.ReadUint8() == 0x12);
    assert(deserializer.ReadUint16() == 0x3456);
    assert(deserializer.ReadUint32() == 0x789ABCDE);
    assert(deserializer.ReadUint64() == 0x0123456789ABCDEF);
    assert(deserializer.ReadInt8() == -1);
    assert(deserializer.ReadInt16() == -2);
    assert(deserializer.ReadInt32() == -3);
    assert(deserializer.ReadInt64() == -4);
    assert(deserializer.ReadBool());
    assert(deserializer.ReadFloat() == 1.5F);
    assert(deserializer.ReadDouble() == -1.25);
    assert(deserializer.ReadString() == "ABC");
    assert(deserializer.ReadByteArray() ==
        Payload({0xAA, 0xBB, 0xCC}));
    assert(deserializer.AtEnd());
    assert(deserializer.Remaining() == 0);

    deserializer.Reset();
    assert(deserializer.Offset() == 0);
    assert(deserializer.ReadUint8() == 0x12);

    assert(ThrowsDeserializationFailed([&]()
    {
        Deserializer truncated(
            Payload({0x12})
        );
        truncated.ReadUint16();
    }));

    assert(ThrowsDeserializationFailed([&]()
    {
        Deserializer invalidBool(
            Payload({0x02})
        );
        invalidBool.ReadBool();
    }));

    assert(ThrowsDeserializationFailed([&]()
    {
        Deserializer invalidString(
            Payload({
                0x00, 0x00, 0x00, 0x05,
                0x41
            })
        );
        invalidString.ReadString();
    }));

    assert(ThrowsDeserializationFailed([&]()
    {
        Deserializer invalidArray(
            Payload({
                0x00, 0x00, 0x00, 0x03,
                0xAA, 0xBB
            })
        );
        invalidArray.ReadByteArray();
    }));

    Deserializer copied(
        Payload({
            0x7F,
            0xFF, 0xFF, 0xFF, 0xFF,
            0xFF, 0xFF, 0xFF, 0xFF
        })
    );

    assert(copied.ReadInt8() ==
        std::numeric_limits<std::int8_t>::max());

    std::cout << "[PASS] Deserialization round trip\n";
    std::cout << "[PASS] Signed integer decoding\n";
    std::cout << "[PASS] String and byte-array decoding\n";
    std::cout << "[PASS] Cursor and reset behavior\n";
    std::cout << "[PASS] Truncated read rejection\n";
    std::cout << "[PASS] Invalid boolean rejection\n";
    std::cout << "[PASS] Invalid length rejection\n";
    return 0;
}
