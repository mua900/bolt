#include <util/array.hpp>
#include <util/log.hpp>

int main()
{
    bolt::FreeArray<int> free_arr = {};

    for (int i = 0; i < 8; i++)
    {
        free_arr.add(i);
    }

    int indices[] = {
        4,6,3,1
    };

    for (int i = 0; i < ARRAY_SIZE(indices); i++)
    {
        free_arr.remove(indices[i]);

        int v [4];
        int nv = 0;
        int f = free_arr.free_slot;
        if (free_arr.is_free_slot_valid())
        {
            while (f != -1)
            {
                v[nv] = f;
                nv += 1;
                f = free_arr.next_slot(f);
            }
        }

        ASSERT(nv != 0);
        switch (nv)
        {
            case 1: bolt::log_info("%d", v[0]); break;
            case 2: bolt::log_info("%d %d", v[0], v[1]); break;
            case 3: bolt::log_info("%d %d %d", v[0], v[1], v[2]); break;
            case 4: bolt::log_info("%d %d %d %d", v[0], v[1], v[2], v[3]); break;
        }
    }

    for (int i = 8; i < 16; i++)
    {
        free_arr.add(i);
    }

    for (auto i : free_arr)
    {
        bolt::log_info("%X", i);
    }

    bolt::log_info("%s", BOOL_STRING(free_arr.is_healthy()));

    return 0;
}

// 0 1 2 3 4 5 6 7
// 0   2     5   7
// 0 8 2 9 A 5 B 7 C D E F
