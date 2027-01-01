#include "SilKitUdpTransport.hpp"

#include "silkit/util/Span.hpp"

#include <charconv>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <utility>

namespace SilKitSomeIp
{

namespace
{

void WriteUint16(
    Payload& buffer,
    std::size_t offset,
    std::uint16_t value
)
{
    buffer[offset] =
        static_cast<std::uint8_t>(
            value >> 8
        );
    buffer[offset + 1] =
        static_cast<std::uint8_t>(
            value & 0xFF
        );
}

void WriteUint32(
    Payload& buffer,
    std::size_t offset,
    std::uint32_t value
)
{
    buffer[offset] =
        static_cast<std::uint8_t>(
            value >> 24
        );
    buffer[offset + 1] =
        static_cast<std::uint8_t>(
            value >> 16
        );
    buffer[offset + 2] =
        static_cast<std::uint8_t>(
            value >> 8
        );
    buffer[offset + 3] =
        static_cast<std::uint8_t>(
            value
        );
}

std::uint16_t ReadUint16(
    const Payload& buffer,
    std::size_t offset
)
{
    return
        (static_cast<std::uint16_t>(
            buffer[offset]
        ) << 8)
        |
        static_cast<std::uint16_t>(
            buffer[offset + 1]
        );
}

std::uint32_t ReadUint32(
    const Payload& buffer,
    std::size_t offset
)
{
    return
        (static_cast<std::uint32_t>(
            buffer[offset]
        ) << 24)
        |
        (static_cast<std::uint32_t>(
            buffer[offset + 1]
        ) << 16)
        |
        (static_cast<std::uint32_t>(
            buffer[offset + 2]
        ) << 8)
        |
        static_cast<std::uint32_t>(
            buffer[offset + 3]
        );
}

} // namespace


SilKitUdpTransport::SilKitUdpTransport(
    SilKit::IParticipant* participant,
    const SomeIpConfig& config
)
    : _participant(participant),
      _config(config)
{
    if (_participant == nullptr)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "SIL Kit participant cannot be null"
        );
    }

    Ipv4Address localAddress{};

    if (!ParseIpv4Address(
            _config.localIpAddress,
            localAddress
        ))
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "Invalid local IPv4 address"
        );
    }

    MacAddress localMac{};

    if (!ParseMacAddress(
            _config.macAddress,
            localMac
        ))
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "Invalid local MAC address"
        );
    }
}

SilKitUdpTransport::~SilKitUdpTransport()
{
    try
    {
        Stop();
    }
    catch (...)
    {
    }
}

bool SilKitUdpTransport::ParseIpv4Address(
    const std::string& text,
    Ipv4Address& address
)
{
    std::size_t start = 0;

    for (std::size_t index = 0;
         index < 4;
         ++index)
    {
        if (start >= text.size())
            return false;

        std::size_t separator =
            text.find('.', start);

        if (index == 3)
            separator = text.size();

        if (separator == std::string::npos ||
            separator == start)
        {
            return false;
        }

        unsigned int octet = 0;

        const char* first =
            text.data() + start;
        const char* last =
            text.data() + separator;

        const auto result =
            std::from_chars(
                first,
                last,
                octet
            );

        if (result.ec !=
                std::errc{} ||
            result.ptr != last ||
            octet > 255)
        {
            return false;
        }

        address[index] =
            static_cast<std::uint8_t>(
                octet
            );

        start = separator + 1;
    }

    return true;
}

bool SilKitUdpTransport::ParseMacAddress(
    const std::string& text,
    MacAddress& address
)
{
    if (text.size() != 17)
        return false;

    for (std::size_t index = 0;
         index < 6;
         ++index)
    {
        if (index < 5 &&
            text[index * 3 + 2] != ':')
        {
            return false;
        }

        unsigned int byte = 0;

        const char* first =
            text.data() + index * 3;
        const char* last =
            first + 2;

        const auto result =
            std::from_chars(
                first,
                last,
                byte,
                16
            );

        if (result.ec !=
                std::errc{} ||
            result.ptr != last)
        {
            return false;
        }

        address[index] =
            static_cast<std::uint8_t>(
                byte
            );
    }

    return true;
}

std::uint16_t SilKitUdpTransport::
InternetChecksum(
    const std::uint8_t* data,
    std::size_t length
)
{
    std::uint32_t sum = 0;

    while (length >= 2)
    {
        sum +=
            (static_cast<std::uint32_t>(
                data[0]
            ) << 8)
            |
            static_cast<std::uint32_t>(
                data[1]
            );

        data += 2;
        length -= 2;
    }

    if (length == 1)
    {
        sum +=
            static_cast<std::uint32_t>(
                data[0]
            ) << 8;
    }

    while (sum >> 16)
    {
        sum =
            (sum & 0xFFFF) +
            (sum >> 16);
    }

    return static_cast<std::uint16_t>(
        ~sum
    );
}

std::uint16_t SilKitUdpTransport::
InternetChecksum(
    const Payload& data
)
{
    return InternetChecksum(
        data.data(),
        data.size()
    );
}

void SilKitUdpTransport::Initialize()
{
    std::lock_guard<std::mutex> lock(
        _mutex
    );

    if (_state != TransportState::Created)
    {
        throw SomeIpError(
            ErrorCode::InvalidState,
            "UDP transport cannot be initialized "
            "in its current state"
        );
    }

    _ethernetAdapter =
        std::make_unique<
            SilKitEthernetAdapter
        >(
            _participant,
            _config
        );

    _ethernetAdapter->
        SetFrameReceiveHandler(
            [this](const Payload& frame)
            {
                HandleEthernetFrame(frame);
            }
        );

    _state =
        TransportState::Initialized;
}

void SilKitUdpTransport::Start()
{
    std::lock_guard<std::mutex> lock(
        _mutex
    );

    if (_state ==
        TransportState::Running)
    {
        return;
    }

    if (_state !=
        TransportState::Initialized)
    {
        throw SomeIpError(
            ErrorCode::InvalidState,
            "UDP transport must be initialized "
            "before start"
        );
    }

    _ethernetAdapter->Activate();

    _state =
        TransportState::Running;
}

void SilKitUdpTransport::Stop()
{
    ReceiveHandler receiveHandler;

    {
        std::lock_guard<std::mutex> lock(
            _mutex
        );

        if (_state ==
            TransportState::Stopped)
        {
            return;
        }

        _state =
            TransportState::Stopping;

        receiveHandler =
            _receiveHandler;

        _receiveHandler = {};
        _errorHandler = {};
    }

    if (_ethernetAdapter)
    {
        try
        {
            _ethernetAdapter->Shutdown();
        }
        catch (...)
        {
        }

        _ethernetAdapter.reset();
    }

    std::lock_guard<std::mutex> lock(
        _mutex
    );

    _state =
        TransportState::Stopped;
}

void SilKitUdpTransport::SetReceiveHandler(
    ReceiveHandler handler
)
{
    std::lock_guard<std::mutex> lock(
        _mutex
    );

    _receiveHandler =
        std::move(handler);
}

void SilKitUdpTransport::SetErrorHandler(
    ErrorHandler handler
)
{
    std::lock_guard<std::mutex> lock(
        _mutex
    );

    _errorHandler =
        std::move(handler);
}

TransportState SilKitUdpTransport::
GetState() const
{
    std::lock_guard<std::mutex> lock(
        _mutex
    );

    return _state;
}

Payload SilKitUdpTransport::BuildFrame(
    const TransportEndpoint& source,
    const TransportEndpoint& destination,
    const Payload& udpPayload
) const
{
    Ipv4Address sourceIp{};
    Ipv4Address destinationIp{};
    MacAddress sourceMac{};

    if (!ParseIpv4Address(
            source.ipAddress,
            sourceIp
        ))
    {
        throw SomeIpError(
            ErrorCode::InvalidEndpoint,
            "Invalid UDP source IPv4 address"
        );
    }

    if (!ParseIpv4Address(
            destination.ipAddress,
            destinationIp
        ))
    {
        throw SomeIpError(
            ErrorCode::InvalidEndpoint,
            "Invalid UDP destination IPv4 address"
        );
    }

    if (!ParseMacAddress(
            _config.macAddress,
            sourceMac
        ))
    {
        throw SomeIpError(
            ErrorCode::InvalidConfiguration,
            "Invalid local MAC address"
        );
    }

    if (source.port == 0 ||
        destination.port == 0)
    {
        throw SomeIpError(
            ErrorCode::InvalidEndpoint,
            "UDP source and destination ports "
            "must be nonzero"
        );
    }

    if (udpPayload.size() >
        65507)
    {
        throw SomeIpError(
            ErrorCode::InvalidArgument,
            "UDP payload exceeds 65507 bytes"
        );
    }

    Payload frame(14);

    // Ethernet destination:
    // broadcast until an ARP cache is implemented.

    for (std::size_t index = 0;
         index < 6;
         ++index)
    {
        frame[index] = 0xFF;
    }

    std::memcpy(
        frame.data() + 6,
        sourceMac.data(),
        6
    );

    frame[12] = 0x08;
    frame[13] = 0x00;

    Payload ipv4Header(20);

    ipv4Header[0] = 0x45;
    ipv4Header[1] = 0;

    const std::uint16_t ipTotalLength =
        static_cast<std::uint16_t>(
            20 + 8 + udpPayload.size()
        );

    WriteUint16(
        ipv4Header,
        2,
        ipTotalLength
    );
    WriteUint16(
        ipv4Header,
        4,
        1
    );
    WriteUint16(
        ipv4Header,
        6,
        0x4000
    );
    ipv4Header[8] = 64;
    ipv4Header[9] = 17;

    std::memcpy(
        ipv4Header.data() + 12,
        sourceIp.data(),
        4
    );
    std::memcpy(
        ipv4Header.data() + 16,
        destinationIp.data(),
        4
    );

    const std::uint16_t ipChecksum =
        InternetChecksum(
            ipv4Header
        );

    WriteUint16(
        ipv4Header,
        10,
        ipChecksum
    );

    Payload udpDatagram(
        8 + udpPayload.size()
    );

    WriteUint16(
        udpDatagram,
        0,
        source.port
    );
    WriteUint16(
        udpDatagram,
        2,
        destination.port
    );
    WriteUint16(
        udpDatagram,
        4,
        static_cast<std::uint16_t>(
            udpDatagram.size()
        )
    );

    if (!udpPayload.empty())
    {
        std::memcpy(
            udpDatagram.data() + 8,
            udpPayload.data(),
            udpPayload.size()
        );
    }

    Payload checksumInput;
    checksumInput.reserve(
        12 +
        udpDatagram.size()
    );

    checksumInput.insert(
        checksumInput.end(),
        sourceIp.begin(),
        sourceIp.end()
    );
    checksumInput.insert(
        checksumInput.end(),
        destinationIp.begin(),
        destinationIp.end()
    );

    checksumInput.push_back(0);
    checksumInput.push_back(17);

    checksumInput.push_back(
        static_cast<std::uint8_t>(
            udpDatagram.size() >> 8
        )
    );
    checksumInput.push_back(
        static_cast<std::uint8_t>(
            udpDatagram.size()
        )
    );
    checksumInput.insert(
        checksumInput.end(),
        udpDatagram.begin(),
        udpDatagram.end()
    );

    if ((checksumInput.size() & 1) != 0)
        checksumInput.push_back(0);

    std::uint16_t udpChecksum =
        InternetChecksum(
            checksumInput
        );

    if (udpChecksum == 0)
        udpChecksum = 0xFFFF;

    WriteUint16(
        udpDatagram,
        6,
        udpChecksum
    );

    frame.insert(
        frame.end(),
        ipv4Header.begin(),
        ipv4Header.end()
    );
    frame.insert(
        frame.end(),
        udpDatagram.begin(),
        udpDatagram.end()
    );

    return frame;
}

void SilKitUdpTransport::Send(
    const TransportEndpoint& source,
    const TransportEndpoint& destination,
    const Payload& payload
)
{
    if (source.protocol !=
        TransportProtocol::UDP ||
        destination.protocol !=
        TransportProtocol::UDP)
    {
        throw SomeIpError(
            ErrorCode::InvalidEndpoint,
            "SilKitUdpTransport accepts "
            "UDP endpoints only"
        );
    }

    TransportState state;

    {
        std::lock_guard<std::mutex> lock(
            _mutex
        );
        state = _state;
    }

    if (state !=
        TransportState::Running)
    {
        throw SomeIpError(
            ErrorCode::TransportNotRunning,
            "UDP transport is not running"
        );
    }

    Payload frame =
        BuildFrame(
            source,
            destination,
            payload
        );

    _ethernetAdapter->SendFrame(
        frame
    );
}

void SilKitUdpTransport::
HandleEthernetFrame(
    const Payload& ethernetFrame
)
{
    if (ethernetFrame.size() < 42)
    {
        ReportError(
            ErrorCode::ReceiveFailed,
            "Received Ethernet frame is too short"
        );
        return;
    }

    if (ethernetFrame[12] != 0x08 ||
        ethernetFrame[13] != 0x00)
    {
        return;
    }

    const std::size_t ipOffset = 14;

    const std::uint8_t ipVersion =
        ethernetFrame[ipOffset] >>
        4;

    if (ipVersion != 4)
    {
        ReportError(
            ErrorCode::ReceiveFailed,
            "Unsupported IP packet version"
        );
        return;
    }

    const std::size_t ipHeaderLength =
        (ethernetFrame[ipOffset] &
         0x0F) * 4;

    if (ipHeaderLength < 20 ||
        ethernetFrame.size() <
        ipOffset + ipHeaderLength)
    {
        ReportError(
            ErrorCode::ReceiveFailed,
            "Malformed IPv4 header"
        );
        return;
    }

    if (ethernetFrame[ipOffset + 9] != 17)
        return;

    const std::uint16_t ipTotalLength =
        ReadUint16(
            ethernetFrame,
            ipOffset + 2
        );

    if (ipTotalLength <
        ipHeaderLength + 8 ||
        ethernetFrame.size() <
        ipOffset + ipTotalLength)
    {
        ReportError(
            ErrorCode::ReceiveFailed,
            "Malformed IPv4 total length"
        );
        return;
    }

    Payload ipHeader(
        ethernetFrame.begin() +
            ipOffset,
        ethernetFrame.begin() +
            ipOffset +
            ipHeaderLength
    );

    if (InternetChecksum(ipHeader) != 0)
    {
        ReportError(
            ErrorCode::ReceiveFailed,
            "Invalid IPv4 header checksum"
        );
        return;
    }

    const std::size_t udpOffset =
        ipOffset +
        ipHeaderLength;

    const std::uint16_t sourcePort =
        ReadUint16(
            ethernetFrame,
            udpOffset
        );
    const std::uint16_t destinationPort =
        ReadUint16(
            ethernetFrame,
            udpOffset + 2
        );
    const std::uint16_t udpLength =
        ReadUint16(
            ethernetFrame,
            udpOffset + 4
        );

    if (udpLength < 8 ||
        udpOffset + udpLength >
        ipOffset + ipTotalLength)
    {
        ReportError(
            ErrorCode::ReceiveFailed,
            "Malformed UDP datagram length"
        );
        return;
    }

    if (destinationPort !=
        _config.localPort)
    {
        return;
    }

    const std::uint16_t udpChecksum =
        ReadUint16(
            ethernetFrame,
            udpOffset + 6
        );

    if (udpChecksum != 0)
    {
        Payload checksumInput;

        checksumInput.insert(
            checksumInput.end(),
            ethernetFrame.begin() +
                ipOffset + 12,
            ethernetFrame.begin() +
                ipOffset + 16
        );
        checksumInput.insert(
            checksumInput.end(),
            ethernetFrame.begin() +
                ipOffset + 16,
            ethernetFrame.begin() +
                ipOffset + 20
        );
        checksumInput.push_back(0);
        checksumInput.push_back(17);
        checksumInput.push_back(
            static_cast<std::uint8_t>(
                udpLength >> 8
            )
        );
        checksumInput.push_back(
            static_cast<std::uint8_t>(
                udpLength
            )
        );
        checksumInput.insert(
            checksumInput.end(),
            ethernetFrame.begin() +
                udpOffset,
            ethernetFrame.begin() +
                udpOffset +
                udpLength
        );

        if ((checksumInput.size() & 1) != 0)
            checksumInput.push_back(0);

        if (InternetChecksum(
                checksumInput
            ) != 0)
        {
            ReportError(
                ErrorCode::ReceiveFailed,
                "Invalid UDP checksum"
            );
            return;
        }
    }

    Payload udpPayload(
        ethernetFrame.begin() +
            udpOffset + 8,
        ethernetFrame.begin() +
            udpOffset +
            udpLength
    );

    TransportMessage message;

    message.source.protocol =
        TransportProtocol::UDP;
    message.source.port =
        sourcePort;

    message.destination.protocol =
        TransportProtocol::UDP;
    message.destination.port =
        destinationPort;

    message.source.ipAddress =
        std::to_string(
            ethernetFrame[ipOffset + 12]
        ) +
        "." +
        std::to_string(
            ethernetFrame[ipOffset + 13]
        ) +
        "." +
        std::to_string(
            ethernetFrame[ipOffset + 14]
        ) +
        "." +
        std::to_string(
            ethernetFrame[ipOffset + 15]
        );

    message.destination.ipAddress =
        _config.localIpAddress;
    message.payload =
        std::move(udpPayload);

    ReceiveHandler handler;

    {
        std::lock_guard<std::mutex> lock(
            _mutex
        );
        handler = _receiveHandler;
    }

    if (handler)
    {
        try
        {
            handler(message);
        }
        catch (...)
        {
            ReportError(
                ErrorCode::ReceiveFailed,
                "Transport receive callback "
                "threw an exception"
            );
        }
    }
}

void SilKitUdpTransport::ReportError(
    ErrorCode code,
    const std::string& message
)
{
    TransportErrorInfo error;
    error.code = code;
    error.message = message;

    ErrorHandler handler;

    {
        std::lock_guard<std::mutex> lock(
            _mutex
        );
        handler = _errorHandler;
    }

    if (handler)
    {
        try
        {
            handler(error);
        }
        catch (...)
        {
        }
    }
}

} // namespace SilKitSomeIp
