#pragma once

#include "silkit_someip/SomeIpTypes.hpp"

#include <cstdint>
#include <cstddef>

namespace SilKitSomeIp
{

// ==================================================
// SOME/IP Header
// ==================================================

struct SomeIpHeader
{
    // --------------------------------------------------
    // Message Identification
    // --------------------------------------------------

    ServiceId serviceId{0};

    MethodId methodId{0};


    // --------------------------------------------------
    // Message Length
    // --------------------------------------------------

    std::uint32_t length{8};


    // --------------------------------------------------
    // Request Identification
    // --------------------------------------------------

    ClientId clientId{0};

    SessionId sessionId{0};


    // --------------------------------------------------
    // Protocol Information
    // --------------------------------------------------

    std::uint8_t protocolVersion{0x01};

    std::uint8_t interfaceVersion{0x01};


    // --------------------------------------------------
    // Message Type
    // --------------------------------------------------

    MessageType messageType{
        MessageType::Request
    };


    // --------------------------------------------------
    // Return Code
    // --------------------------------------------------

    ReturnCode returnCode{
        ReturnCode::Ok
    };


    // --------------------------------------------------
    // SOME/IP Header Size
    // --------------------------------------------------

    static constexpr std::size_t HeaderSize = 16;


    // --------------------------------------------------
    // Generate Message ID
    // --------------------------------------------------

    std::uint32_t GetMessageId() const
    {
        return
            (static_cast<std::uint32_t>(serviceId) << 16)
            |
            static_cast<std::uint32_t>(methodId);
    }


    // --------------------------------------------------
    // Generate Request ID
    // --------------------------------------------------

    std::uint32_t GetRequestId() const
    {
        return
            (static_cast<std::uint32_t>(clientId) << 16)
            |
            static_cast<std::uint32_t>(sessionId);
    }


    // --------------------------------------------------
    // Set Message Length
    // --------------------------------------------------

    void SetPayloadLength(std::size_t payloadSize)
    {
        // The SOME/IP Length field includes:
        //
        // Client ID          2 bytes
        // Session ID         2 bytes
        // Protocol Version   1 byte
        // Interface Version  1 byte
        // Message Type       1 byte
        // Return Code        1 byte
        //
        // Total = 8 bytes

        constexpr std::uint32_t FixedLength = 8;

        if (payloadSize >
            static_cast<std::size_t>(
                UINT32_MAX - FixedLength))
        {
            throw SomeIpError(
                "SOME/IP payload exceeds maximum length"
            );
        }

        length =
            FixedLength +
            static_cast<std::uint32_t>(payloadSize);
    }


    // --------------------------------------------------
    // Get Payload Length
    // --------------------------------------------------

    std::size_t GetPayloadLength() const
    {
        if (length < 8)
        {
            throw SomeIpError(
                "Invalid SOME/IP message length"
            );
        }

        return static_cast<std::size_t>(length - 8);
    }

};

} // namespace SilKitSomeIp