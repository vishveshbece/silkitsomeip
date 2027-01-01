#pragma once

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <vector>
#include "SomeIpError.hpp"

namespace SilKitSomeIp
{

// --------------------------------------------------
// 1. SOME/IP Identifiers
// --------------------------------------------------

using ServiceId    = std::uint16_t;
using InstanceId   = std::uint16_t;
using MethodId     = std::uint16_t;
using EventId      = std::uint16_t;
using EventGroupId = std::uint16_t;

using ClientId     = std::uint16_t;
using SessionId    = std::uint16_t;


// --------------------------------------------------
// 2. SOME/IP Payload
// --------------------------------------------------

using Payload = std::vector<std::uint8_t>;


// --------------------------------------------------
// 3. SOME/IP Message Types
// --------------------------------------------------

enum class MessageType : std::uint8_t
{
    Request         = 0x00,
    RequestNoReturn = 0x01,
    Notification    = 0x02,
    Response        = 0x80,
    Error           = 0x81
};


// --------------------------------------------------
// 4. SOME/IP Return Codes
// --------------------------------------------------

enum class ReturnCode : std::uint8_t
{
    Ok                    = 0x00,
    NotOk                 = 0x01,
    UnknownService        = 0x02,
    UnknownMethod         = 0x03,
    NotReady              = 0x04,
    NotReachable          = 0x05,
    Timeout               = 0x06,
    WrongProtocolVersion  = 0x07,
    WrongInterfaceVersion = 0x08,
    MalformedMessage      = 0x09,
    WrongMessageType      = 0x0A
};


// --------------------------------------------------
// 5. SOME/IP Request
// --------------------------------------------------

struct Request
{
    ServiceId serviceId{};
    InstanceId instanceId{};
    MethodId methodId{};

    ClientId clientId{};
    SessionId sessionId{};

    Payload payload;
};


// --------------------------------------------------
// 6. SOME/IP Response
// --------------------------------------------------

struct Response
{
    ServiceId serviceId{};
    MethodId methodId{};

    ClientId clientId{};
    SessionId sessionId{};

    ReturnCode returnCode{ReturnCode::Ok};

    Payload payload;
};


// --------------------------------------------------
// 7. Callback Types
// --------------------------------------------------

// Executed when a server receives a method request.
using MethodHandler =
    std::function<Response(const Request&)>;


// Executed when a client receives a response.
using ResponseHandler =
    std::function<void(const Response&)>;


// Executed when a subscribed event is received.
using EventHandler =
    std::function<void(const Payload&)>;


// --------------------------------------------------
// 8. Error Handling
// --------------------------------------------------
}
