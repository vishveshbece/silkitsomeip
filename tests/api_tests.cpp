#include <silkit_someip/SomeIpFactory.hpp>

#include <cassert>
#include <iostream>

using namespace SilKitSomeIp;

int main()
{
    // ----------------------------------------------
    // 1. Create Controller Configuration
    // ----------------------------------------------

    SomeIpConfig config;

    config.controllerName = "TestSomeIp";
    config.networkName = "EthernetNetwork";

    config.localIpAddress = "192.168.10.10";
    config.localPort = 30501;

    config.clientId = 0x0100;


    // ----------------------------------------------
    // 2. Create SOME/IP Controller
    // ----------------------------------------------

    auto controller = CreateController(config);

    assert(controller != nullptr);

    std::cout
        << "SOME/IP controller created successfully\n";


    // ----------------------------------------------
    // 3. Offer Service
    // ----------------------------------------------

    controller->OfferService(
        0x1234,
        0x0001
    );

    std::cout
        << "Service registered successfully\n";


    // ----------------------------------------------
    // 4. Register Method Handler
    // ----------------------------------------------

    controller->RegisterMethodHandler(
        0x1234,
        0x0001,
        0x0001,

        [](const Request& request) -> Response
        {
            Response response;

            response.serviceId = request.serviceId;
            response.methodId = request.methodId;

            response.clientId = request.clientId;
            response.sessionId = request.sessionId;

            response.returnCode = ReturnCode::Ok;

            response.payload = {
                0x0B,
                0xB8
            };

            return response;
        }
    );

    std::cout
        << "Method handler registered successfully\n";


    // ----------------------------------------------
    // 5. Test Duplicate Service Registration
    // ----------------------------------------------

    bool duplicateDetected = false;

    try
    {
        controller->OfferService(
            0x1234,
            0x0001
        );
    }
    catch (const SomeIpError&)
    {
        duplicateDetected = true;
    }

    assert(duplicateDetected);

    std::cout
        << "Duplicate service registration detected\n";


    // ----------------------------------------------
    // 6. Test Unsupported Request Transmission
    // ----------------------------------------------

    bool unsupportedDetected = false;

    try
    {
        controller->RequestMethod(
            0x1234,
            0x0001,
            0x0001,
            {},

            [](const Response&)
            {
                // Not expected to execute in Phase 1.
            }
        );
    }
    catch (const SomeIpError&)
    {
        unsupportedDetected = true;
    }

    assert(unsupportedDetected);

    std::cout
        << "Unsupported network operation detected\n";


    // ----------------------------------------------
    // 7. Test StopOfferService
    // ----------------------------------------------

    controller->StopOfferService(
        0x1234,
        0x0001
    );

    std::cout
        << "Service removed successfully\n";

    // ==================================================
// Test Standalone Factory
// ==================================================

    // ==================================================
    // 8. Test Standalone Factory
    // ==================================================

    auto standaloneController =
        CreateController(config);

    assert(standaloneController != nullptr);

    std::cout
        << "Standalone factory test passed\n";


    // ==================================================
    // 9. Test Null Participant
    // ==================================================

    bool nullParticipantRejected = false;

    try
    {
        auto participantController =
            CreateController(
                static_cast<SilKit::IParticipant*>(nullptr),
                config
            );
    }
    catch (const SomeIpError& error)
    {
        nullParticipantRejected =
            error.Code() == ErrorCode::InvalidArgument;
    }

    assert(nullParticipantRejected);

    std::cout
        << "Null participant validation passed\n";


    // ==================================================
    // 10. Final Result
    // ==================================================

    std::cout
        << "\nAll Phase 1 API tests passed\n";

    return 0;
}