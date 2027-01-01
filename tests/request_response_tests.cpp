#include "SomeIpController.hpp"
#include "silkit_someip/ITransport.hpp"

#include <cassert>
#include <iostream>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

using namespace SilKitSomeIp;


class MockTransport final : public ITransport
{
public:

    void Initialize() override
    {
        _state =
            TransportState::Initialized;
    }

    void Start() override
    {
        _state =
            TransportState::Running;
    }

    void Stop() override
    {
        _receiveHandler = {};
        _state =
            TransportState::Stopped;
    }

    void Send(
        const TransportEndpoint& source,
        const TransportEndpoint& destination,
        const Payload& payload
    ) override
    {
        TransportMessage message;
        message.source = source;
        message.destination = destination;
        message.payload = payload;

        std::lock_guard<
            std::mutex
        > lock(_mutex);

        sentMessages.push_back(
            std::move(message)
        );
    }

    void SetReceiveHandler(
        ReceiveHandler handler
    ) override
    {
        _receiveHandler =
            std::move(handler);
    }

    void SetErrorHandler(
        ErrorHandler handler
    ) override
    {
        _errorHandler =
            std::move(handler);
    }

    TransportState GetState() const override
    {
        return _state;
    }

    void Inject(
        const TransportMessage& message
    )
    {
        if (_receiveHandler)
            _receiveHandler(message);
    }

    TransportMessage TakeSent()
    {
        std::lock_guard<
            std::mutex
        > lock(_mutex);

        assert(
            !sentMessages.empty()
        );

        TransportMessage message =
            sentMessages.back();

        sentMessages.pop_back();

        return message;
    }

    std::size_t SentCount() const
    {
        std::lock_guard<
            std::mutex
        > lock(_mutex);

        return sentMessages.size();
    }

private:

    mutable std::mutex _mutex;
    TransportState _state{
        TransportState::Created
    };
    ReceiveHandler _receiveHandler;
    ErrorHandler _errorHandler;
    std::vector<
        TransportMessage
    > sentMessages;
};


int main()
{
    SomeIpConfig serverConfig;
    serverConfig.controllerName =
        "Server";
    serverConfig.networkName =
        "EthernetNetwork";
    serverConfig.localIpAddress =
        "192.168.10.10";
    serverConfig.localPort = 30501;
    serverConfig.clientId = 0x0100;

    SomeIpConfig clientConfig =
        serverConfig;
    clientConfig.controllerName =
        "Client";
    clientConfig.localIpAddress =
        "192.168.10.20";
    clientConfig.localPort = 30502;
    clientConfig.clientId = 0x0200;

    auto serverTransport =
        std::make_unique<
            MockTransport
        >();

    MockTransport* serverTransportPtr =
        serverTransport.get();

    SomeIpController server(
        serverConfig,
        std::move(serverTransport)
    );

    server.InitializeTransport();
    server.StartTransport();

    server.OfferService(
        0x1234,
        0x0001
    );

    server.RegisterMethodHandler(
        0x1234,
        0x0001,
        0x0001,
        [](const Request& request)
            -> Response
        {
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

    auto clientTransport =
        std::make_unique<
            MockTransport
        >();

    MockTransport* clientTransportPtr =
        clientTransport.get();

    SomeIpController client(
        clientConfig,
        std::move(clientTransport)
    );

    client.InitializeTransport();
    client.StartTransport();

    bool responseReceived = false;

    client.RequestMethod(
        0x1234,
        0x0001,
        0x0001,
        {0x10, 0x20, 0x30},
        [&](const Response& response)
        {
            responseReceived =
                response.returnCode ==
                ReturnCode::Ok &&
                response.payload ==
                Payload({0x10, 0x20, 0x30});
        }
    );

    assert(
        clientTransportPtr->
            SentCount() == 1
    );

    TransportMessage request =
        clientTransportPtr->TakeSent();

    serverTransportPtr->Inject(
        request
    );

    assert(
        serverTransportPtr->
            SentCount() == 1
    );

    TransportMessage response =
        serverTransportPtr->TakeSent();

    clientTransportPtr->Inject(
        response
    );

    assert(
        responseReceived
    );

    std::cout
        << "[PASS] Mock request transmission\n";
    std::cout
        << "[PASS] Mock method dispatch\n";
    std::cout
        << "[PASS] Mock response correlation\n";
    std::cout
        << "[PASS] Mock response callback\n";

    return 0;
}
