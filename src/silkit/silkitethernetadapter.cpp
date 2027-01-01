#include "SilKitEthernetAdapter.hpp"

#include "silkit/util/Span.hpp"

#include <stdexcept>
#include <utility>

namespace SilKitSomeIp
{

using namespace SilKit::Services::Ethernet;


// ==================================================
// 1. Constructor
// ==================================================

SilKitEthernetAdapter::SilKitEthernetAdapter(
    SilKit::IParticipant* participant,
    const SomeIpConfig& config
)
    : _participant(participant),
      _config(config)
{
    // ----------------------------------------------
    // Validate participant
    // ----------------------------------------------

    if (_participant == nullptr)
    {
        throw SomeIpError(
            "SIL Kit participant cannot be null"
        );
    }

    if (_config.controllerName.empty())
    {
        throw SomeIpError(
            "Ethernet controller name cannot be empty"
        );
    }

    if (_config.networkName.empty())
    {
        throw SomeIpError(
            "Ethernet network name cannot be empty"
        );
    }

    // ----------------------------------------------
    // Create Ethernet Controller
    // ----------------------------------------------

    const std::string ethernetControllerName =
        _config.controllerName + "_Ethernet";

    _ethernetController =
        _participant->CreateEthernetController(
            ethernetControllerName,
            _config.networkName
        );

    if (_ethernetController == nullptr)
    {
        throw SomeIpError(
            "Failed to create SIL Kit Ethernet controller"
        );
    }

    // ----------------------------------------------
    // Register Ethernet Frame Handler
    // ----------------------------------------------

    _frameHandlerId =
        _ethernetController->AddFrameHandler(
            [this](
                IEthernetController*,
                const EthernetFrameEvent& event
            )
            {
                HandleFrame(event);
            }
        );

    _frameHandlerRegistered = true;

    // ----------------------------------------------
    // Register Ethernet State Handler
    // ----------------------------------------------

    try
    {
        _stateHandlerId =
            _ethernetController->AddStateChangeHandler(
                [this](
                    IEthernetController*,
                    const EthernetStateChangeEvent& event
                )
                {
                    HandleStateChange(event);
                }
            );

        _stateHandlerRegistered = true;

        _transmitHandlerId =
            _ethernetController->AddFrameTransmitHandler(
                [this](
                    IEthernetController*,
                    const EthernetFrameTransmitEvent& event
                )
                {
                    HandleTransmit(event);
                }
            );

        _transmitHandlerRegistered = true;
    }
    catch (...)
    {
        if (_transmitHandlerRegistered)
        {
            _ethernetController->RemoveFrameTransmitHandler(
                _transmitHandlerId
            );
            _transmitHandlerRegistered = false;
        }

        if (_stateHandlerRegistered)
        {
            _ethernetController->RemoveStateChangeHandler(
                _stateHandlerId
            );
            _stateHandlerRegistered = false;
        }

        _ethernetController->RemoveFrameHandler(
            _frameHandlerId
        );

        _frameHandlerRegistered = false;

        throw;
    }
}


// ==================================================
// 2. Destructor
// ==================================================

SilKitEthernetAdapter::~SilKitEthernetAdapter()
{
    Shutdown();
}


// ==================================================
// 2. Controlled Shutdown
// ==================================================

void SilKitEthernetAdapter::Shutdown() noexcept
{
    {
        std::lock_guard<std::mutex> callbackLock(
            _callbackMutex
        );

        if (_callbacksStopped)
            return;

        _callbacksStopped = true;
    }

    if (_ethernetController != nullptr)
    {
        try
        {
            if (_frameHandlerRegistered)
            {
                _ethernetController->RemoveFrameHandler(
                    _frameHandlerId
                );
                _frameHandlerRegistered = false;
            }

            if (_stateHandlerRegistered)
            {
                _ethernetController->RemoveStateChangeHandler(
                    _stateHandlerId
                );
                _stateHandlerRegistered = false;
            }

            if (_transmitHandlerRegistered)
            {
                _ethernetController->RemoveFrameTransmitHandler(
                    _transmitHandlerId
                );
                _transmitHandlerRegistered = false;
            }
        }
        catch (...)
        {
            // Destruction and shutdown must remain noexcept.
        }
    }

    {
        std::unique_lock<std::mutex> callbackLock(
            _callbackMutex
        );

        _callbackCondition.wait(
            callbackLock,
            [this]()
            {
                return _activeCallbackCount == 0;
            }
        );

    }

    {
        std::lock_guard<std::mutex> handlerLock(_mutex);
        _frameReceiveHandler = {};
        _linkStateHandler = {};
        _frameTransmitHandler = {};
        _controllerActivated = false;
        _linkUp = false;
    }
}


// ==================================================
// 3. Activate Ethernet Controller
// ==================================================

void SilKitEthernetAdapter::Activate()
{
    if (_ethernetController == nullptr)
    {
        throw SomeIpError(
            "Ethernet controller is not initialized"
        );
    }

    _ethernetController->Activate();

    std::lock_guard<std::mutex> lock(_mutex);
    _controllerActivated = true;
}


// ==================================================
// 4. Deactivate Ethernet Controller
// ==================================================

void SilKitEthernetAdapter::Deactivate()
{
    if (_ethernetController == nullptr)
    {
        throw SomeIpError(
            "Ethernet controller is not initialized"
        );
    }

    _ethernetController->Deactivate();

    std::lock_guard<std::mutex> lock(_mutex);
    _controllerActivated = false;
}


// ==================================================
// 5. Send Ethernet Frame
// ==================================================

void SilKitEthernetAdapter::SendFrame(
    const Payload& ethernetFrame
)
{
    {
        std::lock_guard<std::mutex> callbackLock(_callbackMutex);

        if (_callbacksStopped)
        {
            throw SomeIpError(
                "Ethernet adapter has been shut down"
            );
        }
    }

    if (_ethernetController == nullptr)
    {
        throw SomeIpError(
            "Ethernet controller is not initialized"
        );
    }

    // Ethernet II header requires at least:
    //
    // Destination MAC: 6 bytes
    // Source MAC:      6 bytes
    // EtherType:       2 bytes

    if (ethernetFrame.size() < 14)
    {
        throw SomeIpError(
            "Ethernet frame is smaller than 14 bytes"
        );
    }

    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (!_controllerActivated)
        {
            throw SomeIpError(
                "Ethernet controller is not active"
            );
        }

        if (!_linkUp)
        {
            throw SomeIpError(
                "Ethernet link is down"
            );
        }
    }

    // Create a SIL Kit EthernetFrame.
    //
    // The frame references the supplied byte buffer.
    // SendFrame is called while the buffer is alive.

    EthernetFrame frame{
        SilKit::Util::ToSpan(ethernetFrame)
    };

    // Send through SIL Kit.
    //
    // nullptr means no user context is associated
    // with this transmission.

    _ethernetController->SendFrame(
        frame,
        nullptr
    );
}


// ==================================================
// 6. Set Frame Receive Handler
// ==================================================

void SilKitEthernetAdapter::SetFrameReceiveHandler(
    FrameReceiveHandler handler
)
{
    std::lock_guard<std::mutex> callbackLock(_callbackMutex);

    if (_callbacksStopped)
        return;

    std::lock_guard<std::mutex> lock(_mutex);

    _frameReceiveHandler = std::move(handler);
}


// ==================================================
// 7. Set Link State Handler
// ==================================================

void SilKitEthernetAdapter::SetLinkStateHandler(
    LinkStateHandler handler
)
{
    std::lock_guard<std::mutex> callbackLock(_callbackMutex);

    if (_callbacksStopped)
        return;

    std::lock_guard<std::mutex> lock(_mutex);

    _linkStateHandler = std::move(handler);
}


// ==================================================
// 8. Set Frame Transmit Handler
// ==================================================

void SilKitEthernetAdapter::SetFrameTransmitHandler(
    FrameTransmitHandler handler
)
{
    std::lock_guard<std::mutex> callbackLock(_callbackMutex);

    if (_callbacksStopped)
        return;

    std::lock_guard<std::mutex> lock(_mutex);

    _frameTransmitHandler = std::move(handler);
}


// ==================================================
// 8. Get Underlying Ethernet Controller
// ==================================================

IEthernetController*
SilKitEthernetAdapter::GetEthernetController() const
{
    return _ethernetController;
}


// ==================================================
// 9. Handle Received Ethernet Frame
// ==================================================

void SilKitEthernetAdapter::HandleFrame(
    const EthernetFrameEvent& event
)
{
    if (!BeginCallback())
        return;

    try
    {
        Payload receivedFrame =
            SilKit::Util::ToStdVector(
                event.frame.raw
            );

        FrameReceiveHandler handler;

        {
            std::lock_guard<std::mutex> lock(_mutex);
            handler = _frameReceiveHandler;
        }

        if (handler)
        {
            try
            {
                handler(receivedFrame);
            }
            catch (...)
            {
                // Application callback exceptions must not escape
                // into SIL Kit's C callback boundary.
            }
        }
    }
    catch (...)
    {
        // Frame-copy allocation failures must not escape or
        // leave the callback-draining counter incremented.
    }

    EndCallback();
}


// ==================================================
// 10. Handle Ethernet State Change
// ==================================================

void SilKitEthernetAdapter::HandleStateChange(
    const EthernetStateChangeEvent& event
)
{
    if (!BeginCallback())
        return;

    {
        std::lock_guard<std::mutex> lock(_mutex);
        _linkUp =
            event.state ==
            EthernetState::LinkUp;
    }

    // ----------------------------------------------
    // Copy registered callback
    // ----------------------------------------------

    LinkStateHandler handler;

    {
        std::lock_guard<std::mutex> lock(_mutex);

        handler = _linkStateHandler;
    }

    // ----------------------------------------------
    // Invoke application callback
    // ----------------------------------------------

    if (handler)
    {
        try
        {
            handler(event.state);
        }
        catch (...)
        {
            // Application callback exceptions must not escape
            // into SIL Kit's C callback boundary.
        }
    }

    EndCallback();
}


// ==================================================
// 11. Handle Frame Transmission Acknowledgment
// ==================================================

void SilKitEthernetAdapter::HandleTransmit(
    const EthernetFrameTransmitEvent& event
)
{
    if (!BeginCallback())
        return;

    FrameTransmitHandler handler;

    {
        std::lock_guard<std::mutex> lock(_mutex);
        handler = _frameTransmitHandler;
    }

    if (handler)
    {
        try
        {
            handler(event.status);
        }
        catch (...)
        {
            // Application callback exceptions must not escape
            // into SIL Kit's C callback boundary.
        }
    }

    EndCallback();
}


// ==================================================
// 12. Callback Lifetime Helpers
// ==================================================

bool SilKitEthernetAdapter::BeginCallback()
{
    std::lock_guard<std::mutex> lock(_callbackMutex);

    if (_callbacksStopped)
        return false;

    ++_activeCallbackCount;
    return true;
}

void SilKitEthernetAdapter::EndCallback() noexcept
{
    {
        std::lock_guard<std::mutex> lock(_callbackMutex);

        if (_activeCallbackCount > 0)
            --_activeCallbackCount;
    }

    _callbackCondition.notify_all();
}

} // namespace SilKitSomeIp