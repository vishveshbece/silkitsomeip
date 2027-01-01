#include "silkit_someip/SomeIpFactory.hpp"

#include "silkit/SilKit.hpp"
#include "silkit/services/orchestration/all.hpp"

#include <atomic>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

using namespace SilKitSomeIp;
using namespace SilKit::Services::Orchestration;
using namespace std::chrono_literals;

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
                "GatewayECU",
                "silkit://localhost:8500"
            );

        std::cout
            << "[GatewayECU] Connected to SIL Kit Registry\n";

        SomeIpConfig config;
        config.controllerName = "GatewaySomeIp";
        config.networkName = "EthernetNetwork";
        config.localIpAddress = "192.168.10.20";
        config.macAddress = "02:00:00:00:00:20";
        config.localPort = 30502;
        config.clientId = 0x0200;

        auto controller =
            CreateController(
                participant.get(),
                config
            );

        std::atomic<bool> responseReceived{
            false
        };
        std::atomic<bool> responseValid{
            false
        };

        auto* lifecycleService =
            participant->CreateLifecycleService(
                LifecycleConfiguration{
                    OperationMode::Autonomous
                }
            );

        lifecycleService->SetCommunicationReadyHandler(
            [&]()
            {
                std::cout
                    << "[GatewayECU] Communication ready\n";
            }
        );

        auto lifecycleFuture =
            lifecycleService->StartLifecycle();

        const auto deadline =
            std::chrono::steady_clock::now()
            + 12s;

        bool requestSent = false;

        while (!requestSent &&
               std::chrono::steady_clock::now()
                   < deadline)
        {
            try
            {
                controller->RequestMethod(
                    0x1234,
                    0x0001,
                    0x0001,
                    {0x10, 0x20, 0x30},
                    [&](const Response& response)
                    {
                        responseReceived.store(
                            true
                        );

                        responseValid.store(
                            response.returnCode ==
                                ReturnCode::Ok &&
                            response.payload ==
                            Payload({
                                0x10,
                                0x20,
                                0x30
                            })
                        );

                        std::cout
                            << "[GatewayECU] "
                            << "SOME/IP response received\n";
                    }
                );

                requestSent = true;
            }
            catch (const SomeIpError&)
            {
                std::this_thread::sleep_for(
                    100ms
                );
            }
        }

        while (!responseReceived.load() &&
               std::chrono::steady_clock::now()
                   < deadline)
        {
            std::this_thread::sleep_for(
                50ms
            );
        }

        if (!responseReceived.load())
        {
            lifecycleService->Stop(
                "SOME/IP response timed out"
            );
            lifecycleFuture.get();

            throw std::runtime_error(
                "GatewayECU did not receive "
                "a SOME/IP response"
            );
        }

        if (!responseValid.load())
        {
            lifecycleService->Stop(
                "Invalid SOME/IP response"
            );
            lifecycleFuture.get();

            throw std::runtime_error(
                "GatewayECU received an invalid "
                "SOME/IP response"
            );
        }

        lifecycleService->Stop(
            "SOME/IP request/response test "
            "completed"
        );

        lifecycleFuture.get();

        std::cout
            << "[GatewayECU] "
            << "SOME/IP client test PASSED\n";

        return 0;
    }
    catch (const std::exception& exception)
    {
        std::cerr
            << "[GatewayECU] Error: "
            << exception.what()
            << '\n';
        return 1;
    }
}
