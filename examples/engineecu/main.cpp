#include "silkit_someip/SomeIpFactory.hpp"

#include "silkit/SilKit.hpp"
#include "silkit/services/orchestration/all.hpp"

#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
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
                "EngineECU",
                "silkit://localhost:8500"
            );

        std::cout
            << "[EngineECU] Connected to SIL Kit Registry\n";

        SomeIpConfig config;
        config.controllerName = "EngineSomeIp";
        config.networkName = "EthernetNetwork";
        config.localIpAddress = "192.168.10.10";
        config.macAddress = "02:00:00:00:00:10";
        config.localPort = 30501;
        config.clientId = 0x0100;

        auto controller =
            CreateController(
                participant.get(),
                config
            );

        std::atomic<bool> requestReceived{
            false
        };

        controller->OfferService(
            0x1234,
            0x0001
        );

        controller->RegisterMethodHandler(
            0x1234,
            0x0001,
            0x0001,
            [&](const Request& request)
                -> Response
            {
                requestReceived.store(
                    true
                );

                std::cout
                    << "[EngineECU] SOME/IP request received\n";

                Response response;
                response.serviceId =
                    request.serviceId;
                response.methodId =
                    request.methodId;
                response.clientId =
                    request.clientId;
                response.sessionId =
                    request.sessionId;
                response.returnCode =
                    ReturnCode::Ok;
                response.payload =
                    request.payload;

                return response;
            }
        );

        auto* lifecycleService =
            participant->CreateLifecycleService(
                LifecycleConfiguration{
                    OperationMode::Autonomous
                }
            );

        lifecycleService->SetCommunicationReadyHandler(
            []()
            {
                std::cout
                    << "[EngineECU] Communication ready\n";
            }
        );

        auto lifecycleFuture =
            lifecycleService->StartLifecycle();

        const auto deadline =
            std::chrono::steady_clock::now()
            + 12s;

        while (!requestReceived.load() &&
               std::chrono::steady_clock::now()
                   < deadline)
        {
            std::this_thread::sleep_for(
                50ms
            );
        }

        if (!requestReceived.load())
        {
            lifecycleService->Stop(
                "No SOME/IP request received"
            );
            lifecycleFuture.get();

            throw std::runtime_error(
                "EngineECU did not receive "
                "a SOME/IP request"
            );
        }

        std::this_thread::sleep_for(
            1s
        );

        lifecycleService->Stop(
            "SOME/IP request/response test "
            "completed"
        );

        lifecycleFuture.get();

        std::cout
            << "[EngineECU] "
            << "SOME/IP server test PASSED\n";

        return 0;
    }
    catch (const std::exception& exception)
    {
        std::cerr
            << "[EngineECU] Error: "
            << exception.what()
            << '\n';
        return 1;
    }
}
