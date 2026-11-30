#ifndef IO_UTIL_HPP
#define IO_UTIL_HPP

#include "string_util.hpp"

namespace bolt
{
	bool load_file(const char *filepath, BinaryData *data);
	bool load_file_text(const char *filepath, String_Builder *builder);

	bool save_to_file(const char *out, String_Builder *builder);
}  // namespace

#endif // IO_UTIL_HPP
