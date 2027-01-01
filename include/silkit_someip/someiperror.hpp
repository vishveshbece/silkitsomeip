#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>

namespace SilKitSomeIp
{

// ==================================================
// 1. Library Error Codes
// ==================================================

enum class ErrorCode : std::uint16_t
{
    // ----------------------------------------------
    // General Errors
    // ----------------------------------------------

    None = 0,

    Unknown,

    NotImplemented,

    InvalidArgument,

    InvalidConfiguration,

    InvalidState,


    // ----------------------------------------------
    // SOME/IP Protocol Errors
    // ----------------------------------------------

    InvalidMessage,

    InvalidMessageLength,

    UnsupportedProtocolVersion,

    UnsupportedMessageType,

    SerializationFailed,

    DeserializationFailed,


    // ----------------------------------------------
    // Service Errors
    // ----------------------------------------------

    ServiceAlreadyExists,

    ServiceNotFound,

    ServiceUnavailable,

    MethodAlreadyRegistered,

    MethodNotFound,

    InvalidMethodId,


    // ----------------------------------------------
    // Request Errors
    // ----------------------------------------------

    RequestTimeout,

    RequestCancelled,

    SessionIdUnavailable,

    InvalidResponse,


    // ----------------------------------------------
    // Transport Errors
    // ----------------------------------------------

    TransportNotInitialized,

    TransportNotRunning,

    InvalidEndpoint,

    ConnectionFailed,

    SendFailed,

    ReceiveFailed,

    LinkDown,


    // ----------------------------------------------
    // Service Discovery Errors
    // ----------------------------------------------

    DiscoveryFailed,

    ServiceOfferExpired,

    InvalidDiscoveryMessage,


    // ----------------------------------------------
    // Subscription Errors
    // ----------------------------------------------

    SubscriptionRejected,

    SubscriptionExpired,

    EventNotRegistered,


    // ----------------------------------------------
    // Simulation Errors
    // ----------------------------------------------

    SimulationNotReady,

    SimulationStopped,

    LifecycleError,

    TimeSynchronizationError
};


// ==================================================
// 2. SOME/IP Library Exception
// ==================================================

class SomeIpError : public std::runtime_error
{
public:

    // ----------------------------------------------
    // Constructor with Error Code and Message
    // ----------------------------------------------

    SomeIpError(
        ErrorCode code,
        std::string message
    )
        : std::runtime_error(message),
          _code(code)
    {
    }


    // ----------------------------------------------
    // Constructor with Message Only
    // ----------------------------------------------

    explicit SomeIpError(
        const std::string& message
    )
        : std::runtime_error(message),
          _code(ErrorCode::Unknown)
    {
    }


    // ----------------------------------------------
    // Get Error Code
    // ----------------------------------------------

    ErrorCode Code() const noexcept
    {
        return _code;
    }


private:

    ErrorCode _code{ErrorCode::Unknown};

};


// ==================================================
// 3. Error Information
// ==================================================

struct ErrorInfo
{
    ErrorCode code{ErrorCode::None};

    std::string message;
};


// ==================================================
// 4. Convert Error Code to String
// ==================================================

inline const char* ToString(ErrorCode code) noexcept
{
    switch (code)
    {
        case ErrorCode::None:
            return "None";

        case ErrorCode::Unknown:
            return "Unknown";

        case ErrorCode::NotImplemented:
            return "NotImplemented";

        case ErrorCode::InvalidArgument:
            return "InvalidArgument";

        case ErrorCode::InvalidConfiguration:
            return "InvalidConfiguration";

        case ErrorCode::InvalidState:
            return "InvalidState";

        case ErrorCode::InvalidMessage:
            return "InvalidMessage";

        case ErrorCode::InvalidMessageLength:
            return "InvalidMessageLength";

        case ErrorCode::UnsupportedProtocolVersion:
            return "UnsupportedProtocolVersion";

        case ErrorCode::UnsupportedMessageType:
            return "UnsupportedMessageType";

        case ErrorCode::SerializationFailed:
            return "SerializationFailed";

        case ErrorCode::DeserializationFailed:
            return "DeserializationFailed";

        case ErrorCode::ServiceAlreadyExists:
            return "ServiceAlreadyExists";

        case ErrorCode::ServiceNotFound:
            return "ServiceNotFound";

        case ErrorCode::ServiceUnavailable:
            return "ServiceUnavailable";

        case ErrorCode::MethodAlreadyRegistered:
            return "MethodAlreadyRegistered";

        case ErrorCode::MethodNotFound:
            return "MethodNotFound";

        case ErrorCode::InvalidMethodId:
            return "InvalidMethodId";

        case ErrorCode::RequestTimeout:
            return "RequestTimeout";

        case ErrorCode::RequestCancelled:
            return "RequestCancelled";

        case ErrorCode::SessionIdUnavailable:
            return "SessionIdUnavailable";

        case ErrorCode::InvalidResponse:
            return "InvalidResponse";

        case ErrorCode::TransportNotInitialized:
            return "TransportNotInitialized";

        case ErrorCode::TransportNotRunning:
            return "TransportNotRunning";

        case ErrorCode::InvalidEndpoint:
            return "InvalidEndpoint";

        case ErrorCode::ConnectionFailed:
            return "ConnectionFailed";

        case ErrorCode::SendFailed:
            return "SendFailed";

        case ErrorCode::ReceiveFailed:
            return "ReceiveFailed";

        case ErrorCode::LinkDown:
            return "LinkDown";

        case ErrorCode::DiscoveryFailed:
            return "DiscoveryFailed";

        case ErrorCode::ServiceOfferExpired:
            return "ServiceOfferExpired";

        case ErrorCode::InvalidDiscoveryMessage:
            return "InvalidDiscoveryMessage";

        case ErrorCode::SubscriptionRejected:
            return "SubscriptionRejected";

        case ErrorCode::SubscriptionExpired:
            return "SubscriptionExpired";

        case ErrorCode::EventNotRegistered:
            return "EventNotRegistered";

        case ErrorCode::SimulationNotReady:
            return "SimulationNotReady";

        case ErrorCode::SimulationStopped:
            return "SimulationStopped";

        case ErrorCode::LifecycleError:
            return "LifecycleError";

        case ErrorCode::TimeSynchronizationError:
            return "TimeSynchronizationError";
    }

    return "Unknown";
}

} // namespace SilKitSomeIp