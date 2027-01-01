#pragma once

#include "SomeIpTypes.hpp"
#include "SomeIpConfig.hpp"
#include "SomeIpError.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <utility>

namespace SilKitSomeIp
{

// ==================================================
// 1. Transport Endpoint
// ==================================================

struct TransportEndpoint
{
    std::string ipAddress;

    std::uint16_t port{0};

    TransportProtocol protocol{
        TransportProtocol::UDP
    };
};


// ==================================================
// 2. Transport Message
// ==================================================

struct TransportMessage
{
    TransportEndpoint source;

    TransportEndpoint destination;

    Payload payload;
};


// ==================================================
// 3. Transport State
// ==================================================

enum class TransportState
{
    Created,

    Initialized,

    Running,

    Stopping,

    Stopped
};


// ==================================================
// 4. Transport Error Information
// ==================================================

struct TransportErrorInfo
{
    ErrorCode code{ErrorCode::None};

    std::string message;
};


// ==================================================
// 5. Transport Interface
// ==================================================

class ITransport
{
public:

    // ----------------------------------------------
    // Callback Types
    // ----------------------------------------------

    using ReceiveHandler =
        std::function<void(
            const TransportMessage&
        )>;

    using ErrorHandler =
        std::function<void(
            const TransportErrorInfo&
        )>;


    // ----------------------------------------------
    // Virtual Destructor
    // ----------------------------------------------

    virtual ~ITransport() = default;


    // ----------------------------------------------
    // Initialize Transport
    // ----------------------------------------------

    virtual void Initialize() = 0;


    // ----------------------------------------------
    // Start Transport
    // ----------------------------------------------

    virtual void Start() = 0;


    // ----------------------------------------------
    // Stop Transport
    // ----------------------------------------------

    virtual void Stop() = 0;


    // ----------------------------------------------
    // Send Encoded SOME/IP Bytes
    // ----------------------------------------------

    virtual void Send(
        const TransportEndpoint& source,
        const TransportEndpoint& destination,
        const Payload& payload
    ) = 0;


    // ----------------------------------------------
    // Register Receive Callback
    // ----------------------------------------------

    virtual void SetReceiveHandler(
        ReceiveHandler handler
    ) = 0;


    // ----------------------------------------------
    // Register Error Callback
    // ----------------------------------------------

    virtual void SetErrorHandler(
        ErrorHandler handler
    ) = 0;


    // ----------------------------------------------
    // Query Transport State
    // ----------------------------------------------

    virtual TransportState GetState() const = 0;


    // ----------------------------------------------
    // Query Running State
    // ----------------------------------------------

    bool IsRunning() const
    {
        return GetState() == TransportState::Running;
    }

};

} // namespace SilKitSomeIp