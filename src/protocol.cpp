#include "sessmux/protocol.hpp"

#include <arpa/inet.h>
#include <cstring>

namespace sessmux {

constexpr std::size_t kMagicOffset = 0U ;
constexpr std::size_t kVersionOffset = 4U ;
constexpr std::size_t kMessageTypeOffset = 6U ;
constexpr std::size_t kRequestIdOffset = 8U ;
constexpr std::size_t kPayloadLengthOffset = 12U ;

EncodedHeader
encode_header (const Header& header) {

    EncodedHeader encoded{} ;

    const std::uint32_t magic_network = htonl(header.magic) ;
    const std::uint16_t version_network = htons(header.version) ;
    const std::uint16_t message_type_network = 
                                    htons(static_cast<std::uint16_t>(header.message_type)) ;
    const std::uint32_t request_id_network = htonl(header.request_id) ;
    const std::uint32_t payload_len_network = htonl(header.payload_length) ;

    std::memcpy(encoded.data() + kMagicOffset, &magic_network, sizeof(magic_network)) ;
    std::memcpy(encoded.data() + kVersionOffset, &version_network, sizeof(version_network)) ;
    std::memcpy(encoded.data() + kMessageTypeOffset, &message_type_network,
                sizeof(message_type_network)) ;
    std::memcpy(encoded.data() + kRequestIdOffset, &request_id_network,
                sizeof(request_id_network)) ;
    std::memcpy(encoded.data() + kPayloadLengthOffset, &payload_len_network,
                sizeof(payload_len_network)) ;

    return encoded ;

}

Header
decode_header (const EncodedHeader& encoded) {

    Header header{} ;

    std::uint32_t magic_network{} ;
    std::uint16_t version_network{} ;
    std::uint16_t message_type_network{} ;
    std::uint32_t request_id_network{} ;
    std::uint32_t payload_length_network{} ;

    std::memcpy(&magic_network, encoded.data() + kMagicOffset, sizeof(magic_network)) ;
    std::memcpy(&version_network, encoded.data() + kVersionOffset, sizeof(version_network)) ;
    std::memcpy(&message_type_network, encoded.data() + kMessageTypeOffset,
                sizeof(message_type_network)) ;
    std::memcpy(&request_id_network, encoded.data() + kRequestIdOffset,
                sizeof(request_id_network)) ;
    std::memcpy(&payload_length_network, encoded.data() + kPayloadLengthOffset,
                 sizeof(payload_length_network)) ;

    header.magic = ntohl(magic_network) ;
    header.version = ntohs(version_network) ;
    header.message_type = static_cast<MessageType>(ntohs(message_type_network)) ;
    header.request_id = ntohl(request_id_network) ;
    header.payload_length = ntohl(payload_length_network) ;

    return header ;

}

ProtocolError
validate_header (const Header& header) {

    if (header.magic != kMagic) { return ProtocolError::InvalidMagic ; }

    if (header.version != kProtocolVersion) { return ProtocolError::UnsupportedVersion ; }

    switch (header.message_type) {

    case MessageType::EchoRequest:
    case MessageType::EchoResponse:
        break ;
    default:
        return ProtocolError::InvalidMessageType ;

    }

    if (header.request_id == 0U) { return ProtocolError::InvalidRequestId ; }

    if (header.payload_length > kMaxPayloadSize) { return ProtocolError::PayloadTooLarge ; }

    return ProtocolError::None ;

}

} // namespace sessmux
