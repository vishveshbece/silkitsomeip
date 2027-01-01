#include "serialize.hpp"

#include <cstdint>
#include <iostream>
#include <limits>
#include <string>

using SilKitSomeIp::Payload;
using SilKitSomeIp::Serializer;


namespace
{

int fail(const char* testName)
{
    std::cerr << "[FAIL] " << testName << '\n';
    return 1;
}

} // namespace


int main()
{
    Serializer serializer;

    serializer.WriteUint8(0x12);
    serializer.WriteUint16(0x3456);
    serializer.WriteUint32(0x789ABCDE);
    serializer.WriteUint64(0x0123456789ABCDEF);

    const Payload integersExpected = {
        0x12,
        0x34, 0x56,
        0x78, 0x9A, 0xBC, 0xDE,
        0x01, 0x23, 0x45, 0x67,
        0x89, 0xAB, 0xCD, 0xEF
    };

    if (serializer.GetPayload() != integersExpected)
        return fail("Unsigned integer encoding");

    serializer.Clear();

    serializer.WriteInt8(-1);
    serializer.WriteInt16(-2);
    serializer.WriteInt32(-3);
    serializer.WriteInt64(-4);

    const Payload signedExpected = {
        0xFF,
        0xFF, 0xFE,
        0xFF, 0xFF, 0xFF, 0xFD,
        0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFC
    };

    if (serializer.GetPayload() != signedExpected)
        return fail("Signed integer encoding");

    serializer.Clear();
    serializer.WriteBool(false);
    serializer.WriteBool(true);
    if (serializer.GetPayload() != Payload({0x00, 0x01}))
        return fail("Boolean encoding");

    serializer.Clear();
    serializer.WriteFloat(1.5F);
    serializer.WriteDouble(1.5);

    const Payload floatingExpected = {
        0x3F, 0xC0, 0x00, 0x00,
        0x3F, 0xF8, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00
    };

    if (serializer.GetPayload() != floatingExpected)
        return fail("IEEE-754 floating-point encoding");

    serializer.Clear();
    serializer.WriteString("ABC");
    const Payload stringExpected = {
        0x00, 0x00, 0x00, 0x03,
        0x41, 0x42, 0x43
    };
    if (serializer.GetPayload() != stringExpected)
        return fail("String length-prefix encoding");

    serializer.Clear();
    serializer.WriteBytes({0x10, 0x20, 0x30});
    if (serializer.GetPayload() != Payload({0x10, 0x20, 0x30}))
        return fail("Raw byte encoding");

    serializer.Clear();
    serializer.WriteByteArray({0xAA, 0xBB, 0xCC});
    const Payload byteArrayExpected = {
        0x00, 0x00, 0x00, 0x03,
        0xAA, 0xBB, 0xCC
    };
    if (serializer.GetPayload() != byteArrayExpected)
        return fail("Byte array length-prefix encoding");

    const std::size_t sizeBeforeTake = serializer.Size();
    Payload taken = serializer.TakePayload();
    if (sizeBeforeTake != 7 ||
        taken != byteArrayExpected ||
        !serializer.GetPayload().empty())
    {
        return fail("TakePayload and size behavior");
    }

    serializer.WriteUint32(0x01020304);
    if (serializer.Size() != 4)
        return fail("Size and reuse behavior");
    serializer.Clear();
    if (!serializer.GetPayload().empty())
        return fail("Clear behavior");

    std::cout << "[PASS] Unsigned integer encoding\n";
    std::cout << "[PASS] Signed integer encoding\n";
    std::cout << "[PASS] Boolean encoding\n";
    std::cout << "[PASS] Floating-point encoding\n";
    std::cout << "[PASS] String length-prefix encoding\n";
    std::cout << "[PASS] Raw byte encoding\n";
    std::cout << "[PASS] Byte array length-prefix encoding\n";
    std::cout << "[PASS] TakePayload, Size, and Clear\n";
    return 0;
}
