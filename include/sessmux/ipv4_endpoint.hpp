#pragma once

#include <cstdint>
#include <netinet/in.h>
#include <string>
#include <string_view>

namespace sessmux {

[[nodiscard]] bool parse_port(std::string_view text, std::uint16_t& port, std::string& error_msg) ;
[[nodiscard]] bool make_ipv4_endpoint(std::string_view text, std::uint16_t port, 
                                        sockaddr_in& endpoint, std::string& error_msg) ;

} // namespace sessmux
