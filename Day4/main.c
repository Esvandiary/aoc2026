// #define ENABLE_DEBUGLOG

#include "../common/mmap.h"
#include "../common/print.h"
#include "../common/view.h"

#include <stdatomic.h>
#include <threads.h>

#define NUM_THREADS 8

typedef struct thinfo
{
    _Alignas(64) const chartype* data;
    int p1startidx;
    int p1endidx;
    int p2offset;
    int p2size;
    atomic_ulong result1;
    atomic_ulong result2;
    atomic_int* found;
} thinfo;

static int thrunp1(thinfo* info)
{
    const chartype* const data = info->data;
    int idx = info->p1startidx;
    const int endidx = info->p1endidx;
    uint64_t result1 = 0;
    while (idx < endidx)
    {
        int lidx;
        chartype uletter = 0;

        for (lidx = idx; lidx < endidx; ++lidx)
        {
            const chartype c = data[lidx];
            switch (c)
            {
                case '\r':
                case '\n':
                    goto doneline;
                case '?':
                    break;
                default:
                    if (uletter == 0)
                        uletter = c;
                    else if (uletter != c)
                        uletter = 1;
                    break;
            }
        }
    doneline:
        // line is [idx:lidx]
        const int ll = lidx - idx;

        // DEBUGLOG("%.*s\n", ll, data + idx);

        if (uletter != 1)
        {
            // DEBUGLOG("    --> uletter = %c\n", uletter ? uletter : '?');
            result1 += 1;
        }
        else
        {
            for (int sqlen = 2; sqlen <= ll; ++sqlen)
            {
                // DEBUGLOG("    # checking sqlen %d against ll %d\n", sqlen, ll);
                chartype lipop[10] = {0};
                for (int i = 0; i < ll; ++i)
                {
                    const chartype c = data[idx + i];
                    if (c == '?')
                        continue;
                    // DEBUGLOG("    # checking char %c, lipop[%d] = %c\n", c, i % sqlen, lipop[i % sqlen] ? lipop[i % sqlen] : '?');
                    if (lipop[i % sqlen] != 0 && lipop[i % sqlen] != c)
                        goto nextsqlen;
                    lipop[i % sqlen] = c;
                }

#if 0 && defined(ENABLE_DEBUGLOG)
                DEBUGLOG("    --> sqlen %d: ", sqlen);
                for (int i = 0; i < sqlen; ++i)
                    DEBUGLOG("%c", lipop[i] ? lipop[i] : '?');
                DEBUGLOG("\n");
#endif

                result1 += sqlen;
                goto nextline;

            nextsqlen:
                (void)0;
            }

            // DEBUGLOG("FAIL: no sqlen for %.*s\n", ll, data + idx);
        }

    nextline:
        while (lidx < endidx && !(data[lidx] & 32))
            ++lidx;
        idx = lidx;
    }

    info->result1 = result1;
    return 0;
}

#define MAXP2 2048
static int thrunp2(thinfo* info)
{
    const chartype* const data = info->data;
    const int offset = info->p2offset;
    const int ll = info->p2size;
    const int maxsqlen = MIN(ll, MAXP2);

    for (int sqlen = 2 + offset; *info->found == -1 && sqlen <= maxsqlen; sqlen += NUM_THREADS)
    {
        DEBUGLOG("    # checking sqlen %d against ll %d\n", sqlen, ll);
        chartype lipop[MAXP2] = {0};
        int i, chi;
        for (i = 0, chi = 0; chi < ll; ++chi)
        {
            const chartype c = data[chi];
            switch (c)
            {
                case '\r': case '\n':
                    continue;
                case '?':
                    ++i; continue;
            }
            // DEBUGLOG("    # checking char %c, lipop[%d] = %c\n", c, i % sqlen, lipop[i % sqlen] ? lipop[i % sqlen] : '?');
            if (lipop[i % sqlen] != 0 && lipop[i % sqlen] != c)
                goto nextsqlen;
            lipop[i % sqlen] = c;
            ++i;
        }

#if defined(ENABLE_DEBUGLOG)
        DEBUGLOG("    --> sqlen %d: ", sqlen);
        for (int i = 0; i < sqlen; ++i)
            DEBUGLOG("%c", lipop[i] ? lipop[i] : '?');
        DEBUGLOG("\n");
#endif

        info->result2 = sqlen;
        *info->found = offset;
        return 0;

    nextsqlen:
        DEBUGLOG("    x bailing after %d iters\n", i);
        (void)0;
    }

    return 1;
}

static int thrun(thinfo* info)
{
    thrunp1(info);
    thrunp2(info);
}

int main(int argc, char** argv)
{
    mmap_file file = mmap_file_open_ro("input.txt");
    const int fileSize = (int)(file.size);

    const chartype* const data = file.data;
    int idx = 0;

    uint64_t result1 = 0, result2 = 0;

    thrd_t threads[NUM_THREADS];
    thinfo infos[NUM_THREADS];

    int lastidx = 0;
    atomic_int found = -1;
    for (int i = 0; i < NUM_THREADS; ++i)
    {
        int cut;
        if (i == NUM_THREADS-1)
        {
            cut = fileSize;
        }
        else
        {
            cut = i * fileSize / NUM_THREADS;
            while (data[cut] & 32)
                ++cut;
            while (!(data[cut] & 32))
                ++cut;
        }

        infos[i] = (thinfo){data, lastidx, cut, i, fileSize, 0, 0, &found};
        lastidx = cut;
    }

    for (int i = 0; i < NUM_THREADS; ++i)
        thrd_create(threads + i, (thrd_start_t)thrun, infos + i);

    while (found == -1);
    result2 = infos[found].result2;

    for (int i = 0; i < NUM_THREADS; ++i)
    {
        while (!infos[i].result1);
        result1 += infos[i].result1;
    }

    print_uint64(result1);
    print_uint64(result2);

    return 0;
}
