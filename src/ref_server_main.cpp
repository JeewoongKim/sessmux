#include "sessmux/protocol.hpp"
#include "sessmux/ipv4_endpoint.hpp"
#include "sessmux/socket_io.hpp"

#include <utility>
#include <unistd.h>
#include <iostream>
#include <vector>
#include <cerrno>
#include <cstring>
#include <string_view>

namespace {

void
print_usage (const std::string_view program) {

    std::cerr << "Usage: " << program << " <bind-ipv4> <port>\n"
              << "Example: " << program << " 127.0.0.1 9000\n" ;

}

} // namespace

int
main (int argc, char * argv[]) {

    if (argc == 2 && std::string_view{argv[1]} == "--help") {

        print_usage(argv[0]) ;
        return 0 ;

    }

    if (argc != 3) {

        std::cerr << "error: invalid arguments\n" ;
        print_usage(argv[0]) ;
        return 1 ;

    }

    const std::string bind_address = argv[1] ;
    const std::string port_text = argv[2] ;

    std::uint16_t port{} ;
    std::string error_message{} ;

    if (!sessmux::parse_port(port_text, port, error_message)) {

        std::cerr << "invalid port: " << error_message << '\n' ;
        return 1 ;

    }

    sockaddr_in server_endpoint{} ;

    if (!sessmux::make_ipv4_endpoint(bind_address, port, server_endpoint, error_message)) {

        std::cerr << "error: " << error_message << '\n' ;
        return 1 ;

    }

    const int listening_fd = ::socket(AF_INET, SOCK_STREAM, 0) ;

    if (listening_fd < 0) {

        std::cerr << "socket failed: " << std::strerror(errno) << '\n' ;
        return 1 ;

    }

    if (::bind(listening_fd, reinterpret_cast<const sockaddr*>(&server_endpoint), 
                sizeof(server_endpoint)) < 0) {

        std::cerr << "bind failed for " << bind_address << ':' << port << ": "
                << std::strerror(errno) << '\n' ;
        ::close(listening_fd) ;
        return 1 ;

    }

    constexpr int kListenBacklog{8} ;

    if (::listen(listening_fd, kListenBacklog) < 0) {

        std::cerr << "listen failed: " << std::strerror(errno) << '\n' ;
        ::close(listening_fd) ;
        return 1 ;

    }

    std::cout << "listening on " << bind_address << ':' << port << '\n' ;
    int client_fd{-1} ;
    sockaddr_in client_endpoint{} ;

    while (true) {

        socklen_t client_endpoint_length = static_cast<socklen_t>(sizeof(client_endpoint)) ;
        client_fd = ::accept(listening_fd, reinterpret_cast<sockaddr*>(&client_endpoint),
                            &client_endpoint_length) ;
        
        if (client_fd >= 0) { break ; }

        if (errno == EINTR) { continue ; }

        std::cerr << "accept failed: " << std::strerror(errno) << '\n' ;
        ::close(listening_fd) ;
        return 1 ;

    }

    std::cout << "client connected\n" ;
    int exit_status = 1 ;

    while (true) {

        /* receive request */

        sessmux::EncodedHeader encoded_header{} ;
        const sessmux::ReadResult read_result = sessmux::read_exact(client_fd,
                                                    std::span<std::byte>{encoded_header.data(),
                                                                        encoded_header.size()}) ;

        if (read_result.status == sessmux::ReadStatus::CleanEof) {

            std::cout << "client closed connection normally\n" ;
            exit_status = 0 ;
            break ;

        }

        if (read_result.status == sessmux::ReadStatus::SystemError || 
            read_result.status == sessmux::ReadStatus::UnexpectedEof) {
    
            std::cerr << "Failed to read header received " << read_result.bytes_read << " of "
                      << encoded_header.size() << " bytes\n" ;
            break ;
    
        }

        const sessmux::Header request_header = sessmux::decode_header(encoded_header) ;
        const sessmux::ProtocolError validation_error = sessmux::validate_header(request_header) ;

        if (validation_error != sessmux::ProtocolError::None) {
    
            std::cerr << "Protocol error\n" ;
            break ;
    
        }

        if (request_header.message_type != sessmux::MessageType::EchoRequest) {

            std::cerr << "Protocol error: expected EchoRequest\n" ;
            break ;

        }

        const std::size_t payload_length = static_cast<std::size_t>(request_header.payload_length) ;
        std::vector<std::byte> payload(payload_length) ;
        const sessmux::ReadResult payload_read_result = 
            sessmux::read_exact(client_fd, std::span<std::byte>{payload.data(), payload.size()}) ;

        if (payload_read_result.status == sessmux::ReadStatus::CleanEof ||
            payload_read_result.status == sessmux::ReadStatus::UnexpectedEof) {

            std::cerr << "Failed to read payload: received "
                      << payload_read_result.bytes_read << " of "
                      << payload.size() << " bytes\n" ;
            break ;

        }

        if (payload_read_result.status == sessmux::ReadStatus::SystemError) {
    
            std::cerr << "Failed to read payload\n" ;
            break ;
    
        }

        /* send response */

        const sessmux::Header response_header{
            .magic = sessmux::kMagic,
            .version = sessmux::kProtocolVersion,
            .message_type = sessmux::MessageType::EchoResponse,
            .request_id = request_header.request_id,
            .payload_length = static_cast<std::uint32_t>(payload.size()),
        } ;

        const sessmux::EncodedHeader encoded_response_header = 
            sessmux::encode_header(response_header) ;
        const sessmux::WriteResult header_send_result = sessmux::send_all(client_fd, 
                                            std::span<const std::byte>{
                                                encoded_response_header.data(),
                                                encoded_response_header.size()}) ;

        if (!header_send_result.success) {

            std::cerr << "Failed to send response header: wrote "
                      << header_send_result.bytes_written << " of "
                      << encoded_response_header.size() << " bytes\n" ;
            break ;

        }

        const sessmux::WriteResult payload_send_result =
            sessmux::send_all(client_fd, std::span<const std::byte>{
                                             payload.data(), payload.size()}) ;

        if (!payload_send_result.success) {

            std::cerr << "Failed to send response payload: wrote "
                      << payload_send_result.bytes_written << " of "
                      << payload.size() << " bytes\n" ;
            break ;

        }

        std::cout << "sent response request_id=" << response_header.request_id
                  << " payload_length=" << response_header.payload_length << '\n' ;

    }

    ::close(client_fd) ;
    ::close(listening_fd) ;

    return exit_status ;

}

