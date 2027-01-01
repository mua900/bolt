#ifndef LOG_HPP
#define LOG_HPP

#include <cstdarg>

namespace bolt
{

    #if defined(_MSC_VER)
        #include <sal.h>
        #define PRINTFLIKE(fmt_index, first_arg)
        #define PRINTFFORMAT _Printf_format_string_
    #elif defined(__GNUC__) || defined(__clang__)
        #define PRINTFLIKE(fmt_index, first_arg) __attribute__((format(printf, fmt_index, first_arg)))
        #define PRINTFFORMAT
    #else
        #define PRINTFLIKE(fmt_index, first_arg)
        #define PRINTFFORMAT
    #endif // _MSC_VER

    void log_info(PRINTFFORMAT const char* format, ...) PRINTFLIKE(1,2);
    void log_warning(PRINTFFORMAT const char* format, ...) PRINTFLIKE(1,2);
    void log_error(PRINTFFORMAT const char* format, ...) PRINTFLIKE(1,2);
    void log_debug(PRINTFFORMAT const char* format, ...) PRINTFLIKE(1,2);

} // namespace

#endif // LOG_HPP
