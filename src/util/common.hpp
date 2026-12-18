#ifndef COMMON_HPP
#define COMMON_HPP

// C
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cstddef>

#ifdef _MSC_VER
#include <intrin.h>
#endif

// C++
#include <utility>

#define BIT(x) ((uint64_t)1 << (x))
#define BOOL_STRING(b) ((b) ? ("true") : ("false"))

typedef int8_t s8;
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

constexpr s16 MAX_SIGNED_16_BIT = s16(0x7FFF);
constexpr s32 MAX_SIGNED_32_BIT = s32(0x7FFFFFFF);
constexpr s64 MAX_SIGNED_64_BIT = s64(0x7FFFFFFFFFFFFFFF);

constexpr u16 MAX_UNSIGNED_16_BIT = s16(0xFFFF);
constexpr u32 MAX_UNSIGNED_32_BIT = s32(0xFFFFFFFF);
constexpr u64 MAX_UNSIGNED_64_BIT = s64(0xFFFFFFFFFFFFFFFF);

constexpr int MAX_INTEGER = int(-1) ^ (1 << (sizeof(int) * 8 - 1));

namespace bolt
{

    u64 pop_count(u64 x);

    #ifdef _MSC_VER

    #define NORETURN __declspec(noreturn)

    static inline unsigned int msvc_trailing_zeros(u64 x)
    {
        unsigned long pos = 0;
        unsigned char is_zero = _BitScanForward64(&pos, x);
        // @note no checking for zero here since we assume non-zero input.
        return pos;
    }

    static inline unsigned int msvc_leading_zeros(u64 x)
    {
        unsigned long pos = 0;
        unsigned char is_zero = _BitScanReverse64(&pos, x);
        // @note no checking for zero here since we assume non-zero input.
        return 63 - pos;
    }

    #define POP_COUNT(x)      pop_count(x)
    #define LEADING_ZEROS(x)  msvc_leading_zeros(x)
    #define TRAILING_ZEROS(x) msvc_trailing_zeros(x)

    #else // _MSC_VER

    #define NORETURN __attribute__((noreturn))

    #define POP_COUNT(x)      __builtin_popcountll(x)
    #define LEADING_ZEROS(x)  __builtin_clzll(x)
    #define TRAILING_ZEROS(x) __builtin_ctzll(x)

    #endif

    #define OFFSETOF(type, field) ((size_t)&(((type*)0)->field))

    #ifdef DEBUG
        #define ASSERT_DEBUG(x) ASSERT(x)
    #else
        #define ASSERT_DEBUG(x)
    #endif

    #define ASSERT(x)   do {    \
            if (!(x)) {             \
                fprintf(stderr, "-----*****----- Assertion failed at %s:%d   %s\n", __FILE__, __LINE__, #x); \
                exit(1);    \
            }               \
        } while(0)

    NORETURN
    void panic(char const* const msg);

    #define NOT_IMPLEMENTED(x) panic(x " not implemented");

    int pop_lsb(u64* x);
    int pop_msb(u64* x);

    int lsb_index(u64 x);
    int msb_index(u64 x);

    struct BinaryData {
    	u8* data = nullptr;
    	size_t size = 0;

        BinaryData() = default;
        BinaryData(const BinaryData& other) = delete;
        void operator=(const BinaryData& other) = delete;
        BinaryData(BinaryData&& o) noexcept : data(o.data), size(o.size) { o.data = nullptr; o.size = 0; }

        ~BinaryData() {
            if (data) {
                free(data);

                data = nullptr;
                size = 0;
            }
        }

    	void release() {
    		if (data) {
    			free(data);
    			data = nullptr;
    		}
    	}
    };

    struct Find_Result {
    	int index = 0;
    	bool found = false;

        Find_Result(int index, bool found) : index(index), found(found) {}
        Find_Result() {}
    };

    #define ARRAY_SIZE(x) (sizeof(x)/sizeof(x[0]))

    #define MIN(x,y) (((x) > (y)) ? (y) : (x))
    #define MAX(x,y) (((x) > (y)) ? (x) : (y))

    #ifdef _WIN32
        static const char* PathSeparator = "\\";
        static const char* NewLine = "\r\n";
    #else
        static const char* PathSeparator = "/";
        static const char* NewLine = "\n";
    #endif

} // namespace

#endif // COMMON_HPP
