#include "sessmux/ipv4_endpoint.hpp"
#include "test_helpers.hpp"

#include <arpa/inet.h>
#include <cstdint>
#include <string>

namespace {

void
expect_valid_port (const std::string& text, std::uint16_t expected) {

    std::uint16_t port{} ;
    std::string error_message ;
    const bool success = sessmux::parse_port(text, port, error_message) ;

    CHECK(success) ;
    CHECK(port == expected) ;
    CHECK(error_message.empty()) ;

}

void
expect_invalid_port (const std::string& text) {

    std::uint16_t port{1234U} ;
    std::string error_message ;
    const bool success = sessmux::parse_port(text, port, error_message) ;

    CHECK(!success) ;
    CHECK(!error_message.empty()) ;

}

void
test_parse_port_accepts_minimum () {

    expect_valid_port("1", 1U) ;

}

void
test_parse_port_accepts_normal_value () {

    expect_valid_port("9000", 9000U) ;

}

void
test_parse_port_accepts_maximum () {

    expect_valid_port("65535", 65535U) ;

}

void
test_parse_port_rejects_empty_text () {

    expect_invalid_port("") ;

}

void
test_parse_port_rejects_zero () {

    expect_invalid_port("0") ;

}

void
test_parse_port_rejects_above_maximum () {

    expect_invalid_port("65536") ;

}

void
test_parse_port_rejects_negative () {

    expect_invalid_port("-1") ;

}

void
test_parse_port_rejects_letters () {

    expect_invalid_port("abc") ;

}

void
test_parse_port_rejects_mixed_text () {

    expect_invalid_port("9000abc") ;

}

void
test_make_endpoint_accepts_loopback () {

    sockaddr_in endpoint{} ;
    std::string error_message ;
    const bool success = sessmux::make_ipv4_endpoint("127.0.0.1", 9000U, endpoint, error_message) ;

    CHECK(success) ;
    CHECK(error_message.empty()) ;
    CHECK(endpoint.sin_family == AF_INET) ;
    CHECK(ntohs(endpoint.sin_port) == 9000U) ;
    CHECK(ntohl(endpoint.sin_addr.s_addr) == 0x7F000001U) ;

}

void
test_make_endpoint_accepts_any_address () {

    sockaddr_in endpoint{} ;
    std::string error_message ;
    const bool success = sessmux::make_ipv4_endpoint("0.0.0.0", 8080U, endpoint, error_message) ;

    CHECK(success) ;
    CHECK(endpoint.sin_family == AF_INET) ;
    CHECK(ntohs(endpoint.sin_port) == 8080U) ;
    CHECK(ntohl(endpoint.sin_addr.s_addr) == 0x0U) ;

}

void
test_make_endpoint_rejects_out_of_range_octet () {

    sockaddr_in endpoint{} ;
    std::string error_message ;
    const bool success = sessmux::make_ipv4_endpoint("999.1.1.1", 9000U, endpoint, error_message) ;

    CHECK(!success) ;
    CHECK(!error_message.empty()) ;

}

void
test_make_endpoint_rejects_incomplete_address () {

    sockaddr_in endpoint{} ;
    std::string error_message ;
    const bool success = sessmux::make_ipv4_endpoint("127.0.0", 9000U, endpoint, error_message) ;

    CHECK(!success) ;
    CHECK(!error_message.empty()) ;

}

void
test_make_endpoint_rejects_hostname() {

    sockaddr_in endpoint{} ;
    std::string error_message ;
    const bool success = sessmux::make_ipv4_endpoint("localhost", 9000U, endpoint, error_message) ;

    CHECK(!success) ;
    CHECK(!error_message.empty()) ;

}

} // namespace

int
main () {

    test::run("parse port accepts minimum", test_parse_port_accepts_minimum) ;
    test::run("parse port accepts normal value", test_parse_port_accepts_normal_value) ;
    test::run("parse port accepts maximum", test_parse_port_accepts_maximum) ;
    test::run("parse port rejects empty text", test_parse_port_rejects_empty_text) ;
    test::run("parse port rejects zero", test_parse_port_rejects_zero) ;
    test::run("parse port rejects above maximum", test_parse_port_rejects_above_maximum) ;
    test::run("parse port rejects negative", test_parse_port_rejects_negative) ;
    test::run("parse port rejects letters", test_parse_port_rejects_letters) ;
    test::run("parse port rejects mixed text", test_parse_port_rejects_mixed_text) ;
    test::run("make endpoint accepts loopback", test_make_endpoint_accepts_loopback) ;
    test::run("make endpoint accepts any address", test_make_endpoint_accepts_any_address) ;
    test::run("make endpoint rejects hostname", test_make_endpoint_rejects_hostname) ;
    test::run("make endpoint rejects invalid octet", 
              test_make_endpoint_rejects_out_of_range_octet) ;
    test::run("make endpoint rejects incomplete address",
              test_make_endpoint_rejects_incomplete_address) ;

    return test::finish() ;

}
