// #define ENABLE_DEBUGLOG

#include "../common/mmap.h"
#include "../common/print.h"
#include "../common/view.h"

#define IS_POPULATED(x, y) (data[(y)*ll + (x)] == '#')

int main(int argc, char** argv)
{
    mmap_file file = mmap_file_open_ro("input.txt");
    const int fileSize = (int)(file.size);

    const chartype* const data = file.data;

    int sl, ll;

    for (int i = 0; i < fileSize; ++i)
    {
        if (data[i] < 32)
        {
            sl = i;
            while (data[++i] < 32);
            ll = i;
            break;
        }
    }

    uint64_t result1 = 0, result2 = 0;

    for (int y = 0; y < sl - 1; ++y)
    {
        for (int x = 0; x < sl - 1; ++x)
        {
            if (!IS_POPULATED(x,y))
                continue;

            for (int l = 1; l < sl - y && l < sl - x; ++l)
            {
                if (IS_POPULATED(x+l, y) && IS_POPULATED(x,y+l) && IS_POPULATED(x+l,y+l))
                    ++result1;
            }

            if (x == 0)
                continue;
            for (int l = 2; l < sl - y; ++l)
            {
                DEBUGLOG("P2 checking (%d,%d) @ %d\n", x, y, l);
                const int xmin = MAX(1, l-x);
                const int xmax = MIN(l, sl-x);
                for (int dx = xmin; dx < xmax; ++dx)
                {
                    const int dy = l-dx;
                    DEBUGLOG("    dx=%d dy=%d: (%d,%d) (%d,%d) (%d,%d) (%d,%d)\n", dx, dy, x, y, x+dx, y+dy, x+dx-dy, y+l, x-dy, y+dx);
                    if (IS_POPULATED(x+dx, y+dy) && IS_POPULATED(x+dx-dy, y+l) && IS_POPULATED(x-dy, y+dx))
                        ++result2;
                }
            }
        }
    }

    result2 += result1;

    print_uint64(result1);
    print_uint64(result2);

    return 0;
}
