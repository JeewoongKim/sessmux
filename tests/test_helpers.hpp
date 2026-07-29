#pragma once

#include <exception>
#include <iostream>
#include <string_view>

namespace test {

inline int failure_count = 0 ;

inline void
report_failure (std::string_view expression, std::string_view file, int line) {

    ++failure_count ;
    std::cerr << file << ':' << line << ": CHECK failed: " << expression << '\n' ;

}

template <typename TestFunction>
void
run (std::string_view name, TestFunction test_function) {

    const int failures_before = failure_count ;

    try {

        test_function() ;

    } catch (const std::exception& e) {

        ++failure_count ;
        std::cerr << "[EXCEPTION] " << name << ": " << e.what() << '\n' ;

    } catch (...) {

        ++failure_count ;
        std::cerr << "[EXCEPTION] " << name << ": unknown exception\n" ;

    }

    if (failure_count == failures_before) { std::cout << "[PASS] " << name << '\n' ; }
    else { std::cout << "[FAIL] " << name << '\n' ; }

}

inline int
finish () {

    if (failure_count == 0) {

        std::cout << "All tests passed\n" ;
        return 0 ;

    }

    std::cerr << failure_count << " check(s) failed\n" ;
    return 1 ;

}

} // namespace test

#define CHECK(expression)                                                   \
    do {                                                                    \
        if (!(expression)) {                                                \
            ::test::report_failure(#expression, __FILE__, __LINE__) ;       \
            return ;                                                        \
        }                                                                   \
    } while (false)
