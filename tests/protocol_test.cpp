#include "sessmux/protocol.hpp"
#include "test_helpers.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace {

sessmux::Header
make_valid_header () {

    return sessmux::Header {
        .magic = sessmux::kMagic,
        .version = sessmux::kProtocolVersion,
        .message_type = sessmux::MessageType::EchoRequest,
        .request_id = 1U,
        .payload_length = 13U,
    } ;
}

void
test_header_round_trip () {

    const sessmux::Header original {
        .magic = sessmux::kMagic,
        .version = sessmux::kProtocolVersion,
        .message_type = sessmux::MessageType::EchoRequest,
        .request_id = 0x12345678U,
        .payload_length = 0x0010203U,
    } ;

    const sessmux::EncodedHeader encoded = sessmux::encode_header(original) ;
    const sessmux::Header decoded = sessmux::decode_header(encoded) ;

    CHECK(decoded.magic == original.magic) ;
    CHECK(decoded.version == original.version) ;
    CHECK(decoded.message_type == original.message_type) ;
    CHECK(decoded.request_id == original.request_id) ;
    CHECK(decoded.payload_length == original.payload_length) ;
}

void
test_encode_uses_network_byte_order () {

    const sessmux::Header header {
        .magic = 0x01020304U,
        .version = 0x0506U,
        .message_type = static_cast<sessmux::MessageType>(0x0708U),
        .request_id = 0x090A0B0CU,
        .payload_length = 0x0D0E0F10U,
    } ;
    const sessmux::EncodedHeader encoded = sessmux::encode_header(header) ;
    const std::array<unsigned int, 16> expected {
        0x01U, 0x02U, 0x03U, 0x04U,
        0x05U, 0x06U,
        0x07U, 0x08U,
        0x09U, 0x0AU, 0x0BU, 0x0CU,
        0x0DU, 0x0EU, 0x0FU, 0x10U,
    } ;

    for (std::size_t i = 0 ; i < encoded.size() ; ++i) {

        CHECK(std::to_integer<unsigned int>(encoded[i]) == expected[i]) ;

    }

}

void
test_validate_accepts_echo_request () {

    const sessmux::Header header = make_valid_header() ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::None) ;

}

void
test_validate_accepts_echo_response () {

    sessmux::Header header = make_valid_header() ;
    header.message_type = sessmux::MessageType::EchoResponse ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::None) ;

}

void
test_validate_rejects_invalid_magic () {

    sessmux::Header header = make_valid_header() ;
    header.magic ^= 0xFFFFFFFFU ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::InvalidMagic) ;

}

void
test_validate_rejects_unsupported_version () {

    sessmux::Header header = make_valid_header() ;
    header.version = static_cast<std::uint16_t>(sessmux::kProtocolVersion + 1U) ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::UnsupportedVersion) ;

}

void
test_validate_rejects_unknown_message_type () {

    sessmux::Header header = make_valid_header() ;
    header.message_type = static_cast<sessmux::MessageType>(0xFFFFU) ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::InvalidMessageType) ;

}

void
test_validate_rejects_zero_request_id () {

    sessmux::Header header = make_valid_header() ;
    header.request_id = 0U ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::InvalidRequestId) ;

}

void
test_validate_accepts_empty_payload () {

    sessmux::Header header = make_valid_header() ;
    header.payload_length = 0U ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::None) ;

}

void
test_validate_accepts_maximum_payload () {

    sessmux::Header header = make_valid_header() ;
    header.payload_length = sessmux::kMaxPayloadSize ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::None) ;

}

void
test_validate_rejects_oversized_payload () {

    sessmux::Header header = make_valid_header() ;
    header.payload_length = sessmux::kMaxPayloadSize + 1U ;

    CHECK(sessmux::validate_header(header) == sessmux::ProtocolError::PayloadTooLarge) ;

}

} // namespace

int
main () {

    test::run("header encode/decode round trip", test_header_round_trip) ;
    test::run("encode uses network byte order", test_encode_uses_network_byte_order) ;
    test::run("validate accepts EchoRequest", test_validate_accepts_echo_request) ;
    test::run("validate accepts EchoResponse", test_validate_accepts_echo_response) ;
    test::run("validate rejects invalid magic", test_validate_rejects_invalid_magic) ;
    test::run("validate rejects unsupported version", test_validate_rejects_unsupported_version) ;
    test::run("validate rejects unknown message type", test_validate_rejects_unknown_message_type) ;
    test::run("validate rejects zero request ID", test_validate_rejects_zero_request_id) ;
    test::run("validate accepts empty payload", test_validate_accepts_empty_payload) ;
    test::run("validate accepts maximum payload", test_validate_accepts_maximum_payload) ;
    test::run("validate rejects oversized payload", test_validate_rejects_oversized_payload) ;

    return test::finish() ;

}
