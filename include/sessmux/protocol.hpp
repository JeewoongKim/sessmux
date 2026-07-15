#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace sessmux {

inline constexpr std::uint32_t kMagic = 0x534D5831U ; // "SMX1"
inline constexpr std::uint16_t kProtocolVersion = 1U ;
inline constexpr std::size_t kHeaderSize = 16U ;
inline constexpr std::uint32_t kMaxPayloadSize = 64U * 1024U ;

enum class MessageType : std::uint16_t {

    EchoRequest = 1U,
    EchoResponse = 2U,

} ;

struct Header {

    std::uint32_t magic{kMagic} ;
    std::uint16_t version{kProtocolVersion} ;
    MessageType message_type{MessageType::EchoRequest} ;
    std::uint32_t request_id{0U} ;
    std::uint32_t payload_length{0U} ;

} ;

using EncodedHeader = std::array<std::byte, kHeaderSize> ;

enum class ProtocolError {

    None,
    InvalidMagic,
    UnsupportedVersion,
    InvalidMessageType,
    InvalidRequestId,
    PayloadTooLarge,

} ;

// TODO: Convert host-order Header fields to the 16-byte network wire format.
[[nodiscard]] EncodedHeader encode_header(const Header& header) ;

// TODO: Convert the 16-byte network wire format to host-order Header fields.
[[nodiscard]] Header decode_header(const EncodedHeader& encoded) ;

// TODO: Check whether a decoded Header follows the Phase 1 protocol rules.
[[nodiscard]] ProtocolError validate_header(const Header& header) ;

} // namespace sessmux
