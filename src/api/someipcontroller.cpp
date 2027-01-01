#include "SomeIpController.hpp"
#include "SomeIpCodec.hpp"
#include "SomeIpHeader.hpp"
#include "SomeIpMessage.hpp"

#include <utility>

namespace SilKitSomeIp
{

// ==================================================
// 1. Standalone Constructor
// ==================================================

SomeIpController::SomeIpController(
    const SomeIpConfig& config
)
    : _config(config)
{
    if (_config.controllerName.empty())
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "SOME/IP controller name cannot be empty"
        );
    }

    if (_config.networkName.empty())
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "Ethernet network name cannot be empty"
        );
    }

    if (_config.localIpAddress.empty())
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "Local IP address cannot be empty"
        );
    }

    if (_config.localPort == 0)
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "Local SOME/IP port cannot be zero"
        );
    }
}


// ==================================================
// 2. Constructor with Transport
// ==================================================

SomeIpController::SomeIpController(
    const SomeIpConfig& config,
    std::unique_ptr<ITransport> transport
)
    : SomeIpController(config)
{
    if (!transport)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "Transport cannot be null"
        );
    }

    _transport = std::move(transport);

    // Register the transport receive callback.
    //
    // When the transport receives SOME/IP bytes,
    // it will forward them to this controller.

    _transport->SetReceiveHandler(
        [this](const TransportMessage& message)
        {
            HandleTransportMessage(message);
        }
    );
}


// ==================================================
// 3. Destructor
// ==================================================

SomeIpController::~SomeIpController()
{
    if (_transport)
    {
        try
        {
            _transport->Stop();
        }
        catch (...)
        {
            // Destructors must not throw.
        }

        // Remove the callback capturing this object.
        //
        // The concrete transport must guarantee that
        // no callback is executing after Stop returns.

        try
        {
            _transport->SetReceiveHandler({});
        }
        catch (...)
        {
            // Destructors must not throw.
        }
    }
}


// ==================================================
// 4. OfferService
// ==================================================

void SomeIpController::OfferService(
    ServiceId serviceId,
    InstanceId instanceId
)
{
    std::lock_guard<std::mutex> lock(_mutex);

    ServiceKey key{
        serviceId,
        instanceId
    };

    auto result = _offeredServices.insert(key);

    if (!result.second)
    {
        throw SomeIpError(
            ErrorCode::ServiceAlreadyExists,
            "Service instance is already offered"
        );
    }
}


// ==================================================
// 5. StopOfferService
// ==================================================

void SomeIpController::StopOfferService(
    ServiceId serviceId,
    InstanceId instanceId
)
{
    std::lock_guard<std::mutex> lock(_mutex);

    ServiceKey key{
        serviceId,
        instanceId
    };

    auto removed = _offeredServices.erase(key);

    if (removed == 0)
    {
        throw SomeIpError(
            ErrorCode::ServiceNotFound,
            "Service instance is not currently offered"
        );
    }
}


// ==================================================
// 6. RegisterMethodHandler
// ==================================================

void SomeIpController::RegisterMethodHandler(
    ServiceId serviceId,
    InstanceId instanceId,
    MethodId methodId,
    MethodHandler handler
)
{
    if (!handler)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "Method handler cannot be empty"
        );
    }

    if (methodId >= 0x8000)
    {
        throw SomeIpError(
            ErrorCode::InvalidMethodId,
            "Method ID must be below 0x8000"
        );
    }

    std::lock_guard<std::mutex> lock(_mutex);

    MethodKey key{
        serviceId,
        instanceId,
        methodId
    };

    auto result = _methodHandlers.emplace(
        key,
        std::move(handler)
    );

    if (!result.second)
    {
        throw SomeIpError(
            ErrorCode::MethodAlreadyRegistered,
            "Method handler is already registered"
        );
    }
}


// ==================================================
// 7. RequestMethod
// ==================================================

void SomeIpController::RequestMethod(
    ServiceId serviceId,
    InstanceId instanceId,
    MethodId methodId,
    const Payload& payload,
    ResponseHandler responseHandler
)
{
    if (!responseHandler)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "Response handler cannot be empty"
        );
    }

    if (methodId >= 0x8000)
    {
        throw SomeIpError(
            ErrorCode::InvalidMethodId,
            "Invalid SOME/IP method identifier"
        );
    }

    if (!_transport)
    {
        throw SomeIpError(
            ErrorCode::TransportNotInitialized,
            "No transport is attached to this controller"
        );
    }

    std::uint32_t requestId = 0;

    {
        std::lock_guard<std::mutex> lock(_mutex);

        const SessionId sessionId =
            _nextSessionId++;

        if (_nextSessionId == 0)
            _nextSessionId = 1;

        requestId =
            (static_cast<std::uint32_t>(
                _config.clientId
            ) << 16)
            |
            static_cast<std::uint32_t>(
                sessionId
            );

        _pendingRequests.emplace(
            requestId,
            PendingRequest{
                serviceId,
                methodId,
                responseHandler
            }
        );
    }

    SomeIpHeader header;
    header.serviceId = serviceId;
    header.methodId = methodId;
    header.clientId = _config.clientId;
    header.sessionId =
        static_cast<SessionId>(
            requestId & 0xFFFF
        );
    header.protocolVersion = 0x01;
    header.interfaceVersion = 0x01;
    header.messageType =
        MessageType::Request;
    header.returnCode =
        ReturnCode::Ok;

    SomeIpMessage message(
        header,
        payload
    );

    const Payload encoded =
        SomeIpCodec::Encode(
            message
        );

    TransportEndpoint source;
    source.ipAddress =
        _config.localIpAddress;
    source.port =
        _config.localPort;
    source.protocol =
        TransportProtocol::UDP;

    TransportEndpoint destination;
    destination.ipAddress =
        "255.255.255.255";
    destination.port =
        _config.localPort == 30501
            ? 30502
            : 30501;
    destination.protocol =
        TransportProtocol::UDP;

    _transport->Send(
        source,
        destination,
        encoded
    );
}


// ==================================================
// 8. FindService
// ==================================================

void SomeIpController::FindService(
    ServiceId serviceId,
    InstanceId instanceId
)
{
    throw SomeIpError(
        ErrorCode::NotImplemented,
        "SOME/IP Service Discovery is not implemented yet"
    );
}


// ==================================================
// 9. RegisterEvent
// ==================================================

void SomeIpController::RegisterEvent(
    ServiceId serviceId,
    InstanceId instanceId,
    EventId eventId,
    EventGroupId eventGroupId
)
{
    if (eventId < 0x8000)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "SOME/IP event ID must be at least 0x8000"
        );
    }

    std::lock_guard<std::mutex> lock(_mutex);

    EventKey key{
        serviceId,
        instanceId,
        eventId
    };

    auto result = _registeredEvents.emplace(
        key,
        eventGroupId
    );

    if (!result.second)
    {
        throw SomeIpError(
            ErrorCode::InvalidState,
            "Event is already registered"
        );
    }
}


// ==================================================
// 10. SubscribeEventGroup
// ==================================================

void SomeIpController::SubscribeEventGroup(
    ServiceId serviceId,
    InstanceId instanceId,
    EventGroupId eventGroupId,
    EventHandler handler
)
{
    if (!handler)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "Event handler cannot be empty"
        );
    }

    std::lock_guard<std::mutex> lock(_mutex);

    EventGroupKey key{
        serviceId,
        instanceId,
        eventGroupId
    };

    auto result = _eventHandlers.emplace(
        key,
        std::move(handler)
    );

    if (!result.second)
    {
        throw SomeIpError(
            ErrorCode::InvalidState,
            "Event group callback is already registered"
        );
    }

    // This only stores a local callback.
    // No SOME/IP-SD subscription is sent yet.
}


// ==================================================
// 11. NotifyEvent
// ==================================================

void SomeIpController::NotifyEvent(
    ServiceId serviceId,
    InstanceId instanceId,
    EventId eventId,
    const Payload& payload
)
{
    {
        std::lock_guard<std::mutex> lock(_mutex);

        EventKey key{
            serviceId,
            instanceId,
            eventId
        };

        if (_registeredEvents.find(key) ==
            _registeredEvents.end())
        {
            throw SomeIpError(
                ErrorCode::EventNotRegistered,
                "Event has not been registered"
            );
        }
    }

    if (!_transport)
    {
        throw SomeIpError(
            ErrorCode::TransportNotInitialized,
            "No transport is attached"
        );
    }

    SomeIpHeader header;
    header.serviceId = serviceId;
    header.methodId = eventId;
    header.clientId = _config.clientId;
    header.sessionId = 0;
    header.protocolVersion = 0x01;
    header.interfaceVersion = 0x01;
    header.messageType =
        MessageType::Notification;
    header.returnCode =
        ReturnCode::Ok;

    SomeIpMessage message(
        header,
        payload
    );

    const Payload encoded =
        SomeIpCodec::Encode(
            message
        );

    TransportEndpoint source;
    source.ipAddress =
        _config.localIpAddress;
    source.port =
        _config.localPort;
    source.protocol =
        TransportProtocol::UDP;

    TransportEndpoint destination;
    destination.ipAddress =
        "255.255.255.255";
    destination.port =
        _config.localPort == 30501
            ? 30502
            : 30501;
    destination.protocol =
        TransportProtocol::UDP;

    _transport->Send(
        source,
        destination,
        encoded
    );
}


// ==================================================
// 12. Initialize Transport
// ==================================================

void SomeIpController::InitializeTransport()
{
    if (!_transport)
    {
        throw SomeIpError(
            ErrorCode::TransportNotInitialized,
            "No transport is attached"
        );
    }

    _transport->Initialize();
}


// ==================================================
// 13. Start Transport
// ==================================================

void SomeIpController::StartTransport()
{
    if (!_transport)
    {
        throw SomeIpError(
            ErrorCode::TransportNotInitialized,
            "No transport is attached"
        );
    }

    _transport->Start();
}


// ==================================================
// 14. Stop Transport
// ==================================================

void SomeIpController::StopTransport()
{
    if (_transport)
    {
        _transport->Stop();
    }
}


// ==================================================
// 15. Query Transport State
// ==================================================

bool SomeIpController::IsTransportRunning() const
{
    if (!_transport)
    {
        return false;
    }

    return _transport->IsRunning();
}


// ==================================================
// 16. Handle Received Transport Message
// ==================================================

void SomeIpController::HandleTransportMessage(
    const TransportMessage& message
)
{
    try
    {
        SomeIpMessage decoded =
            SomeIpCodec::Decode(
                message.payload
            );

        const SomeIpHeader& header =
            decoded.GetHeader();

        if (header.messageType ==
            MessageType::Request)
        {
            MethodHandler handler;
            bool serviceOffered = false;

            {
                std::lock_guard<std::mutex> lock(
                    _mutex
                );

                for (const auto& offered :
                     _offeredServices)
                {
                    if (offered.first ==
                        header.serviceId)
                    {
                        serviceOffered = true;
                        break;
                    }
                }

                for (const auto& entry :
                     _methodHandlers)
                {
                    const auto& key =
                        entry.first;

                    if (std::get<0>(key) ==
                            header.serviceId &&
                        std::get<2>(key) ==
                            header.methodId)
                    {
                        handler =
                            entry.second;
                        break;
                    }
                }
            }

            Response response;
            response.serviceId =
                header.serviceId;
            response.methodId =
                header.methodId;
            response.clientId =
                header.clientId;
            response.sessionId =
                header.sessionId;

            if (!serviceOffered)
            {
                response.returnCode =
                    ReturnCode::UnknownService;
            }
            else if (!handler)
            {
                response.returnCode =
                    ReturnCode::UnknownMethod;
            }
            else
            {
                Request request;
                request.serviceId =
                    header.serviceId;
                request.instanceId =
                    0;
                request.methodId =
                    header.methodId;
                request.clientId =
                    header.clientId;
                request.sessionId =
                    header.sessionId;
                request.payload =
                    decoded.GetPayload();

                try
                {
                    response =
                        handler(request);
                }
                catch (...)
                {
                    response.returnCode =
                        ReturnCode::NotOk;
                    response.payload.clear();
                }
            }

            SomeIpHeader responseHeader;
            responseHeader.serviceId =
                response.serviceId;
            responseHeader.methodId =
                response.methodId;
            responseHeader.clientId =
                response.clientId;
            responseHeader.sessionId =
                response.sessionId;
            responseHeader.protocolVersion =
                0x01;
            responseHeader.interfaceVersion =
                0x01;
            responseHeader.messageType =
                MessageType::Response;
            responseHeader.returnCode =
                response.returnCode;

            SomeIpMessage responseMessage(
                responseHeader,
                response.payload
            );

            if (_transport)
            {
                TransportEndpoint source;
                source.ipAddress =
                    message.destination.ipAddress;
                source.port =
                    message.destination.port;
                source.protocol =
                    TransportProtocol::UDP;

                TransportEndpoint destination =
                    message.source;

                _transport->Send(
                    source,
                    destination,
                    SomeIpCodec::Encode(
                        responseMessage
                    )
                );
            }

            return;
        }

        if (header.messageType ==
            MessageType::Response ||
            header.messageType ==
            MessageType::Error)
        {
            const std::uint32_t requestId =
                (static_cast<std::uint32_t>(
                    header.clientId
                ) << 16)
                |
                static_cast<std::uint32_t>(
                    header.sessionId
                );

            ResponseHandler handler;

            {
                std::lock_guard<std::mutex> lock(
                    _mutex
                );

                auto pending =
                    _pendingRequests.find(
                        requestId
                    );

                if (pending ==
                    _pendingRequests.end())
                {
                    return;
                }

                handler =
                    pending->second.responseHandler;

                _pendingRequests.erase(
                    pending
                );
            }

            if (handler)
            {
                Response response;
                response.serviceId =
                    header.serviceId;
                response.methodId =
                    header.methodId;
                response.clientId =
                    header.clientId;
                response.sessionId =
                    header.sessionId;
                response.returnCode =
                    header.returnCode;
                response.payload =
                    decoded.GetPayload();

                handler(response);
            }

            return;
        }

        if (header.messageType ==
            MessageType::Notification)
        {
            EventHandler handler;

            {
                std::lock_guard<std::mutex> lock(
                    _mutex
                );

                for (const auto& eventEntry :
                     _registeredEvents)
                {
                    if (std::get<0>(
                            eventEntry.first
                        ) ==
                        header.serviceId &&
                        std::get<2>(
                            eventEntry.first
                        ) ==
                        header.methodId)
                    {
                        EventGroupKey key{
                            std::get<0>(
                                eventEntry.first
                            ),
                            std::get<1>(
                                eventEntry.first
                            ),
                            eventEntry.second
                        };

                        auto subscription =
                            _eventHandlers.find(
                                key
                            );

                        if (subscription !=
                            _eventHandlers.end())
                        {
                            handler =
                                subscription->second;
                            break;
                        }
                    }
                }
            }

            if (handler)
            {
                handler(
                    decoded.GetPayload()
                );
            }
        }
    }
    catch (const SomeIpError& error)
    {
        // Malformed or unsupported incoming
        // messages are ignored until an error
        // callback policy is exposed.
        (void)error;
    }
}

} // namespace SilKitSomeIp