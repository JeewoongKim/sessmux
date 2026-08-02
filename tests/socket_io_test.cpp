#include "sessmux/socket_io.hpp"
#include "test_helpers.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>

#include <sys/socket.h>
#include <unistd.h>

namespace {

class SocketPair {

public:
    SocketPair () {

        const int result = ::socketpair(AF_UNIX, SOCK_STREAM, 0, file_descriptors_) ;

        if (result < 0) { throw std::runtime_error {"socketpair() failed"} ; }

    }

    ~SocketPair () {

        close_first() ;
        close_second() ;

    }

    SocketPair (const SocketPair&) = delete ;
    SocketPair& operator=(const SocketPair&) = delete ;

    int first () const { return file_descriptors_[0] ; }
    int second () const { return file_descriptors_[1] ; }
    
    void
    close_first () {

        if (file_descriptors_[0] >= 0) {

            ::close(file_descriptors_[0]) ;
            file_descriptors_[0] = -1 ;

        }

    }

    void
    close_second () {

        if (file_descriptors_[1] >= 0) {

            ::close(file_descriptors_[1]) ;
            file_descriptors_[1] = -1 ;

        }

    }

private:
    int file_descriptors_[2] {-1, -1} ;
} ;

void
test_send_all_and_read_exact_transfer_bytes () {

    SocketPair sockets ;
    const std::array<std::byte, 8> sent {
        std::byte{0x01},
        std::byte{0x02},
        std::byte{0x03},
        std::byte{0x04},
        std::byte{0xA0},
        std::byte{0xB0},
        std::byte{0xC0},
        std::byte{0xD0},
    } ;

    const sessmux::WriteResult write_result = sessmux::send_all(sockets.first(),
                                                    std::span<const std::byte> {
                                                        sent.data(), sent.size()}) ;

    CHECK(write_result.success) ;
    CHECK(write_result.bytes_written == sent.size()) ;
    CHECK(write_result.error_message.empty()) ;

    std::array<std::byte, 8> received{} ;
    const sessmux::ReadResult read_result = sessmux::read_exact(sockets.second(),
                                                std::span<std::byte>{
                                                    received.data(), received.size()}) ;

    CHECK(read_result.status == sessmux::ReadStatus::Success) ;
    CHECK(read_result.bytes_read == received.size()) ;
    CHECK(read_result.error_message.empty()) ;
    CHECK(received == sent) ;

}

void
test_read_exact_reports_clean_eof () {

    SocketPair sockets ;
    sockets.close_first() ;
    std::array<std::byte, 16> buffer{} ;
    const sessmux::ReadResult result = sessmux::read_exact(sockets.second(),
                                            std::span<std::byte>{
                                                buffer.data(), buffer.size()}) ;

    CHECK(result.status == sessmux::ReadStatus::CleanEof) ;
    CHECK(result.bytes_read == 0U) ;

}

void
test_read_exact_reports_unexpected_eof () {

    SocketPair sockets ;
    const std::array<std::byte, 3> partial_data {
        std::byte{0x11},
        std::byte{0x22},
        std::byte{0x33},
    } ;
    const sessmux::WriteResult write_result = sessmux::send_all(sockets.first(),
                                                    std::span<const std::byte>{
                                                        partial_data.data(), partial_data.size()}) ;

    CHECK(write_result.success) ;
    CHECK(::shutdown(sockets.first(), SHUT_WR) == 0) ;

    std::array<std::byte, 8> receive_buffer{} ;
    const sessmux::ReadResult read_result = sessmux::read_exact(sockets.second(),
                                                std::span<std::byte>{
                                                    receive_buffer.data(), receive_buffer.size()}) ;

    CHECK(read_result.status == sessmux::ReadStatus::UnexpectedEof) ;
    CHECK(read_result.bytes_read == partial_data.size()) ;
    CHECK(std::equal(partial_data.begin(), partial_data.end(), receive_buffer.begin())) ;

}

void
test_read_exact_empty_buffer_succeeds () {

    SocketPair sockets ;
    std::array<std::byte, 0> buffer{} ;
    const sessmux::ReadResult result = sessmux::read_exact(sockets.first(),
                                            std::span<std::byte>{
                                                buffer.data(), buffer.size()}) ;

    CHECK(result.status == sessmux::ReadStatus::Success) ;
    CHECK(result.bytes_read == 0U) ;

}

void
test_send_all_empty_buffer_succeeds () {

    SocketPair sockets ;
    const std::array<std::byte, 0> buffer{} ;
    const sessmux::WriteResult result = sessmux::send_all(sockets.first(),
                                            std::span<const std::byte>{
                                                buffer.data(), buffer.size()}) ;

    CHECK(result.success) ;
    CHECK(result.bytes_written == 0U) ;

}

void
test_read_exact_invalid_fd_reports_system_error () {

    std::array<std::byte, 4> buffer{} ;
    const sessmux::ReadResult result = sessmux::read_exact(-1, std::span<std::byte>{
                                                                buffer.data(), buffer.size()}) ;

    CHECK(result.status == sessmux::ReadStatus::SystemError) ;
    CHECK(result.bytes_read == 0U) ;
    CHECK(!result.error_message.empty()) ;

}

void
test_send_all_invalid_fd_reports_failure () {

    const std::array<std::byte, 4> buffer{
        std::byte{0x01},
        std::byte{0x02},
        std::byte{0x03},
        std::byte{0x04},
    } ;
    const sessmux::WriteResult result = sessmux::send_all(-1, std::span<const std::byte> {
                                                                buffer.data(), buffer.size()}) ;

    CHECK(!result.success) ;
    CHECK(result.bytes_written == 0U) ;
    CHECK(!result.error_message.empty()) ;

}

void
test_send_all_to_closed_peer_reports_failure () {

    SocketPair sockets ;
    sockets.close_second() ;
    const std::array<std::byte, 4> buffer{
        std::byte{0x10},
        std::byte{0x20},
        std::byte{0x30},
        std::byte{0x40},
    } ;
    const sessmux::WriteResult result = sessmux::send_all(sockets.first(),
                                                std::span<const std::byte>{
                                                    buffer.data(), buffer.size()}) ;

    CHECK(!result.success) ;
    CHECK(result.bytes_written == 0U) ;
    CHECK(!result.error_message.empty()) ;

}

} // namespace

int
main () {

    test::run("send_all and read_exact transfer bytes",
              test_send_all_and_read_exact_transfer_bytes) ;

    test::run("read_exact reports CleanEof", test_read_exact_reports_clean_eof) ;
    test::run("read_exact reports UnexpectedEof", test_read_exact_reports_unexpected_eof) ;
    test::run("read_exact accepts empty buffer", test_read_exact_empty_buffer_succeeds) ;
    test::run("send_all accepts empty buffer", test_send_all_empty_buffer_succeeds) ;
    test::run("send_all invalid fd reports failure", test_send_all_invalid_fd_reports_failure) ;

    test::run("read_exact invalid fd reports SystemError",
              test_read_exact_invalid_fd_reports_system_error) ;

    test::run("send_all to closed peer reports failure",
              test_send_all_to_closed_peer_reports_failure) ;

    return test::finish() ;

}
