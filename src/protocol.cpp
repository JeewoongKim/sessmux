#include "sessmux/protocol.hpp"

#include <arpa/inet.h>
#include <cstring>

namespace sessmux {

EncodedHeader
encode_header (const Header& header) {

    EncodedHeader encoded{} ;
    const std::uint32_t magic_network = htonl(header.magic) ;
    const std::uint16_t version_network = htons(header.version) ;
    const std::uint16_t message_type_network = 
        htons(static_cast<std::uint16_t>(header.message_type)) ;
    const std::uint32_t request_id_network = htonl(header.request_id) ;
    const std::uint32_t payload_len_network = htonl(header.payload_length) ;

    std::memcpy(encoded.data(), &magic_network, sizeof(magic_network)) ;
    std::memcpy(encoded.data() + 4, &version_network, sizeof(version_network)) ;
    std::memcpy(encoded.data() + 6, &message_type_network, sizeof(message_type_network)) ;
    std::memcpy(encoded.data() + 8, &request_id_network, sizeof(request_id_network)) ;
    std::memcpy(encoded.data() + 12, &payload_len_network, sizeof(payload_len_network)) ;

    return encoded ;

}

Header
decode_header (const EncodedHeader& encoded) {

    throw std::logic_error{"decode_header() is not implemented"} ;

}

ProtocolError
validate_header (const Header& header) {

    throw std::logic_error{"validate_header() is not implemented"} ;

}

} // namespace sessmux
