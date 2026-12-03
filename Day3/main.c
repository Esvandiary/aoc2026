// #define ENABLE_DEBUGLOG

#include "../common/mmap.h"
#include "../common/print.h"
#include "../common/view.h"

#include <stdalign.h>
#include <threads.h>

#define IS_POPULATED(x, y) (data[(y)*ll + (x)] == '#')


typedef struct thinfo
{
    _Alignas(64) const chartype* data;
    int sl;
    int ll;
    int starty;
    int endy;
    uint64_t result1;
    uint64_t result2;
} thinfo;

static int thrun(thinfo* info)
{
    const chartype* const data = info->data;
    const int sl = info->sl;
    const int ll = info->ll;
    const int y0 = info->starty;
    const int yn = info->endy;
    uint64_t result1 = 0, result2 = 0;

    for (int y = y0; y < yn; ++y)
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

    info->result1 = result1;
    info->result2 = result2;
    return 0;
}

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

#define NUM_THREADS 8
    thrd_t threads[NUM_THREADS];
    thinfo infos[NUM_THREADS];

    int slice_size = (sl / NUM_THREADS);
    for (int i = 0; i < NUM_THREADS; ++i)
    {
        const int yend = (i == NUM_THREADS-1) ? sl - 1 : (i+1)*slice_size;
        infos[i] = (thinfo){data, sl, ll, i*slice_size, yend, 0, 0};
    }

    for (int i = 0; i < NUM_THREADS; ++i)
        thrd_create(threads + i, (thrd_start_t)thrun, infos + i);

    for (int i = 0; i < NUM_THREADS; ++i)
    {
        thrd_join(threads[i], NULL);
        result1 += infos[i].result1;
        result2 += infos[i].result2;
    }

    print_uint64(result1);
    print_uint64(result2);

    return 0;
}
