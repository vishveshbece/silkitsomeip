#include "EthernetNetworkSimulator.hpp"

#include "silkit/util/Span.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <stdexcept>
#include <utility>

namespace SilKitSomeIp
{

using SilKit::Experimental::NetworkSimulation::ControllerDescriptor;
using SilKit::Experimental::NetworkSimulation::Ethernet::EthernetMode;
using SilKit::Services::Ethernet::EthernetFrame;
using SilKit::Services::Ethernet::EthernetFrameEvent;
using SilKit::Services::Ethernet::EthernetFrameTransmitEvent;
using SilKit::Services::Ethernet::EthernetState;
using SilKit::Services::Ethernet::EthernetStateChangeEvent;
using SilKit::Services::Ethernet::EthernetTransmitStatus;
using SilKit::Services::TransmitDirection;


EthernetNetworkSimulator::EthernetNetworkSimulator()
{
}

EthernetNetworkSimulator::~EthernetNetworkSimulator()
{
}

EthernetNetworkSimulator::SimulatedEthernetController::
SimulatedEthernetController(
    EthernetNetworkSimulator* owner,
    ControllerDescriptor descriptor
)
    : _owner(owner),
      _descriptor(descriptor)
{
}

ControllerDescriptor
EthernetNetworkSimulator::SimulatedEthernetController::
GetDescriptor() const noexcept
{
    return _descriptor;
}

EthernetMode
EthernetNetworkSimulator::SimulatedEthernetController::
GetMode() const noexcept
{
    return _mode;
}

void EthernetNetworkSimulator::SimulatedEthernetController::
SetMode(EthernetMode mode) noexcept
{
    _mode = mode;
}

void EthernetNetworkSimulator::SimulatedEthernetController::
OnFrameRequest(
    const EthernetFrameRequest& frameRequest
)
{
    if (_owner == nullptr)
        return;

    if (_mode == EthernetMode::Inactive)
    {
        _owner->AcknowledgeTransmission(
            _descriptor,
            frameRequest,
            EthernetTransmitStatus::ControllerInactive
        );
        return;
    }

    if (frameRequest.ethernetFrame.raw.size() < 14)
    {
        {
            std::lock_guard<std::mutex> lock(_owner->_mutex);
            ++_owner->_statistics.framesDropped;
        }

        _owner->AcknowledgeTransmission(
            _descriptor,
            frameRequest,
            EthernetTransmitStatus::InvalidFrameFormat
        );
        return;
    }

    _owner->ForwardFrame(
        _descriptor,
        frameRequest.ethernetFrame
    );

    _owner->AcknowledgeTransmission(
        _descriptor,
        frameRequest,
        EthernetTransmitStatus::Transmitted
    );
}

void EthernetNetworkSimulator::SimulatedEthernetController::
OnSetControllerMode(
    const EthernetControllerMode& controllerMode
)
{
    SetMode(controllerMode.mode);

    if (_owner != nullptr)
        _owner->SetControllerMode(
            _descriptor,
            controllerMode.mode
        );
}

SilKit::Experimental::NetworkSimulation::ISimulatedController*
EthernetNetworkSimulator::ProvideSimulatedController(
    ControllerDescriptor controllerDescriptor
)
{
    std::lock_guard<std::mutex> lock(_mutex);

    auto existing =
        _controllers.find(controllerDescriptor);

    if (existing != _controllers.end())
        return existing->second.get();

    auto controller =
        std::make_unique<SimulatedEthernetController>(
            this,
            controllerDescriptor
        );

    SimulatedEthernetController* result =
        controller.get();

    _controllers.emplace(
        controllerDescriptor,
        std::move(controller)
    );

    ++_statistics.controllerCount;

    return result;
}

void EthernetNetworkSimulator::SimulatedControllerRemoved(
    ControllerDescriptor controllerDescriptor
)
{
    std::lock_guard<std::mutex> lock(_mutex);

    _controllers.erase(controllerDescriptor);

    if (_statistics.controllerCount > 0)
        --_statistics.controllerCount;

    for (auto iterator = _macTable.begin();
         iterator != _macTable.end(); )
    {
        if (iterator->second ==
            controllerDescriptor)
        {
            iterator = _macTable.erase(iterator);
        }
        else
        {
            ++iterator;
        }
    }
}

void EthernetNetworkSimulator::SetEventProducer(
    std::unique_ptr<
        SilKit::Experimental::NetworkSimulation::
            IEventProducer
    > eventProducer
)
{
    EthernetEventProducer* ethernetProducer =
        dynamic_cast<EthernetEventProducer*>(
            eventProducer.get()
        );

    if (ethernetProducer == nullptr)
    {
        throw std::invalid_argument(
            "Ethernet network requires an Ethernet event producer"
        );
    }

    std::lock_guard<std::mutex> lock(_mutex);

    _eventProducer.reset(
        ethernetProducer
    );

    eventProducer.release();
}

EthernetNetworkSimulator::Statistics
EthernetNetworkSimulator::GetStatistics() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _statistics;
}

std::size_t EthernetNetworkSimulator::MacAddressHash::
operator()(
    const MacAddress& address
) const noexcept
{
    std::size_t hash = 1469598103934665603ULL;

    for (std::uint8_t byte : address)
    {
        hash ^= byte;
        hash *= 1099511628211ULL;
    }

    return hash;
}

bool EthernetNetworkSimulator::ParseDestinationMac(
    const EthernetFrame& frame,
    MacAddress& destination
)
{
    if (frame.raw.size() < 14)
        return false;

    std::memcpy(
        destination.data(),
        frame.raw.data(),
        destination.size()
    );

    return true;
}

bool EthernetNetworkSimulator::ParseSourceMac(
    const EthernetFrame& frame,
    MacAddress& source
)
{
    if (frame.raw.size() < 14)
        return false;

    std::memcpy(
        source.data(),
        frame.raw.data() + 6,
        source.size()
    );

    return true;
}

void EthernetNetworkSimulator::LearnSource(
    ControllerDescriptor sourceDescriptor,
    const MacAddress& source
)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _macTable[source] = sourceDescriptor;
}

void EthernetNetworkSimulator::ForwardFrame(
    ControllerDescriptor sourceDescriptor,
    const EthernetFrame& frame
)
{
    std::vector<std::uint8_t> raw;

    try
    {
        raw.assign(
            frame.raw.begin(),
            frame.raw.end()
        );
    }
    catch (...)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        ++_statistics.framesDropped;
        return;
    }

    if (raw.size() < 14)
    {
        std::lock_guard<std::mutex> lock(_mutex);
        ++_statistics.framesDropped;
        return;
    }

    EthernetFrame copiedFrame;
    copiedFrame.raw =
        SilKit::Util::Span<const std::uint8_t>(
            raw.data(),
            raw.size()
        );

    MacAddress source{};
    MacAddress destination{};

    if (!ParseSourceMac(copiedFrame, source) ||
        !ParseDestinationMac(copiedFrame, destination))
    {
        std::lock_guard<std::mutex> lock(_mutex);
        ++_statistics.framesDropped;
        return;
    }

    LearnSource(sourceDescriptor, source);

    std::vector<ControllerDescriptor> receivers;

    {
        std::lock_guard<std::mutex> lock(_mutex);

        ++_statistics.framesReceived;

        const bool broadcast =
            std::all_of(
                destination.begin(),
                destination.end(),
                [](std::uint8_t byte)
                {
                    return byte == 0xFF;
                }
            );

        const bool multicast =
            (destination[0] & 0x01) != 0 &&
            !broadcast;

        if (!broadcast && !multicast)
        {
            auto learned =
                _macTable.find(destination);

            if (learned != _macTable.end())
            {
                auto controller =
                    _controllers.find(
                        learned->second
                    );

                if (controller != _controllers.end() &&
                    learned->second != sourceDescriptor &&
                    controller->second->GetMode() ==
                        EthernetMode::Active)
                {
                    receivers.push_back(
                        learned->second
                    );
                }
            }
            else
            {
                for (const auto& entry :
                     _controllers)
                {
                    if (entry.first != sourceDescriptor &&
                        entry.second->GetMode() ==
                            EthernetMode::Active)
                        receivers.push_back(entry.first);
                }

                ++_statistics.framesFlooded;
            }
        }
        else
        {
            for (const auto& entry :
                 _controllers)
            {
                if (entry.first != sourceDescriptor &&
                    entry.second->GetMode() ==
                        EthernetMode::Active)
                    receivers.push_back(entry.first);
            }

            ++_statistics.framesFlooded;
        }
    }

    if (receivers.empty())
    {
        std::lock_guard<std::mutex> lock(_mutex);
        ++_statistics.framesDropped;
        return;
    }

    {
        EthernetEventProducer* producer = nullptr;

        {
            std::lock_guard<std::mutex> lock(_mutex);
            producer = _eventProducer.get();

            if (producer != nullptr)
                ++_statistics.framesForwarded;
        }

        if (producer == nullptr)
        {
            std::lock_guard<std::mutex> lock(_mutex);
            ++_statistics.framesDropped;
            return;
        }

        EthernetFrameEvent frameEvent;
        frameEvent.timestamp = std::chrono::nanoseconds{0};
        frameEvent.frame = copiedFrame;
        frameEvent.direction = TransmitDirection::RX;
        frameEvent.userContext = nullptr;

        SilKit::Util::Span<
            const ControllerDescriptor
        > receiverSpan(
            receivers.data(),
            receivers.size()
        );

        producer->Produce(
            frameEvent,
            receiverSpan
        );
    }
}

void EthernetNetworkSimulator::AcknowledgeTransmission(
    ControllerDescriptor sourceDescriptor,
    const EthernetFrameRequest& frameRequest,
    EthernetTransmitStatus status
)
{
    EthernetEventProducer* producer = nullptr;

    {
        std::lock_guard<std::mutex> lock(_mutex);
        producer = _eventProducer.get();

        if (producer != nullptr)
            ++_statistics.acknowledgmentsSent;
    }

    if (producer == nullptr)
        return;

    EthernetFrameTransmitEvent transmitEvent;
    transmitEvent.timestamp =
        std::chrono::nanoseconds{0};
    transmitEvent.status = status;
    transmitEvent.userContext =
        frameRequest.userContext;

    const ControllerDescriptor receiver =
        sourceDescriptor;

    SilKit::Util::Span<
        const ControllerDescriptor
    > receiverSpan(
        &receiver,
        1
    );

    producer->Produce(
        transmitEvent,
        receiverSpan
    );
}

void EthernetNetworkSimulator::SetControllerMode(
    ControllerDescriptor descriptor,
    EthernetMode mode
)
{
    EthernetEventProducer* producer = nullptr;
    std::size_t activeCount = 0;
    std::vector<ControllerDescriptor> activeControllers;

    {
        std::lock_guard<std::mutex> lock(_mutex);
        producer = _eventProducer.get();

        auto controller =
            _controllers.find(descriptor);

        if (controller != _controllers.end())
            controller->second->SetMode(mode);

        for (const auto& entry :
             _controllers)
        {
            if (entry.second->GetMode() ==
                EthernetMode::Active)
            {
                ++activeCount;
                activeControllers.push_back(
                    entry.first
                );
            }
        }
    }

    if (producer == nullptr)
        return;

    if (mode == EthernetMode::Inactive)
    {
        EthernetStateChangeEvent stateEvent;
        stateEvent.timestamp =
            std::chrono::nanoseconds{0};
        stateEvent.state =
            EthernetState::LinkDown;

        SilKit::Util::Span<
            const ControllerDescriptor
        > receiverSpan(
            &descriptor,
            1
        );

        producer->Produce(
            stateEvent,
            receiverSpan
        );
        return;
    }

    if (activeCount >= 2)
    {
        EthernetStateChangeEvent stateEvent;
        stateEvent.timestamp =
            std::chrono::nanoseconds{0};
        stateEvent.state =
            EthernetState::LinkUp;

        SilKit::Util::Span<
            const ControllerDescriptor
        > receiverSpan(
            activeControllers.data(),
            activeControllers.size()
        );

        producer->Produce(
            stateEvent,
            receiverSpan
        );
    }
    else
    {
        EthernetStateChangeEvent stateEvent;
        stateEvent.timestamp =
            std::chrono::nanoseconds{0};
        stateEvent.state =
            EthernetState::LinkDown;

        SilKit::Util::Span<
            const ControllerDescriptor
        > receiverSpan(
            &descriptor,
            1
        );

        producer->Produce(
            stateEvent,
            receiverSpan
        );
    }
}

} // namespace SilKitSomeIp
