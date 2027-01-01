#include "SomeIpController.hpp"
#include "SilKitLifecycleAdapter.hpp"

#include <silkit_someip/ITransport.hpp>
#include <silkit_someip/SomeIpConfig.hpp>
#include <silkit_someip/SomeIpError.hpp>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

using namespace SilKitSomeIp;


// ==================================================
// 1. Test Assertion Helper
// ==================================================

void Check(
    bool condition,
    const std::string& message
)
{
    if (!condition)
    {
        throw std::runtime_error(
            "TEST FAILED: " + message
        );
    }
}


// ==================================================
// 2. Mock Transport Statistics
// ==================================================

struct MockTransportStats
{
    int initializeCount{0};

    int startCount{0};

    int stopCount{0};

    int receiveHandlerCount{0};

    int errorHandlerCount{0};

    int destructionCount{0};
};


// ==================================================
// 3. Mock Transport Implementation
// ==================================================

class MockTransport final : public ITransport
{
public:

    explicit MockTransport(
        std::shared_ptr<MockTransportStats> stats
    )
        : _stats(std::move(stats))
    {
    }


    ~MockTransport() override
    {
        ++_stats->destructionCount;
    }


    // ----------------------------------------------
    // Initialize
    // ----------------------------------------------

    void Initialize() override
    {
        if (_state != TransportState::Created)
        {
            throw SomeIpError(
                ErrorCode::InvalidState,
                "Transport already initialized"
            );
        }

        ++_stats->initializeCount;

        _state = TransportState::Initialized;
    }


    // ----------------------------------------------
    // Start
    // ----------------------------------------------

    void Start() override
    {
        if (_state != TransportState::Initialized)
        {
            throw SomeIpError(
                ErrorCode::InvalidState,
                "Transport must be initialized first"
            );
        }

        ++_stats->startCount;

        _state = TransportState::Running;
    }


    // ----------------------------------------------
    // Stop
    // ----------------------------------------------

    void Stop() override
    {
        if (_state == TransportState::Stopped)
        {
            return;
        }

        ++_stats->stopCount;

        _state = TransportState::Stopped;
    }


    // ----------------------------------------------
    // Send
    // ----------------------------------------------

    void Send(
        const TransportEndpoint& source,
        const TransportEndpoint& destination,
        const Payload& payload
    ) override
    {
        if (_state != TransportState::Running)
        {
            throw SomeIpError(
                ErrorCode::TransportNotRunning,
                "Transport is not running"
            );
        }

        // No real network transmission.
        // This is a mock implementation.

        (void)source;
        (void)destination;
        (void)payload;
    }


    // ----------------------------------------------
    // Register Receive Handler
    // ----------------------------------------------

    void SetReceiveHandler(
        ReceiveHandler handler
    ) override
    {
        _receiveHandler = std::move(handler);

        ++_stats->receiveHandlerCount;
    }


    // ----------------------------------------------
    // Register Error Handler
    // ----------------------------------------------

    void SetErrorHandler(
        ErrorHandler handler
    ) override
    {
        _errorHandler = std::move(handler);

        ++_stats->errorHandlerCount;
    }


    // ----------------------------------------------
    // Get Transport State
    // ----------------------------------------------

    TransportState GetState() const override
    {
        return _state;
    }


    // ----------------------------------------------
    // Check Receive Handler
    // ----------------------------------------------

    bool HasReceiveHandler() const
    {
        return static_cast<bool>(_receiveHandler);
    }


private:

    std::shared_ptr<MockTransportStats> _stats;

    TransportState _state{
        TransportState::Created
    };

    ReceiveHandler _receiveHandler;

    ErrorHandler _errorHandler;
};


// ==================================================
// 4. Test Transport Ownership
// ==================================================

void TestTransportOwnership()
{
    auto stats =
        std::make_shared<MockTransportStats>();

    SomeIpConfig config;

    {
        auto transport =
            std::make_unique<MockTransport>(stats);

        SomeIpController controller(
            config,
            std::move(transport)
        );

        Check(
            stats->destructionCount == 0,
            "Transport destroyed too early"
        );
    }

    Check(
        stats->destructionCount == 1,
        "Controller did not destroy owned transport"
    );

    std::cout
        << "[PASS] Transport ownership\n";
}


// ==================================================
// 5. Test Receive Callback Registration
// ==================================================

void TestReceiveCallbackRegistration()
{
    auto stats =
        std::make_shared<MockTransportStats>();

    SomeIpConfig config;

    auto transport =
        std::make_unique<MockTransport>(stats);

    MockTransport* transportPtr =
        transport.get();

    SomeIpController controller(
        config,
        std::move(transport)
    );

    Check(
        transportPtr->HasReceiveHandler(),
        "Receive callback was not registered"
    );

    Check(
        stats->receiveHandlerCount == 1,
        "Unexpected receive handler registration count"
    );

    std::cout
        << "[PASS] Receive callback registration\n";
}


// ==================================================
// 6. Test Transport Lifecycle
// ==================================================

void TestTransportLifecycle()
{
    auto stats =
        std::make_shared<MockTransportStats>();

    SomeIpConfig config;

    auto transport =
        std::make_unique<MockTransport>(stats);

    SomeIpController controller(
        config,
        std::move(transport)
    );

    Check(
        !controller.IsTransportRunning(),
        "Transport should not initially be running"
    );

    controller.InitializeTransport();

    Check(
        stats->initializeCount == 1,
        "Transport initialization failed"
    );

    controller.StartTransport();

    Check(
        controller.IsTransportRunning(),
        "Transport did not enter Running state"
    );

    Check(
        stats->startCount == 1,
        "Transport Start was not called"
    );

    controller.StopTransport();

    Check(
        !controller.IsTransportRunning(),
        "Transport remained running after Stop"
    );

    Check(
        stats->stopCount == 1,
        "Transport Stop was not called"
    );

    std::cout
        << "[PASS] Transport lifecycle\n";
}


// ==================================================
// 7. Test Controller Destructor
// ==================================================

void TestControllerDestruction()
{
    auto stats =
        std::make_shared<MockTransportStats>();

    {
        SomeIpConfig config;

        auto transport =
            std::make_unique<MockTransport>(stats);

        SomeIpController controller(
            config,
            std::move(transport)
        );

        controller.InitializeTransport();

        controller.StartTransport();
    }

    Check(
        stats->stopCount == 1,
        "Controller destructor did not stop transport"
    );

    Check(
        stats->destructionCount == 1,
        "Transport destructor was not called"
    );

    // One registration during construction,
    // one clearing operation during destruction.

    Check(
        stats->receiveHandlerCount == 2,
        "Receive callback was not cleared"
    );

    std::cout
        << "[PASS] Controller destruction\n";
}


// ==================================================
// 8. Test Standalone Controller
// ==================================================

void TestStandaloneController()
{
    SomeIpConfig config;

    SomeIpController controller(config);

    Check(
        !controller.IsTransportRunning(),
        "Standalone controller unexpectedly has transport"
    );

    bool correctError = false;

    try
    {
        controller.InitializeTransport();
    }
    catch (const SomeIpError& error)
    {
        correctError =
            error.Code() ==
            ErrorCode::TransportNotInitialized;
    }

    Check(
        correctError,
        "Standalone controller did not reject transport initialization"
    );

    std::cout
        << "[PASS] Standalone controller compatibility\n";
}


// ==================================================
// 9. Test Lifecycle Adapter
// ==================================================

void TestLifecycleAdapter()
{
    SilKitLifecycleAdapter lifecycle;

    bool communicationReady = false;

    bool running = false;

    bool stopping = false;


    lifecycle.SetCommunicationReadyHandler(
        [&]()
        {
            communicationReady = true;
        }
    );


    lifecycle.SetRunningHandler(
        [&]()
        {
            running = true;
        }
    );


    lifecycle.SetStoppingHandler(
        [&]()
        {
            stopping = true;
        }
    );


    lifecycle.OnCommunicationReady();

    Check(
        communicationReady,
        "CommunicationReady callback not executed"
    );


    lifecycle.OnRunning();

    Check(
        running,
        "Running callback not executed"
    );


    lifecycle.OnStopping();

    Check(
        stopping,
        "Stopping callback not executed"
    );


    lifecycle.OnStopped();

    Check(
        lifecycle.GetState() ==
        SomeIpLifecycleState::Stopped,
        "Lifecycle did not reach Stopped state"
    );

    std::cout
        << "[PASS] Lifecycle state transitions\n";
}


// ==================================================
// 10. Main
// ==================================================

int main()
{
    try
    {
        std::cout
            << "====================================\n";

        std::cout
            << "SOME/IP Architecture Tests\n";

        std::cout
            << "====================================\n";


        TestTransportOwnership();

        TestReceiveCallbackRegistration();

        TestTransportLifecycle();

        TestControllerDestruction();

        TestStandaloneController();

        TestLifecycleAdapter();


        std::cout
            << "====================================\n";

        std::cout
            << "All architecture tests passed\n";

        std::cout
            << "====================================\n";

        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr
            << "[FAIL] "
            << error.what()
            << '\n';

        return 1;
    }
}