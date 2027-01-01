#pragma once

#include "silkit_someip/ISomeIpController.hpp"
#include "silkit_someip/SomeIpConfig.hpp"
#include "silkit_someip/ITransport.hpp"
#include "silkit_someip/SomeIpError.hpp"

#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <tuple>
#include <utility>
#include <cstdint>

namespace SilKitSomeIp
{

// ==================================================
// SOME/IP Controller Implementation
// ==================================================

class SomeIpController final : public ISomeIpController
{
public:

    // --------------------------------------------------
    // 1. Standalone Constructor
    // --------------------------------------------------

    explicit SomeIpController(
        const SomeIpConfig& config
    );


    // --------------------------------------------------
    // 2. Constructor with Transport
    // --------------------------------------------------

    SomeIpController(
        const SomeIpConfig& config,
        std::unique_ptr<ITransport> transport
    );


    // --------------------------------------------------
    // 3. Destructor
    // --------------------------------------------------

    ~SomeIpController() override;


    // --------------------------------------------------
    // 4. Disable Copying
    // --------------------------------------------------

    SomeIpController(
        const SomeIpController&
    ) = delete;

    SomeIpController& operator=(
        const SomeIpController&
    ) = delete;


    // --------------------------------------------------
    // 5. Service Management
    // --------------------------------------------------

    void OfferService(
        ServiceId serviceId,
        InstanceId instanceId
    ) override;


    void StopOfferService(
        ServiceId serviceId,
        InstanceId instanceId
    ) override;


    // --------------------------------------------------
    // 6. Method Registration
    // --------------------------------------------------

    void RegisterMethodHandler(
        ServiceId serviceId,
        InstanceId instanceId,
        MethodId methodId,
        MethodHandler handler
    ) override;


    // --------------------------------------------------
    // 7. Client Request
    // --------------------------------------------------

    void RequestMethod(
        ServiceId serviceId,
        InstanceId instanceId,
        MethodId methodId,
        const Payload& payload,
        ResponseHandler responseHandler
    ) override;


    // --------------------------------------------------
    // 8. Service Discovery
    // --------------------------------------------------

    void FindService(
        ServiceId serviceId,
        InstanceId instanceId
    ) override;


    // --------------------------------------------------
    // 9. Event Registration
    // --------------------------------------------------

    void RegisterEvent(
        ServiceId serviceId,
        InstanceId instanceId,
        EventId eventId,
        EventGroupId eventGroupId
    ) override;


    // --------------------------------------------------
    // 10. Event Subscription
    // --------------------------------------------------

    void SubscribeEventGroup(
        ServiceId serviceId,
        InstanceId instanceId,
        EventGroupId eventGroupId,
        EventHandler handler
    ) override;


    // --------------------------------------------------
    // 11. Event Notification
    // --------------------------------------------------

    void NotifyEvent(
        ServiceId serviceId,
        InstanceId instanceId,
        EventId eventId,
        const Payload& payload
    ) override;


    // --------------------------------------------------
    // 12. Transport Initialization
    // --------------------------------------------------

    void InitializeTransport();


    // --------------------------------------------------
    // 13. Transport Startup
    // --------------------------------------------------

    void StartTransport();


    // --------------------------------------------------
    // 14. Transport Shutdown
    // --------------------------------------------------

    void StopTransport();


    // --------------------------------------------------
    // 15. Query Transport State
    // --------------------------------------------------

    bool IsTransportRunning() const;


private:

    // ==================================================
    // Configuration
    // ==================================================

    SomeIpConfig _config;


    // ==================================================
    // Transport Ownership
    // ==================================================

    std::unique_ptr<ITransport> _transport;


    // ==================================================
    // Synchronization
    // ==================================================

    mutable std::mutex _mutex;


    // ==================================================
    // Service Registry
    // ==================================================

    using ServiceKey =
        std::pair<ServiceId, InstanceId>;

    std::set<ServiceKey> _offeredServices;


    // ==================================================
    // Method Handler Registry
    // ==================================================

    using MethodKey =
        std::tuple<
            ServiceId,
            InstanceId,
            MethodId
        >;

    std::map<
        MethodKey,
        MethodHandler
    > _methodHandlers;


    // ==================================================
    // Event Registry
    // ==================================================

    using EventKey =
        std::tuple<
            ServiceId,
            InstanceId,
            EventId
        >;

    std::map<
        EventKey,
        EventGroupId
    > _registeredEvents;


    // ==================================================
    // Event Subscription Registry
    // ==================================================

    using EventGroupKey =
        std::tuple<
            ServiceId,
            InstanceId,
            EventGroupId
        >;

    std::map<
        EventGroupKey,
        EventHandler
    > _eventHandlers;


    // ==================================================
    // Pending Request Registry
    // ==================================================

    struct PendingRequest
    {
        ServiceId serviceId{};
        MethodId methodId{};
        ResponseHandler responseHandler;
    };

    std::map<
        std::uint32_t,
        PendingRequest
    > _pendingRequests;

    SessionId _nextSessionId{1};


    // ==================================================
    // Internal Transport Receive Handler
    // ==================================================

    void HandleTransportMessage(
        const TransportMessage& message
    );

};

} // namespace SilKitSomeIp