#include "../common/mmap.h"
#include "../common/print.h"
#include "../common/view.h"
#include "../common/intparse.h"

static uint16_t counts[1000] = {0, UINT16_MAX};

int main(int argc, char** argv)
{
    mmap_file file = mmap_file_open_ro("input.txt");
    const int fileSize = (int)(file.size);
    DEBUGLOG("file size = %d\n", fileSize);

    // part 1
    const chartype* data = file.data;
    int idx = 0;
    while (true)
    {
        uint32_t num = (data[idx] - '0') * 100 + (data[idx+1] - '0') * 10 + (data[idx+2] - '0');
        ++counts[num];
        idx += 3;
        do
        {
            if (++idx >= fileSize)
                goto done;
        } while (!isdigit(data[idx]));
    }
done:

    uint32_t max1 = 0, max2 = 0, max3 = 0;
    uint32_t min1 = 1, min2 = 1, min3 = 1;
    for (uint32_t i = 100; i < 1000; ++i)
    {
        if (!counts[i])
            continue;

        if (counts[i] >= counts[max3])
        {
            if (counts[i] >= counts[max1])
            {
                max3 = max2;
                max2 = max1;
                max1 = i;
            }
            else if (counts[i] >= counts[max2])
            {
                max3 = max2;
                max2 = i;
            }
            else
            {
                max3 = i;
            }
        }

        if (counts[i] <= counts[min3])
        {
            if (counts[i] <= counts[min1])
            {
                min3 = min2;
                min2 = min1;
                min1 = i;
            }
            else if (counts[i] <= counts[min2])
            {
                min3 = min2;
                min2 = i;
            }
            else
            {
                min3 = i;
            }
        }
    }

    DEBUGLOG("max1 = %u, max2 = %u, max3 = %u\n", max1, max2, max3);
    print_uint64(max1 * max2 * max3);
    DEBUGLOG("min1 = %u, min2 = %u, min3 = %u\n", min1, min2, min3);
    print_uint64(min1 * min2 * min3);

    return 0;
}
