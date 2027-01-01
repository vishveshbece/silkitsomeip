#include "SomeIpCodec.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>

using namespace SilKitSomeIp;


// ==================================================
// Helper: Verify that an operation throws SomeIpError
// ==================================================

template<typename Function>
bool ThrowsSomeIpError(Function function)
{
    try
    {
        function();
    }
    catch (const SomeIpError&)
    {
        return true;
    }

    return false;
}


// ==================================================
// Test 1: Encode a SOME/IP Request
// ==================================================

void TestEncodeRequest()
{
    SomeIpHeader header;

    header.serviceId = 0x1234;
    header.methodId = 0x0001;

    header.clientId = 0x0100;
    header.sessionId = 0x0001;

    header.protocolVersion = 0x01;
    header.interfaceVersion = 0x01;

    header.messageType = MessageType::Request;
    header.returnCode = ReturnCode::Ok;

    Payload payload = {
        0x0B,
        0xB8
    };

    SomeIpMessage message(header, payload);

    Payload encoded = SomeIpCodec::Encode(message);

    const Payload expected = {
        // Message ID
        0x12, 0x34, 0x00, 0x01,

        // Length = 8 + 2 = 10
        0x00, 0x00, 0x00, 0x0A,

        // Request ID
        0x01, 0x00, 0x00, 0x01,

        // Protocol Version, Interface Version,
        // Message Type, Return Code
        0x01, 0x01, 0x00, 0x00,

        // Payload
        0x0B, 0xB8
    };

    assert(encoded == expected);

    std::cout << "[PASS] Encode request\n";
}


// ==================================================
// Test 2: Decode a SOME/IP Request
// ==================================================

void TestDecodeRequest()
{
    const Payload bytes = {
        0x12, 0x34, 0x00, 0x01,
        0x00, 0x00, 0x00, 0x0A,
        0x01, 0x00, 0x00, 0x01,
        0x01, 0x01, 0x00, 0x00,
        0x0B, 0xB8
    };

    SomeIpMessage message = SomeIpCodec::Decode(bytes);

    const SomeIpHeader& header = message.GetHeader();

    assert(header.serviceId == 0x1234);
    assert(header.methodId == 0x0001);

    assert(header.length == 10);

    assert(header.clientId == 0x0100);
    assert(header.sessionId == 0x0001);

    assert(header.protocolVersion == 0x01);
    assert(header.interfaceVersion == 0x01);

    assert(header.messageType == MessageType::Request);
    assert(header.returnCode == ReturnCode::Ok);

    assert(message.GetPayload() == Payload({0x0B, 0xB8}));

    std::cout << "[PASS] Decode request\n";
}


// ==================================================
// Test 3: Encode/Decode Round Trip
// ==================================================

void TestRoundTrip()
{
    SomeIpHeader header;

    header.serviceId = 0x5678;
    header.methodId = 0x0002;

    header.clientId = 0x0200;
    header.sessionId = 0x0005;

    header.messageType = MessageType::Response;

    Payload payload = {
        0x10,
        0x20,
        0x30,
        0x40
    };

    SomeIpMessage original(header, payload);

    Payload encoded = SomeIpCodec::Encode(original);

    SomeIpMessage decoded = SomeIpCodec::Decode(encoded);

    assert(
        decoded.GetHeader().GetMessageId() ==
        original.GetHeader().GetMessageId()
    );

    assert(
        decoded.GetHeader().GetRequestId() ==
        original.GetHeader().GetRequestId()
    );

    assert(
        decoded.GetHeader().messageType ==
        original.GetHeader().messageType
    );

    assert(decoded.GetPayload() == original.GetPayload());

    std::cout << "[PASS] Encode/decode round trip\n";
}


// ==================================================
// Test 4: Empty Payload
// ==================================================

void TestEmptyPayload()
{
    SomeIpHeader header;

    header.serviceId = 0x1234;
    header.methodId = 0x0001;

    SomeIpMessage message(header, {});

    Payload encoded = SomeIpCodec::Encode(message);

    assert(encoded.size() == 16);

    assert(message.GetHeader().length == 8);

    SomeIpMessage decoded = SomeIpCodec::Decode(encoded);

    assert(decoded.GetPayload().empty());

    std::cout << "[PASS] Empty payload\n";
}


// ==================================================
// Test 5: Invalid Length Field
// ==================================================

void TestInvalidLength()
{
    Payload bytes = {
        0x12, 0x34, 0x00, 0x01,
        0x00, 0x00, 0x00, 0x07,
        0x01, 0x00, 0x00, 0x01,
        0x01, 0x01, 0x00, 0x00
    };

    assert(
        ThrowsSomeIpError([&]()
        {
            SomeIpCodec::Decode(bytes);
        })
    );

    std::cout << "[PASS] Invalid length rejected\n";
}


// ==================================================
// Test 6: Truncated Message
// ==================================================

void TestTruncatedMessage()
{
    Payload bytes = {
        0x12, 0x34, 0x00, 0x01,
        0x00, 0x00, 0x00, 0x0A,
        0x01, 0x00, 0x00, 0x01,
        0x01, 0x01, 0x00, 0x00
    };

    // Length field says 18 total bytes,
    // but only 16 bytes are present.

    assert(
        ThrowsSomeIpError([&]()
        {
            SomeIpCodec::Decode(bytes);
        })
    );

    std::cout << "[PASS] Truncated message rejected\n";
}


// ==================================================
// Test 7: Unsupported Protocol Version
// ==================================================

void TestUnsupportedProtocolVersion()
{
    Payload bytes = {
        0x12, 0x34, 0x00, 0x01,
        0x00, 0x00, 0x00, 0x08,
        0x01, 0x00, 0x00, 0x01,
        0x02, 0x01, 0x00, 0x00
    };

    // Protocol version is 0x02.

    assert(
        ThrowsSomeIpError([&]()
        {
            SomeIpCodec::Decode(bytes);
        })
    );

    std::cout << "[PASS] Unsupported protocol version rejected\n";
}


// ==================================================
// Test 8: Unsupported Message Type
// ==================================================

void TestUnsupportedMessageType()
{
    Payload bytes = {
        0x12, 0x34, 0x00, 0x01,
        0x00, 0x00, 0x00, 0x08,
        0x01, 0x00, 0x00, 0x01,
        0x01, 0x01, 0xFF, 0x00
    };

    // Message type 0xFF is unsupported.

    assert(
        ThrowsSomeIpError([&]()
        {
            SomeIpCodec::Decode(bytes);
        })
    );

    std::cout << "[PASS] Unsupported message type rejected\n";
}


// ==================================================
// Main
// ==================================================

int main()
{
    std::cout << "====================================\n";
    std::cout << "SOME/IP Protocol Tests\n";
    std::cout << "====================================\n";

    TestEncodeRequest();
    TestDecodeRequest();
    TestRoundTrip();
    TestEmptyPayload();

    TestInvalidLength();
    TestTruncatedMessage();

    TestUnsupportedProtocolVersion();
    TestUnsupportedMessageType();

    std::cout << "====================================\n";
    std::cout << "All SOME/IP protocol tests passed\n";
    std::cout << "====================================\n";

    return 0;
}