#include "io_util.hpp"
#include <SDL3/SDL_iostream.h>

namespace bolt
{

	bool load_file(const char* filepath, BinaryData *data)
	{
		if (!filepath || !data) return false;
		data->release();

		size_t size = 0;
		u8 *read = (u8*) SDL_LoadFile(filepath, &size);
		if (!read) return false;

		data->data = read;
		data->size = size;

		return true;
	}

	bool load_file_text(const char* filepath, String_Builder *builder)
	{
		if (!filepath || !builder) return false;
		builder->free_buffer();

		size_t size = 0;
		char *data = (char*) SDL_LoadFile(filepath, &size);
		if (!data) return false;

		builder->buffer = data;
		builder->buffer_capacity = size;
		builder->cursor = size;

		return true;
	}

	bool save_to_file(const char* out, String_Builder *builder)
	{
		return SDL_SaveFile(out, builder->buffer, builder->cursor);
	}

}  // namespace
