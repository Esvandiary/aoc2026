#include "../common/mmap.h"
#include "../common/print.h"
#include "../common/view.h"

// roygbv
// 012345

int main(int argc, char** argv)
{
    mmap_file file = mmap_file_open_ro("input.txt");
    const int fileSize = (int)(file.size);

    chartype* const data = file.data;
    int idx = 0;

    uint8_t next[27] = {
        0, 0, 4, 0, 0, 0, 0, 3, // . - g
        0, 0, 0, 0, 0, 0, 0, 1, // h - o
        0, 0, 0, 0, 0, 0, 5, 0, // p - w
        0, 2, 0,                // x - z
    };

    int pos = 0;

    uint64_t result1 = 0;
    while (idx < fileSize && (data[idx] & 64))
    {
        uint8_t c = next[data[idx] & 0x1F];
        int newpos = (c > pos) ? c : c + 6;
        // int newpos = next[pos][data[idx] & 0x1F];
        result1 += newpos - pos;
        pos = newpos % 6;
        ++idx;
    }

    print_uint64(result1);

    uint64_t result2 = (idx * 6) - 5;

    print_uint64(result2);

    return 0;
}
