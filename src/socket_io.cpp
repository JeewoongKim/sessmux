#include "sessmux/socket_io.hpp"

#include <cerrno>
#include <cstring>
#include <string>
#include <sys/socket.h>

namespace sessmux {

WriteResult
send_all (int socket_fd, std::span<const std::byte> data) {
    
    WriteResult result{} ;
    std::size_t total_bytes_written{0U} ;

    while (total_bytes_written < data.size()) {

        const ssize_t send_result = ::send(socket_fd, data.data() + total_bytes_written, 
                                            data.size() - total_bytes_written, MSG_NOSIGNAL) ;

        if (send_result > 0) {

            total_bytes_written += static_cast<std::size_t>(send_result) ;
            continue ;

        }

        if (send_result < 0 && errno == EINTR) { continue ; }

        result.bytes_written = total_bytes_written ;

        if (send_result == 0) {

            result.error_message = "send returned 0 before all bytes were written" ;

        } else {

            result.error_message = "send failed " + std::string{std::strerror(errno)} ;

        }

        return result ;

    }

    result.success = true ;
    result.bytes_written = total_bytes_written ;
    return result ;

}

ReadResult
read_exact (int socket_fd, std::span<std::byte> buffer) {

    ReadResult result{} ;
    std::size_t total_bytes_read{0U} ;

    while (total_bytes_read < buffer.size()) {

        const ssize_t read_result = recv(socket_fd, buffer.data() + total_bytes_read,
                                            buffer.size() - total_bytes_read, 0) ;

        if (read_result > 0) {

            total_bytes_read += static_cast<std::size_t>(read_result) ;
            continue ;

        }

        if (read_result == 0) {
            
            if (total_bytes_read == 0U) {

                result.status = ReadStatus::CleanEof ;

            } else {

                result.status = ReadStatus::UnexpectedEof ;
                result.error_message = "peer closed the connection after " +
                                        std::to_string(total_bytes_read) + " of " +
                                        std::to_string(buffer.size()) + " bytes were read" ;

            }

            result.bytes_read = total_bytes_read ;
            return result ;

        }

        if (errno == EINTR) { continue ; }

        result.status = ReadStatus::SystemError ;
        result.bytes_read = total_bytes_read ;
        result.error_message = "recv failed: " + std::string{std::strerror(errno)} ;
        return result ;

    }

    result.status = ReadStatus::Success ;
    result.bytes_read = total_bytes_read ;
    return result ;

}

} // namespace sessmux
