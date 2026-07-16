#pragma once

#include <cstddef>
#include <span>
#include <string>

namespace sessmux {

enum class ReadStatus {

    Success,
    CleanEof,
    UnexpectedEof,
    SystemError,

} ;

struct ReadResult {

    ReadStatus status{ReadStatus::SystemError} ;
    std::size_t bytes_read{0U} ;
    std::string error_message ;

} ;

struct WriteResult {

    bool success{false} ;
    std::size_t bytes_written{0U} ;
    std::string error_message ;

} ;

[[nodiscard]] WriteResult send_all(int socket_fd, std::span<const std::byte> data) ;
[[nodiscard]] ReadResult read_exact(int socket_fd, std::span<std::byte> buffer) ;

} // namespace sessmux
