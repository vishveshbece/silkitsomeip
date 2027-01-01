#pragma once

#include "SomeIpTypes.hpp"

#include <functional>
#include <cstdint>

namespace SilKitSomeIp
{

class ISomeIpController
{
public:

    // --------------------------------------------------
    // 1. Virtual Destructor
    // --------------------------------------------------

    virtual ~ISomeIpController() = default;


    // --------------------------------------------------
    // 2. Service Management
    // --------------------------------------------------

    virtual void OfferService(
        ServiceId serviceId,
        InstanceId instanceId
    ) = 0;


    virtual void StopOfferService(
        ServiceId serviceId,
        InstanceId instanceId
    ) = 0;


    // --------------------------------------------------
    // 3. Server Method Registration
    // --------------------------------------------------

    virtual void RegisterMethodHandler(
        ServiceId serviceId,
        InstanceId instanceId,
        MethodId methodId,
        MethodHandler handler
    ) = 0;


    // --------------------------------------------------
    // 4. Client Request
    // --------------------------------------------------

    virtual void RequestMethod(
        ServiceId serviceId,
        InstanceId instanceId,
        MethodId methodId,
        const Payload& payload,
        ResponseHandler responseHandler
    ) = 0;


    // --------------------------------------------------
    // 5. Service Discovery
    // --------------------------------------------------

    virtual void FindService(
        ServiceId serviceId,
        InstanceId instanceId
    ) = 0;


    // --------------------------------------------------
    // 6. Event Registration
    // --------------------------------------------------

    virtual void RegisterEvent(
        ServiceId serviceId,
        InstanceId instanceId,
        EventId eventId,
        EventGroupId eventGroupId
    ) = 0;


    // --------------------------------------------------
    // 7. Event Subscription
    // --------------------------------------------------

    virtual void SubscribeEventGroup(
        ServiceId serviceId,
        InstanceId instanceId,
        EventGroupId eventGroupId,
        EventHandler handler
    ) = 0;


    // --------------------------------------------------
    // 8. Event Notification
    // --------------------------------------------------

    virtual void NotifyEvent(
        ServiceId serviceId,
        InstanceId instanceId,
        EventId eventId,
        const Payload& payload
    ) = 0;

};

} // namespace SilKitSomeIp