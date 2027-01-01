#include "SomeIpSdCodec.hpp"

#include "silkit_someip/SomeIpError.hpp"

#include <limits>

namespace SilKitSomeIp
{

void SomeIpSdCodec::WriteUint16(
    Payload& buffer,
    std::uint16_t value
)
{
    buffer.push_back(
        static_cast<std::uint8_t>(
            value >> 8
        )
    );
    buffer.push_back(
        static_cast<std::uint8_t>(
            value
        )
    );
}

void SomeIpSdCodec::WriteUint32(
    Payload& buffer,
    std::uint32_t value
)
{
    buffer.push_back(
        static_cast<std::uint8_t>(
            value >> 24
        )
    );
    buffer.push_back(
        static_cast<std::uint8_t>(
            value >> 16
        )
    );
    buffer.push_back(
        static_cast<std::uint8_t>(
            value >> 8
        )
    );
    buffer.push_back(
        static_cast<std::uint8_t>(
            value
        )
    );
}

std::uint16_t SomeIpSdCodec::ReadUint16(
    const Payload& buffer,
    std::size_t offset
)
{
    if (offset > buffer.size() ||
        buffer.size() - offset < 2)
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "Truncated SOME/IP-SD uint16"
        );
    }

    return
        (static_cast<std::uint16_t>(
            buffer[offset]
        ) << 8)
        |
        static_cast<std::uint16_t>(
            buffer[offset + 1]
        );
}

std::uint32_t SomeIpSdCodec::ReadUint32(
    const Payload& buffer,
    std::size_t offset
)
{
    if (offset > buffer.size() ||
        buffer.size() - offset < 4)
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "Truncated SOME/IP-SD uint32"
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

Payload SomeIpSdCodec::Encode(
    const SomeIpSdMessage& message
)
{
    Payload entries;

    for (const auto& entry :
         message.entries)
    {
        entries.push_back(
            static_cast<std::uint8_t>(
                entry.type
            )
        );
        entries.push_back(
            entry.indexFirst
        );
        entries.push_back(
            entry.indexSecond
        );
        entries.push_back(
            static_cast<std::uint8_t>(
                message.options.empty()
                    ? 0x00
                    : 0x10   // high nibble: options in run 1
            )
        );
        WriteUint16(
            entries,
            entry.serviceId
        );
        WriteUint16(
            entries,
            entry.instanceId
        );
        entries.push_back(
            entry.majorVersion
        );
        entries.push_back(
            static_cast<std::uint8_t>(
                entry.ttl >> 16
            )
        );
        entries.push_back(
            static_cast<std::uint8_t>(
                entry.ttl >> 8
            )
        );
        entries.push_back(
            static_cast<std::uint8_t>(
                entry.ttl
            )
        );
        WriteUint32(
            entries,
            entry.minorVersion
        );
    }

    Payload options;

    for (const auto& option :
         message.options)
    {
        if (option.type !=
            SdOptionType::IPv4Endpoint)
        {
            throw SomeIpError(
                ErrorCode::InvalidDiscoveryMessage,
                "Unsupported SOME/IP-SD option type"
            );
        }

        WriteUint16(options, 9);   // length: bytes after the type field
        options.push_back(static_cast<std::uint8_t>(option.type));
        options.push_back(0);      // reserved
        options.insert(
            options.end(),
            option.ipv4.begin(),
            option.ipv4.end()
        );
        options.push_back(0);      // reserved
        options.push_back(
            option.tcp ? 0x06 : 0x11
        );
        WriteUint16(
            options,
            option.port
        );
    }

    if (entries.size() >
        std::numeric_limits<std::uint32_t>::max())
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "SOME/IP-SD entries exceed uint32 length"
        );
    }

    if (options.size() >
        std::numeric_limits<std::uint32_t>::max())
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "SOME/IP-SD options exceed uint32 length"
        );
    }

    Payload payload;
    payload.reserve(
        12 +
        entries.size() +
        options.size()
    );

    payload.push_back(
        static_cast<std::uint8_t>(
            message.flags
        )
    );
    payload.push_back(0);
    payload.push_back(0);
    payload.push_back(0);

    WriteUint32(
        payload,
        static_cast<std::uint32_t>(
            entries.size()
        )
    );
    payload.insert(
        payload.end(),
        entries.begin(),
        entries.end()
    );
    WriteUint32(
        payload,
        static_cast<std::uint32_t>(
            options.size()
        )
    );
    payload.insert(
        payload.end(),
        options.begin(),
        options.end()
    );

    return payload;
}

SomeIpSdMessage SomeIpSdCodec::Decode(
    const Payload& payload
)
{
    if (payload.size() < 12)
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "SOME/IP-SD payload is too short"
        );
    }

    SomeIpSdMessage message;
    message.flags =
        payload[0];

    std::size_t offset = 4;

    const std::uint32_t entriesLength =
        ReadUint32(
            payload,
            offset
        );
    offset += 4;

    if (entriesLength %
        16 != 0 ||
        entriesLength >
        payload.size() - offset)
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "Invalid SOME/IP-SD entries length"
        );
    }

    const std::size_t entriesEnd =
        offset + entriesLength;

    while (offset <
           entriesEnd)
    {
        SomeIpSdEntry entry;
        entry.type =
            static_cast<SdEntryType>(
                payload[offset]
            );
        entry.indexFirst =
            payload[offset + 1];
        entry.indexSecond =
            payload[offset + 2];

        entry.serviceId =
            ReadUint16(
                payload,
                offset + 4
            );
        entry.instanceId =
            ReadUint16(
                payload,
                offset + 6
            );
        entry.majorVersion =
            payload[offset + 8];
        entry.ttl =
            (static_cast<std::uint32_t>(
                payload[offset + 9]
            ) << 16)
            |
            (static_cast<std::uint32_t>(
                payload[offset + 10]
            ) << 8)
            |
            static_cast<std::uint32_t>(
                payload[offset + 11]
            );
        entry.minorVersion =
            ReadUint32(
                payload,
                offset + 12
            );

        message.entries.push_back(
            entry
        );

        offset += 16;
    }

    if (entriesEnd >
        payload.size() - 4)
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "Missing SOME/IP-SD options length"
        );
    }

    offset = entriesEnd;

    const std::uint32_t optionsLength =
        ReadUint32(
            payload,
            offset
        );
    offset += 4;

    if (optionsLength >
        payload.size() - offset)
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "Invalid SOME/IP-SD options length"
        );
    }

    const std::size_t optionsEnd =
        offset + optionsLength;

    while (offset <
           optionsEnd)
    {
        if (optionsEnd - offset < 3)
        {
            throw SomeIpError(
                ErrorCode::InvalidDiscoveryMessage,
                "Truncated SOME/IP-SD option"
            );
        }

        const std::uint16_t length =
            ReadUint16(
                payload,
                offset
            );
        const SdOptionType type =
            static_cast<SdOptionType>(
                payload[offset + 2]
            );
        const std::size_t totalLength =
            3 + length;

        if (length < 1 ||
            totalLength >
            optionsEnd - offset)
        {
            throw SomeIpError(
                ErrorCode::InvalidDiscoveryMessage,
                "Invalid SOME/IP-SD option length"
            );
        }

        if (type ==
            SdOptionType::IPv4Endpoint &&
            length == 9)
        {
            SomeIpSdOption option;
            option.type =
                SdOptionType::IPv4Endpoint;

            for (std::size_t index = 0;
                 index < 4;
                 ++index)
            {
                option.ipv4[index] =
                    payload[
                        offset + 4 + index
                    ];
            }

            option.port =
                ReadUint16(
                    payload,
                    offset + 10
                );
            option.tcp =
                payload[offset + 9] ==
                0x06;

            message.options.push_back(
                option
            );
        }

        offset += totalLength;
    }

    if (offset != optionsEnd)
    {
        throw SomeIpError(
            ErrorCode::InvalidDiscoveryMessage,
            "SOME/IP-SD option parsing "
            "did not consume options"
        );
    }

    return message;
}

} // namespace SilKitSomeIp
