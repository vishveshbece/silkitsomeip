#pragma once

#include "SilKitEthernetAdapter.hpp"
#include "silkit_someip/ITransport.hpp"

#include <array>
#include <memory>
#include <mutex>

namespace SilKitSomeIp
{

class SilKitUdpTransport final : public ITransport
{
public:

    SilKitUdpTransport(
        SilKit::IParticipant* participant,
        const SomeIpConfig& config
    );

    ~SilKitUdpTransport() override;

    SilKitUdpTransport(
        const SilKitUdpTransport&
    ) = delete;

    SilKitUdpTransport& operator=(
        const SilKitUdpTransport&
    ) = delete;

    void Initialize() override;

    void Start() override;

    void Stop() override;

    void Send(
        const TransportEndpoint& source,
        const TransportEndpoint& destination,
        const Payload& payload
    ) override;

    void SetReceiveHandler(
        ReceiveHandler handler
    ) override;

    void SetErrorHandler(
        ErrorHandler handler
    ) override;

    TransportState GetState() const override;

private:

    using Ipv4Address =
        std::array<std::uint8_t, 4>;

    using MacAddress =
        std::array<std::uint8_t, 6>;

    mutable std::mutex _mutex;

    SilKit::IParticipant* _participant;
    SomeIpConfig _config;
    std::unique_ptr<SilKitEthernetAdapter>
        _ethernetAdapter;

    TransportState _state{
        TransportState::Created
    };

    ReceiveHandler _receiveHandler;
    ErrorHandler _errorHandler;

    static bool ParseIpv4Address(
        const std::string& text,
        Ipv4Address& address
    );

    static bool ParseMacAddress(
        const std::string& text,
        MacAddress& address
    );

    static std::uint16_t InternetChecksum(
        const std::uint8_t* data,
        std::size_t length
    );

    static std::uint16_t InternetChecksum(
        const Payload& data
    );

    Payload BuildFrame(
        const TransportEndpoint& source,
        const TransportEndpoint& destination,
        const Payload& udpPayload
    ) const;

    void HandleEthernetFrame(
        const Payload& ethernetFrame
    );

    void ReportError(
        ErrorCode code,
        const std::string& message
    );
};

} // namespace SilKitSomeIp
