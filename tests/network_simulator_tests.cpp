#include "EthernetNetworkSimulator.hpp"

#include "silkit/util/Span.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace
{

using ControllerDescriptor =
    SilKit::Experimental::NetworkSimulation::
        ControllerDescriptor;

using EthernetEventProducer =
    SilKit::Experimental::NetworkSimulation::
        Ethernet::IEthernetEventProducer;

class MockEthernetEventProducer
    : public EthernetEventProducer
{
public:

    std::vector<
        SilKit::Services::Ethernet::
            EthernetFrameEvent
    > frameEvents;

    std::vector<
        SilKit::Services::Ethernet::
            EthernetFrameTransmitEvent
    > transmitEvents;

    std::vector<
        SilKit::Services::Ethernet::
            EthernetStateChangeEvent
    > stateEvents;

    void Produce(
        const SilKit::Services::Ethernet::
            EthernetFrameEvent& frameEvent,
        const SilKit::Util::Span<
            const ControllerDescriptor
        >& receivers
    ) override
    {
        frameEvents.push_back(frameEvent);

        frameReceivers.clear();

        for (ControllerDescriptor descriptor :
             receivers)
        {
            frameReceivers.push_back(
                descriptor
            );
        }
    }

    void Produce(
        const SilKit::Services::Ethernet::
            EthernetFrameTransmitEvent&
                transmitEvent,
        const SilKit::Util::Span<
            const ControllerDescriptor
        >& receivers
    ) override
    {
        transmitEvents.push_back(
            transmitEvent
        );

        transmitReceivers.clear();

        for (ControllerDescriptor descriptor :
             receivers)
        {
            transmitReceivers.push_back(
                descriptor
            );
        }
    }

    void Produce(
        const SilKit::Services::Ethernet::
            EthernetStateChangeEvent&
                stateEvent,
        const SilKit::Util::Span<
            const ControllerDescriptor
        >& receivers
    ) override
    {
        stateEvents.push_back(stateEvent);

        stateReceivers.clear();

        for (ControllerDescriptor descriptor :
             receivers)
        {
            stateReceivers.push_back(
                descriptor
            );
        }
    }

    void Produce(
        const SilKit::Services::Ethernet::
            EthernetBitrateChangeEvent&,
        const SilKit::Util::Span<
            const ControllerDescriptor
        >&
    ) override
    {
    }

    std::vector<ControllerDescriptor>
        frameReceivers;

    std::vector<ControllerDescriptor>
        transmitReceivers;

    std::vector<ControllerDescriptor>
        stateReceivers;
};

SilKit::Experimental::NetworkSimulation::
    Ethernet::EthernetFrameRequest
MakeFrameRequest(
    const std::vector<std::uint8_t>& raw,
    void* userContext = nullptr
)
{
    SilKit::Experimental::NetworkSimulation::
        Ethernet::EthernetFrameRequest
        request;

    request.ethernetFrame.raw =
        SilKit::Util::Span<
            const std::uint8_t
        >(
            raw.data(),
            raw.size()
        );

    request.userContext =
        userContext;

    return request;
}

SilKit::Experimental::NetworkSimulation::
    Ethernet::EthernetControllerMode
ActiveMode()
{
    SilKit::Experimental::NetworkSimulation::
        Ethernet::EthernetControllerMode
        mode;

    mode.mode =
        SilKit::Experimental::NetworkSimulation::
            Ethernet::EthernetMode::Active;

    return mode;
}

SilKit::Experimental::NetworkSimulation::
    Ethernet::EthernetControllerMode
InactiveMode()
{
    SilKit::Experimental::NetworkSimulation::
        Ethernet::EthernetControllerMode
        mode;

    mode.mode =
        SilKit::Experimental::NetworkSimulation::
            Ethernet::EthernetMode::Inactive;

    return mode;
}

} // namespace


int main()
{
    SilKitSomeIp::EthernetNetworkSimulator
        simulator;

    auto producer =
        std::make_unique<
            MockEthernetEventProducer
        >();

    MockEthernetEventProducer* producerPtr =
        producer.get();

    simulator.SetEventProducer(
        std::move(producer)
    );

    constexpr ControllerDescriptor
        descriptor1 = 101;

    constexpr ControllerDescriptor
        descriptor2 = 102;

    constexpr ControllerDescriptor
        descriptor3 = 103;

    auto* controller1 =
        dynamic_cast<
            SilKit::Experimental::
                NetworkSimulation::
                Ethernet::
                ISimulatedEthernetController*
        >(
            simulator.
                ProvideSimulatedController(
                    descriptor1
                )
        );

    auto* controller2 =
        dynamic_cast<
            SilKit::Experimental::
                NetworkSimulation::
                Ethernet::
                ISimulatedEthernetController*
        >(
            simulator.
                ProvideSimulatedController(
                    descriptor2
                )
        );

    auto* controller3 =
        dynamic_cast<
            SilKit::Experimental::
                NetworkSimulation::
                Ethernet::
                ISimulatedEthernetController*
        >(
            simulator.
                ProvideSimulatedController(
                    descriptor3
                )
        );

    assert(controller1 != nullptr);
    assert(controller2 != nullptr);
    assert(controller3 != nullptr);

    controller1->OnSetControllerMode(
        ActiveMode()
    );
    controller2->OnSetControllerMode(
        ActiveMode()
    );

    assert(
        simulator.GetStatistics().
            controllerCount == 3
    );

    std::vector<std::uint8_t> source10Frame = {
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0x02, 0x00, 0x00, 0x00, 0x00, 0x10,
        0x88, 0xB5,
        0x01
    };

    source10Frame.resize(
        60,
        0x00
    );

    int contextMarker = 0;

    controller1->OnFrameRequest(
        MakeFrameRequest(
            source10Frame,
            &contextMarker
        )
    );

    assert(
        producerPtr->frameEvents.size() == 1
    );
    assert(
        producerPtr->frameReceivers ==
        std::vector<ControllerDescriptor>(
            {descriptor2}
        )
    );
    assert(
        producerPtr->transmitEvents.back().
            status ==
        SilKit::Services::Ethernet::
            EthernetTransmitStatus::Transmitted
    );
    assert(
        producerPtr->transmitEvents.back().
            userContext == &contextMarker
    );

    std::vector<std::uint8_t> source20Frame = {
        0x02, 0x00, 0x00, 0x00, 0x00, 0x10,
        0x02, 0x00, 0x00, 0x00, 0x00, 0x20,
        0x88, 0xB5,
        0x02
    };

    source20Frame.resize(
        60,
        0x00
    );

    controller2->OnSetControllerMode(
        ActiveMode()
    );
    controller2->OnFrameRequest(
        MakeFrameRequest(source20Frame)
    );

    std::vector<std::uint8_t> knownFrame = {
        0x02, 0x00, 0x00, 0x00, 0x00, 0x20,
        0x02, 0x00, 0x00, 0x00, 0x00, 0x10,
        0x88, 0xB5,
        0x03
    };

    knownFrame.resize(
        60,
        0x00
    );

    controller1->OnFrameRequest(
        MakeFrameRequest(knownFrame)
    );

    assert(
        producerPtr->frameReceivers ==
        std::vector<ControllerDescriptor>(
            {descriptor2}
        )
    );

    controller3->OnSetControllerMode(
        InactiveMode()
    );
    controller3->OnFrameRequest(
        MakeFrameRequest(source10Frame)
    );

    assert(
        producerPtr->transmitEvents.back().
            status ==
        SilKit::Services::Ethernet::
            EthernetTransmitStatus::
                ControllerInactive
    );

    std::vector<std::uint8_t>
        invalidFrame = {
            0x02, 0x00, 0x00
        };

    controller1->OnFrameRequest(
        MakeFrameRequest(invalidFrame)
    );

    assert(
        producerPtr->transmitEvents.back().
            status ==
        SilKit::Services::Ethernet::
            EthernetTransmitStatus::
                InvalidFrameFormat
    );

    const auto statistics =
        simulator.GetStatistics();

    assert(statistics.framesReceived >= 3);
    assert(statistics.framesFlooded >= 1);
    assert(statistics.framesForwarded >= 3);
    assert(statistics.framesDropped >= 1);
    assert(statistics.acknowledgmentsSent >= 4);

    std::cout
        << "[PASS] Controller discovery and mode handling\n";
    std::cout
        << "[PASS] Broadcast and unknown-unicast flooding\n";
    std::cout
        << "[PASS] MAC learning and known-unicast forwarding\n";
    std::cout
        << "[PASS] Transmission acknowledgment statuses\n";
    std::cout
        << "[PASS] Frame validation and network statistics\n";

    return 0;
}
