#include "sessmux/protocol.hpp"

#include <stdexcept>

namespace sessmux {

EncodedHeader
encode_header (const Header& header) {

    throw std::logic_error{"encode_header() is not implemented"} ;

}

Header
decode_header (const EncodedHeader& encoded) {

    throw std::logic_error{"decode_header() is not implemented"} ;

}

ProtocolError
validate_header (const Header& header) {

    throw std::logic_error{"validate_header() is not implemented"} ;

}

} // namespace sessmux
