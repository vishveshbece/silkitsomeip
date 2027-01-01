#include "EthernetNetworkSimulator.hpp"

#include "silkit/SilKit.hpp"
#include "silkit/experimental/participant/ParticipantExtensions.hpp"
#include "silkit/experimental/netsim/all.hpp"
#include "silkit/services/orchestration/all.hpp"

#include <iostream>
#include <memory>
#include <stdexcept>

int main()
{
    try
    {
        auto participantConfig =
            SilKit::Config::ParticipantConfigurationFromString(
                "{}"
            );

        auto participant =
            SilKit::CreateParticipant(
                participantConfig,
                "EthernetNetworkSimulator",
                "silkit://localhost:8500"
            );

        std::cout
            << "[EthernetNetworkSimulator] "
            << "Connected to SIL Kit Registry\n";

        using SilKit::Services::Orchestration::
            LifecycleConfiguration;
        using SilKit::Services::Orchestration::
            OperationMode;

        auto* lifecycleService =
            participant->CreateLifecycleService(
                LifecycleConfiguration{
                    OperationMode::Coordinated
                }
            );

        lifecycleService->SetStopHandler(
            []()
            {
                std::cout
                    << "[EthernetNetworkSimulator] "
                    << "Stopping\n";
            }
        );

        lifecycleService->SetShutdownHandler(
            []()
            {
                std::cout
                    << "[EthernetNetworkSimulator] "
                    << "Shutdown\n";
            }
        );

        lifecycleService->SetAbortHandler(
            [](SilKit::Services::Orchestration::
                ParticipantState)
            {
                std::cout
                    << "[EthernetNetworkSimulator] "
                    << "Aborted\n";
            }
        );

        auto* networkSimulator =
            SilKit::Experimental::Participant::
                CreateNetworkSimulator(
                    participant.get()
                );

        auto simulatedNetwork =
            std::make_unique<
                SilKitSomeIp::
                    EthernetNetworkSimulator
            >();

        networkSimulator->SimulateNetwork(
            "EthernetNetwork",
            SilKit::Experimental::
                NetworkSimulation::
                SimulatedNetworkType::
                    Ethernet,
            std::move(simulatedNetwork)
        );

        networkSimulator->Start();

        std::cout
            << "[EthernetNetworkSimulator] "
            << "Ethernet network registered\n";

        auto lifecycleFuture =
            lifecycleService->StartLifecycle();

        const auto finalState =
            lifecycleFuture.get();

        std::cout
            << "[EthernetNetworkSimulator] "
            << "Final participant state: "
            << static_cast<int>(finalState)
            << '\n';

        return 0;
    }
    catch (const std::exception& exception)
    {
        std::cerr
            << "[EthernetNetworkSimulator] Error: "
            << exception.what()
            << '\n';

        return 1;
    }
}
