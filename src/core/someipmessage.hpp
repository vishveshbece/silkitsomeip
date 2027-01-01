#pragma once

#include "SomeIpHeader.hpp"

#include "silkit_someip/SomeIpTypes.hpp"

#include <cstddef>
#include <utility>

namespace SilKitSomeIp
{

// ==================================================
// Complete SOME/IP Message
// ==================================================

class SomeIpMessage
{
public:

    // --------------------------------------------------
    // 1. Default Constructor
    // --------------------------------------------------

    SomeIpMessage() = default;


    // --------------------------------------------------
    // 2. Constructor with Header and Payload
    // --------------------------------------------------

    SomeIpMessage(
        SomeIpHeader header,
        Payload payload
    )
        : _header(std::move(header)),
          _payload(std::move(payload))
    {
        UpdateLength();
    }


    // --------------------------------------------------
    // 3. Access Header
    // --------------------------------------------------

    const SomeIpHeader& GetHeader() const
    {
        return _header;
    }


    // --------------------------------------------------
    // 4. Set Header
    // --------------------------------------------------

    void SetHeader(const SomeIpHeader& header)
    {
        _header = header;

        UpdateLength();
    }


    // --------------------------------------------------
    // 5. Access Payload
    // --------------------------------------------------

    const Payload& GetPayload() const
    {
        return _payload;
    }


    // --------------------------------------------------
    // 6. Set Payload
    // --------------------------------------------------

    void SetPayload(Payload payload)
    {
        _payload = std::move(payload);

        UpdateLength();
    }


    // --------------------------------------------------
    // 7. Get Complete Message Size
    // --------------------------------------------------

    std::size_t GetTotalSize() const
    {
        return SomeIpHeader::HeaderSize
             + _payload.size();
    }


    // --------------------------------------------------
    // 8. Update SOME/IP Length Field
    // --------------------------------------------------

    void UpdateLength()
    {
        _header.SetPayloadLength(
            _payload.size()
        );
    }


private:

    // --------------------------------------------------
    // SOME/IP Header
    // --------------------------------------------------

    SomeIpHeader _header;


    // --------------------------------------------------
    // Application Payload
    // --------------------------------------------------

    Payload _payload;

};

} // namespace SilKitSomeIp