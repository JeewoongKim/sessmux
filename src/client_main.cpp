#include "sessmux/ipv4_endpoint.hpp"
#include "sessmux/protocol.hpp"
#include "sessmux/socket_io.hpp"

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <algorithm>
#include <vector>
#include <string_view>

#include <sys/socket.h>
#include <unistd.h>

namespace {

void
print_usage (const std::string_view program) {

    std::cerr << "Usage: " << program << " <server-ipv4> <port> <message>\n"
              << "Example: " << program << " 127.0.0.1 9000 \"hello sessmux\"\n" ;

}

}

int
main (int argc, char * argv[]) {

    if (argc == 2 && std::string_view{argv[1]} == "--help") {

        print_usage(argv[0]) ;
        return 0 ;

    }

    if (argc != 4) {

        std::cerr << "error: invalid arguments\n" ;
        print_usage(argv[0]) ;
        return 1 ;

    }

    std::string server_address = argv[1] ;
    std::string port_text = argv[2] ;
    std::string message = argv[3] ;

    if (message.size() > sessmux::kMaxPayloadSize) {

        std::cerr << "message is too large: " << message.size() << " bytes\n" ;
        return 1 ;

    }

    std::uint16_t port{} ;
    std::string error_message ;

    if (!sessmux::parse_port(port_text, port, error_message)) {

        std::cerr << "invalid port: " << error_message << '\n' ;
        return 1 ;

    }

    sockaddr_in server_endpoint{} ;

    if (!sessmux::make_ipv4_endpoint(server_address, port, server_endpoint, error_message)) {

        std::cerr << "error: " << error_message << '\n' ;
        return 1 ;

    }

    const int server_fd = ::socket(AF_INET, SOCK_STREAM, 0) ;

    if (server_fd < 0) {

        std::cerr << "socket failed: " << std::strerror(errno) << '\n' ;
        return 1 ;

    }

    if (::connect(server_fd, reinterpret_cast<const sockaddr*>(&server_endpoint), 
                    sizeof(server_endpoint)) < 0) {

        std::cerr << "connection failed for " << server_address << ':' << port << ": "
                  << std::strerror(errno) << '\n' ;
        ::close(server_fd) ;
        return 1 ;

    }

    const sessmux::Header request_header{
        .magic = sessmux::kMagic,
        .version = sessmux::kProtocolVersion,
        .message_type = sessmux::MessageType::EchoRequest,
        .request_id = 1,
        .payload_length = static_cast<std::uint32_t>(message.size()),
    } ;
    const sessmux::EncodedHeader encoded_request_header = sessmux::encode_header(request_header) ;
    const sessmux::WriteResult header_send_result = sessmux::send_all(server_fd,
                                                        std::span<const std::byte>{
                                                            encoded_request_header.data(),
                                                            encoded_request_header.size()}) ;

    if (!header_send_result.success) {

        std::cerr << "Failed to send request header: wrote "
                  << header_send_result.bytes_written << " of "
                  << encoded_request_header.size() << " bytes\n" ;
        ::close(server_fd) ;
        return 1 ;

    }

    const sessmux::WriteResult payload_send_result =
                    sessmux::send_all(server_fd, std::span<const std::byte>{
                                              reinterpret_cast<const std::byte*>(message.data()),
                                                                                 message.size()}) ;

    if (!payload_send_result.success) {

        std::cerr << "Failed to send request payload: wrote "
                  << payload_send_result.bytes_written << " of "
                  << message.size() << " bytes\n" ;
        ::close(server_fd) ;
        return 1 ;

    }

    sessmux::EncodedHeader encoded_response_header{} ;
    const sessmux::ReadResult header_read_result = sessmux::read_exact(server_fd,
                                                        std::span<std::byte>{
                                                            encoded_response_header.data(),
                                                            encoded_response_header.size()}) ;

    if (header_read_result.status != sessmux::ReadStatus::Success) {

        std::cerr << "Failed to receive response header" ;
        ::close(server_fd) ;
        return 1 ;

    }

    const sessmux::Header response_header = sessmux::decode_header(encoded_response_header) ;
    const sessmux::ProtocolError validation_error = sessmux::validate_header(response_header) ;

    if (validation_error != sessmux::ProtocolError::None) {

        std::cerr << "Protocol error\n" ;
        ::close(server_fd) ;
        return 1 ;

    }

    if (response_header.message_type != sessmux::MessageType::EchoResponse) {

        std::cerr << "Protocol error: expected EchoResponse\n" ;
        ::close(server_fd) ;
        return 1 ;

    }

    if (response_header.request_id != request_header.request_id) {

        std::cerr << "Invalid request ID: expected " << request_header.request_id << ", received "
                  << response_header.request_id << '\n' ;
        ::close(server_fd) ;
        return 1 ;

    }

    if (response_header.payload_length != request_header.payload_length) {

        std::cerr << "Invalid payload length: expected " << request_header.payload_length
                  << ", received " << response_header.payload_length << '\n' ;
        ::close(server_fd) ;
        return 1 ;

    }

    const std::size_t response_payload_length = 
                                static_cast<std::size_t>(request_header.payload_length) ;
    std::vector<std::byte> response_payload(response_payload_length) ;
    const sessmux::ReadResult payload_read_result =
        sessmux::read_exact(server_fd, std::span<std::byte>{
                                                    response_payload.data(),
                                                    response_payload.size()}) ;

    if (payload_read_result.status != sessmux::ReadStatus::Success) {

        std::cerr << "Failed to read response payload: received "
                  << payload_read_result.bytes_read << " of "
                  << message.size() << " bytes\n" ;
        ::close(server_fd) ;
        return 1 ;

    }

    const std::span<const std::byte> request_payload{
        reinterpret_cast<const std::byte*>(message.data()), message.size()} ;

    if (!std::equal(response_payload.begin(), response_payload.end(),
                    request_payload.begin(), request_payload.end())) {

        std::cerr << "Response payload does not match request\n" ;
        ::close(server_fd) ;
        return 1 ;

    }

    std::cout << "Echo response verified: request_id=" << request_header.request_id
              << " payload_length=" << response_header.payload_length << '\n' ;
    ::close(server_fd) ;
    return 0 ;

}
