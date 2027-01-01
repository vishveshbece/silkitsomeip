#include "SomeIpCodec.hpp"

#include <algorithm>
#include <limits>

namespace SilKitSomeIp
{

// ==================================================
// 1. Write 16-bit Integer
// ==================================================

void SomeIpCodec::WriteUint16(
    Payload& buffer,
    std::uint16_t value
)
{
    buffer.push_back(
        static_cast<std::uint8_t>(
            (value >> 8) & 0xFF
        )
    );

    buffer.push_back(
        static_cast<std::uint8_t>(
            value & 0xFF
        )
    );
}


// ==================================================
// 2. Write 32-bit Integer
// ==================================================

void SomeIpCodec::WriteUint32(
    Payload& buffer,
    std::uint32_t value
)
{
    buffer.push_back(
        static_cast<std::uint8_t>(
            (value >> 24) & 0xFF
        )
    );

    buffer.push_back(
        static_cast<std::uint8_t>(
            (value >> 16) & 0xFF
        )
    );

    buffer.push_back(
        static_cast<std::uint8_t>(
            (value >> 8) & 0xFF
        )
    );

    buffer.push_back(
        static_cast<std::uint8_t>(
            value & 0xFF
        )
    );
}


// ==================================================
// 3. Read 16-bit Integer
// ==================================================

std::uint16_t SomeIpCodec::ReadUint16(
    const Payload& buffer,
    std::size_t offset
)
{
    if (offset > buffer.size() ||
        buffer.size() - offset < 2)
    {
        throw SomeIpError(
            "Insufficient bytes to read uint16"
        );
    }

    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(
            buffer[offset]
        ) << 8)
        |
        static_cast<std::uint16_t>(
            buffer[offset + 1]
        )
    );
}


// ==================================================
// 4. Read 32-bit Integer
// ==================================================

std::uint32_t SomeIpCodec::ReadUint32(
    const Payload& buffer,
    std::size_t offset
)
{
    if (offset > buffer.size() ||
        buffer.size() - offset < 4)
    {
        throw SomeIpError(
            "Insufficient bytes to read uint32"
        );
    }

    return
        (static_cast<std::uint32_t>(
            buffer[offset]
        ) << 24)

        |

        (static_cast<std::uint32_t>(
            buffer[offset + 1]
        ) << 16)

        |

        (static_cast<std::uint32_t>(
            buffer[offset + 2]
        ) << 8)

        |

        static_cast<std::uint32_t>(
            buffer[offset + 3]
        );
}


// ==================================================
// 5. Encode SOME/IP Message
// ==================================================

Payload SomeIpCodec::Encode(
    const SomeIpMessage& message
)
{
    const SomeIpHeader& header =
        message.GetHeader();

    const Payload& payload =
        message.GetPayload();

    // ----------------------------------------------
    // Validate payload length
    // ----------------------------------------------

    constexpr std::uint32_t FixedLength = 8;

    if (payload.size() >
        std::numeric_limits<std::uint32_t>::max()
            - FixedLength)
    {
        throw SomeIpError(
            "SOME/IP payload is too large"
        );
    }

    const std::uint32_t expectedLength =
        FixedLength +
        static_cast<std::uint32_t>(payload.size());

    if (header.length != expectedLength)
    {
        throw SomeIpError(
            "SOME/IP header length does not match payload"
        );
    }

    // ----------------------------------------------
    // Prepare output buffer
    // ----------------------------------------------

    Payload bytes;

    bytes.reserve(
        SomeIpHeader::HeaderSize + payload.size()
    );

    // ----------------------------------------------
    // Message ID
    // ----------------------------------------------

    WriteUint16(
        bytes,
        header.serviceId
    );

    WriteUint16(
        bytes,
        header.methodId
    );

    // ----------------------------------------------
    // Length
    // ----------------------------------------------

    WriteUint32(
        bytes,
        header.length
    );

    // ----------------------------------------------
    // Request ID
    // ----------------------------------------------

    WriteUint16(
        bytes,
        header.clientId
    );

    WriteUint16(
        bytes,
        header.sessionId
    );

    // ----------------------------------------------
    // Protocol Information
    // ----------------------------------------------

    bytes.push_back(
        header.protocolVersion
    );

    bytes.push_back(
        header.interfaceVersion
    );

    // ----------------------------------------------
    // Message Type
    // ----------------------------------------------

    bytes.push_back(
        static_cast<std::uint8_t>(
            header.messageType
        )
    );

    // ----------------------------------------------
    // Return Code
    // ----------------------------------------------

    bytes.push_back(
        static_cast<std::uint8_t>(
            header.returnCode
        )
    );

    // ----------------------------------------------
    // Payload
    // ----------------------------------------------

    bytes.insert(
        bytes.end(),
        payload.begin(),
        payload.end()
    );

    return bytes;
}


// ==================================================
// 6. Decode SOME/IP Message
// ==================================================

SomeIpMessage SomeIpCodec::Decode(
    const Payload& bytes
)
{
    // ----------------------------------------------
    // Validate minimum header size
    // ----------------------------------------------

    if (bytes.size() < SomeIpHeader::HeaderSize)
    {
        throw SomeIpError(
            "SOME/IP message is smaller than 16 bytes"
        );
    }

    SomeIpHeader header;

    // ----------------------------------------------
    // Decode Message ID
    // ----------------------------------------------

    header.serviceId =
        ReadUint16(bytes, 0);

    header.methodId =
        ReadUint16(bytes, 2);

    // ----------------------------------------------
    // Decode Length
    // ----------------------------------------------

    header.length =
        ReadUint32(bytes, 4);

    if (header.length < 8)
    {
        throw SomeIpError(
            "Invalid SOME/IP length field"
        );
    }

    // ----------------------------------------------
    // Validate complete message size
    // ----------------------------------------------

    const std::size_t expectedSize =
        static_cast<std::size_t>(header.length) + 8;

    if (bytes.size() != expectedSize)
    {
        throw SomeIpError(
            "SOME/IP message size does not match length field"
        );
    }

    // ----------------------------------------------
    // Decode Request ID
    // ----------------------------------------------

    header.clientId =
        ReadUint16(bytes, 8);

    header.sessionId =
        ReadUint16(bytes, 10);

    // ----------------------------------------------
    // Decode Protocol Information
    // ----------------------------------------------

    header.protocolVersion =
        bytes[12];

    header.interfaceVersion =
        bytes[13];

    // ----------------------------------------------
    // Decode Message Type
    // ----------------------------------------------

    header.messageType =
        static_cast<MessageType>(
            bytes[14]
        );

    // ----------------------------------------------
    // Decode Return Code
    // ----------------------------------------------

    header.returnCode =
        static_cast<ReturnCode>(
            bytes[15]
        );

    // ----------------------------------------------
    // Validate Protocol Version
    // ----------------------------------------------

    if (header.protocolVersion != 0x01)
    {
        throw SomeIpError(
            "Unsupported SOME/IP protocol version"
        );
    }

    // ----------------------------------------------
    // Validate Message Type
    // ----------------------------------------------

    switch (header.messageType)
    {
        case MessageType::Request:
        case MessageType::RequestNoReturn:
        case MessageType::Notification:
        case MessageType::Response:
        case MessageType::Error:
            break;

        default:
            throw SomeIpError(
                "Unsupported SOME/IP message type"
            );
    }

    // ----------------------------------------------
    // Extract Payload
    // ----------------------------------------------

    Payload payload(
        bytes.begin() + SomeIpHeader::HeaderSize,
        bytes.end()
    );

    // ----------------------------------------------
    // Construct Complete Message
    // ----------------------------------------------

    return SomeIpMessage(
        header,
        std::move(payload)
    );
}

} // namespace SilKitSomeIp