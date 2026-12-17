#ifndef SERIALIZE_HPP
#define SERIALIZE_HPP

#include "util/hash_table.hpp"
#include "util/value.hpp"

namespace bolt
{

    // generic serialization for relatively simple state
    // when this is enough instead of using a custom format for the task

    // and to provide something to start copy pasting from when you want a custom format

    struct SerializeState
    {
        HashTable<Value> values;

        SerializeState() {}
        SerializeState(int size)
            :
            values(size)
        {}
    };

    // ini style text files
    bool serialize_text(const char* outputName, SerializeState& state);
    bool readback_text(const char* fileName, SerializeState* state);
    bool readback_text_mem(const char* data, size_t size, SerializeState* state);

    // @todo binary
    // we need to serialize not only the data but the format of the data as well and this isn't urgent enongh to stop and think about how to do efficiently
}

#endif // SERIALIZE_HPP
