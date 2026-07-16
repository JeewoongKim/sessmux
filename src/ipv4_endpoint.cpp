#include "sessmux/ipv4_endpoint.hpp"

#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <string>

namespace sessmux {

bool
parse_port (std::string_view text, std::uint16_t& port, std::string& error_message) {

    if (text.empty()) {

        error_message = "port must not be empty" ;
        return false ;

    }

    std::uint32_t value = 0U ;
    for (const char c : text) {

        if (c < '0' || c > '9') {

            error_message = "invalid port '" + std::string{text} + "': expected decimal digits" ;
            return false ;

        }

        const std::uint32_t digit = static_cast<std::uint32_t>(c - '0') ;
        value = value * 10U + digit ;

        if (value > 65535U) {

            error_message = "invalid port '" + std::string{text}
                            + "': expected a value in range 1..65535" ;
            return false ;

        }

    }

    if (value == 0U) {

        error_message = "invalid port '0': expected a value in range 1..65535" ;
        return false ;

    }

    port = static_cast<std::uint16_t>(value) ;
    error_message.clear() ;

    return true ;

}

bool
make_ipv4_endpoint (std::string_view text, std::uint16_t port,
                    sockaddr_in& endpoint, std::string& error_message) {

    sockaddr_in parsed{} ;

    parsed.sin_family = AF_INET ;
    parsed.sin_port = htons(port) ;

    const std::string address{text} ;
    const int conversion_result = ::inet_pton(AF_INET, address.c_str(), &parsed.sin_addr) ;

    if (conversion_result == 0) {

        error_message = "invalid IPv4 address '" + address + "': numeric IPv4 address required" ;
        return false ;

    }

    if (conversion_result == -1) {

        error_message = "inet_pton failed: " + std::string{std::strerror(errno)} ;
        return false ;

    }

    endpoint = parsed ;
    error_message.clear() ;
    return true ;

}

} // namespace sessmux
