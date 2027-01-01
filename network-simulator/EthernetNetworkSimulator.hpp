#pragma once

#include "silkit/experimental/netsim/all.hpp"
#include "silkit/services/ethernet/all.hpp"

#include <array>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace SilKitSomeIp
{

// ==================================================
// Ethernet Network Simulator
// ==================================================

class EthernetNetworkSimulator
    : public SilKit::Experimental::NetworkSimulation::ISimulatedNetwork
{
public:

    // --------------------------------------------------
    // Network Statistics
    // --------------------------------------------------

    struct Statistics
    {
        std::uint64_t controllerCount{0};
        std::uint64_t framesReceived{0};
        std::uint64_t framesForwarded{0};
        std::uint64_t framesFlooded{0};
        std::uint64_t framesDropped{0};
        std::uint64_t acknowledgmentsSent{0};
    };


    // --------------------------------------------------
    // Constructor / Destructor
    // --------------------------------------------------

    EthernetNetworkSimulator();
    ~EthernetNetworkSimulator() override;

    EthernetNetworkSimulator(
        const EthernetNetworkSimulator&
    ) = delete;

    EthernetNetworkSimulator& operator=(
        const EthernetNetworkSimulator&
    ) = delete;


    // --------------------------------------------------
    // ISimulatedNetwork Interface
    // --------------------------------------------------

    SilKit::Experimental::NetworkSimulation::
        ISimulatedController*
    ProvideSimulatedController(
        SilKit::Experimental::NetworkSimulation::
            ControllerDescriptor controllerDescriptor
    ) override;

    void SimulatedControllerRemoved(
        SilKit::Experimental::NetworkSimulation::
            ControllerDescriptor controllerDescriptor
    ) override;

    void SetEventProducer(
        std::unique_ptr<
            SilKit::Experimental::NetworkSimulation::
                IEventProducer
        > eventProducer
    ) override;


    // --------------------------------------------------
    // Statistics
    // --------------------------------------------------

    Statistics GetStatistics() const;


private:

    using ControllerDescriptor =
        SilKit::Experimental::NetworkSimulation::
            ControllerDescriptor;

    using EthernetMode =
        SilKit::Experimental::NetworkSimulation::
            Ethernet::EthernetMode;

    using EthernetFrameRequest =
        SilKit::Experimental::NetworkSimulation::
            Ethernet::EthernetFrameRequest;

    using EthernetControllerMode =
        SilKit::Experimental::NetworkSimulation::
            Ethernet::EthernetControllerMode;

    using EthernetEventProducer =
        SilKit::Experimental::NetworkSimulation::
            Ethernet::IEthernetEventProducer;

    using MacAddress =
        std::array<std::uint8_t, 6>;

    struct MacAddressHash
    {
        std::size_t operator()(
            const MacAddress& address
        ) const noexcept;
    };


    // --------------------------------------------------
    // Simulated Ethernet Controller
    // --------------------------------------------------

    class SimulatedEthernetController
        : public SilKit::Experimental::NetworkSimulation::
            Ethernet::ISimulatedEthernetController
    {
    public:

        SimulatedEthernetController(
            EthernetNetworkSimulator* owner,
            ControllerDescriptor descriptor
        );

        ~SimulatedEthernetController() override = default;

        void OnFrameRequest(
            const EthernetFrameRequest& frameRequest
        ) override;

        void OnSetControllerMode(
            const EthernetControllerMode& controllerMode
        ) override;

        ControllerDescriptor GetDescriptor() const noexcept;

        EthernetMode GetMode() const noexcept;

        void SetMode(EthernetMode mode) noexcept;

    private:

        EthernetNetworkSimulator* _owner;
        ControllerDescriptor _descriptor;
        EthernetMode _mode{EthernetMode::Inactive};
    };


    // --------------------------------------------------
    // Internal State
    // --------------------------------------------------

    mutable std::mutex _mutex;

    std::unique_ptr<
        EthernetEventProducer
    > _eventProducer;

    std::unordered_map<
        ControllerDescriptor,
        std::unique_ptr<SimulatedEthernetController>
    > _controllers;

    std::unordered_map<
        MacAddress,
        ControllerDescriptor,
        MacAddressHash
    > _macTable;

    Statistics _statistics;


    // --------------------------------------------------
    // Internal MAC and Forwarding Operations
    // --------------------------------------------------

    static bool ParseDestinationMac(
        const SilKit::Services::Ethernet::EthernetFrame&
            frame,
        MacAddress& destination
    );

    static bool ParseSourceMac(
        const SilKit::Services::Ethernet::EthernetFrame&
            frame,
        MacAddress& source
    );

    void LearnSource(
        ControllerDescriptor sourceDescriptor,
        const MacAddress& source
    );

    void ForwardFrame(
        ControllerDescriptor sourceDescriptor,
        const SilKit::Services::Ethernet::EthernetFrame&
            frame
    );

    void AcknowledgeTransmission(
        ControllerDescriptor sourceDescriptor,
        const EthernetFrameRequest& frameRequest,
        SilKit::Services::Ethernet::
            EthernetTransmitStatus status
    );

    void SetControllerMode(
        ControllerDescriptor descriptor,
        EthernetMode mode
    );

    friend class SimulatedEthernetController;
};

} // namespace SilKitSomeIp
