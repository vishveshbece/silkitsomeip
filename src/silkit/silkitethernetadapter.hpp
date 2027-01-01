#pragma once

#include "silkit_someip/SomeIpTypes.hpp"
#include "silkit_someip/SomeIpConfig.hpp"

#include "silkit/SilKit.hpp"
#include "silkit/services/ethernet/all.hpp"

#include <cstdint>
#include <functional>
#include <mutex>
#include <condition_variable>
#include <string>
#include <vector>

namespace SilKitSomeIp
{

// ==================================================
// SIL Kit Ethernet Adapter
// ==================================================

class SilKitEthernetAdapter
{
public:

    // --------------------------------------------------
    // 1. Callback Types
    // --------------------------------------------------

    using FrameReceiveHandler =
        std::function<void(const Payload&)>;

    using LinkStateHandler =
        std::function<void(
            SilKit::Services::Ethernet::EthernetState
        )>;

    using FrameTransmitHandler =
        std::function<void(
            SilKit::Services::Ethernet::EthernetTransmitStatus
        )>;


    // --------------------------------------------------
    // 2. Constructor
    // --------------------------------------------------

    SilKitEthernetAdapter(
        SilKit::IParticipant* participant,
        const SomeIpConfig& config
    );


    // --------------------------------------------------
    // 3. Destructor
    // --------------------------------------------------

    ~SilKitEthernetAdapter();


    // --------------------------------------------------
    // 4. Disable Copying
    // --------------------------------------------------

    SilKitEthernetAdapter(
        const SilKitEthernetAdapter&
    ) = delete;

    SilKitEthernetAdapter& operator=(
        const SilKitEthernetAdapter&
    ) = delete;


    // --------------------------------------------------
    // 5. Controller Activation
    // --------------------------------------------------

    void Activate();

    void Deactivate();


    // --------------------------------------------------
    // 6. Send Ethernet Frame
    // --------------------------------------------------

    void SendFrame(
        const Payload& ethernetFrame
    );


    // --------------------------------------------------
    // 7. Register Receive Callback
    // --------------------------------------------------

    void SetFrameReceiveHandler(
        FrameReceiveHandler handler
    );


    // --------------------------------------------------
    // 8. Register Link-State Callback
    // --------------------------------------------------

    void SetLinkStateHandler(
        LinkStateHandler handler
    );


    // --------------------------------------------------
    // 9. Register Transmission Callback
    // --------------------------------------------------

    void SetFrameTransmitHandler(
        FrameTransmitHandler handler
    );


    // --------------------------------------------------
    // 10. Controlled Callback and Controller Shutdown
    // --------------------------------------------------

    void Shutdown() noexcept;


    // --------------------------------------------------
    // 9. Access Underlying Controller
    // --------------------------------------------------

    SilKit::Services::Ethernet::IEthernetController*
    GetEthernetController() const;


private:

    // --------------------------------------------------
    // 10. SIL Kit Participant
    // --------------------------------------------------

    SilKit::IParticipant* _participant{nullptr};


    // --------------------------------------------------
    // 11. Ethernet Controller
    // --------------------------------------------------

    SilKit::Services::Ethernet::IEthernetController*
        _ethernetController{nullptr};


    // --------------------------------------------------
    // 12. Configuration
    // --------------------------------------------------

    SomeIpConfig _config;


    // --------------------------------------------------
    // 13. Application Callbacks
    // --------------------------------------------------

    FrameReceiveHandler _frameReceiveHandler;

    LinkStateHandler _linkStateHandler;

    FrameTransmitHandler _frameTransmitHandler;


    // --------------------------------------------------
    // 14. Handler Registration IDs
    // --------------------------------------------------

    SilKit::Services::HandlerId
        _frameHandlerId{};

    SilKit::Services::HandlerId
        _stateHandlerId{};

    SilKit::Services::HandlerId
        _transmitHandlerId{};


    // --------------------------------------------------
    // 15. Handler Registration State
    // --------------------------------------------------

    bool _frameHandlerRegistered{false};

    bool _stateHandlerRegistered{false};

    bool _transmitHandlerRegistered{false};


    // --------------------------------------------------
    // 16. Callback Drain State
    // --------------------------------------------------

    mutable std::mutex _callbackMutex;

    std::condition_variable _callbackCondition;

    std::size_t _activeCallbackCount{0};

    bool _callbacksStopped{false};


    // --------------------------------------------------
    // 17. Controller and Link State
    // --------------------------------------------------

    bool _controllerActivated{false};

    bool _linkUp{false};


    // --------------------------------------------------
    // 16. Thread Synchronization
    // --------------------------------------------------

    mutable std::mutex _mutex;


    // --------------------------------------------------
    // 17. Internal Frame Callback
    // --------------------------------------------------

    void HandleFrame(
        const SilKit::Services::Ethernet::
            EthernetFrameEvent& event
    );


    // --------------------------------------------------
    // 18. Internal Link-State Callback
    // --------------------------------------------------

    void HandleStateChange(
        const SilKit::Services::Ethernet::
            EthernetStateChangeEvent& event
    );


    // --------------------------------------------------
    // 19. Internal Transmission Callback
    // --------------------------------------------------

    void HandleTransmit(
        const SilKit::Services::Ethernet::
            EthernetFrameTransmitEvent& event
    );


    // --------------------------------------------------
    // 20. Callback Lifetime Helpers
    // --------------------------------------------------

    bool BeginCallback();

    void EndCallback() noexcept;

};

} // namespace SilKitSomeIp