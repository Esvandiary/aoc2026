// #define ENABLE_DEBUGLOG

#include "../common/mmap.h"
#include "../common/print.h"
#include "../common/view.h"
#include "../common/intparse.h"

typedef struct connlist
{
    int conn[4];
    int n;
} connlist;

int main(int argc, char** argv)
{
    mmap_file file = mmap_file_open_ro("input.txt");
    const int fileSize = (int)(file.size);

    connlist connections[2048] = {0};

    const chartype* const data = file.data;
    int idx = 0;

    while (idx < fileSize)
    {
        int n1 = 0;
        int n2[8] = {0};
        int nn2 = 0;

        PARSEINT(n1, data, idx);
        ++idx; // '-'
        do
        {
            PARSEINT(n2[nn2], data, idx);
            ++nn2;
        } while (idx < fileSize && data[idx++] == ',');
        
        for (int n = 0; n < nn2; ++n)
        {
            for (int i = 0; i <= connections[n1].n; ++i)
            {
                if (!connections[n1].conn[i])
                {
                    // DEBUGLOG("# %d <--> %d\n", n1, n2[n]);
                    connections[n1].conn[i] = n2[n];
                    ++connections[n1].n;
                    break;
                }
                if (connections[n1].conn[i] == n2[n])
                    break;
            }
            for (int i = 0; i <= connections[n2[n]].n; ++i)
            {
                if (!connections[n2[n]].conn[i])
                {
                    connections[n2[n]].conn[i] = n1;
                    ++connections[n2[n]].n;
                    break;
                }
                if (connections[n2[n]].conn[i] == n1)
                    break;
            }
        }
    }

    int twos[4] = {0};
    int ntwos = 0;
    int threes[200] = {0};
    int nthrees = 0;

    int maxnum = 0;
    for (int i = 1; i < 2048; ++i)
    {
        // DEBUGLOG("%d --> %d\n", i, connections[i].n);
        switch (connections[i].n)
        {
            case 0: maxnum = i-1; goto finddone;
            case 4: break;
            case 3: threes[nthrees++] = i; break;
            case 2: twos[ntwos++] = i; break;
            case 1: DEBUGLOG("HUH\n"); break;
        }
    }
finddone:
    int sl = nthrees/4 + 2;
    DEBUGLOG("twos: %d, threes: %d, sl: %d\n", ntwos, nthrees, sl);

    int grid[64][64]; // y,x

    int y1, x1, y2, x2, y3, x3, y2026, x2026;

    // make the outside of the jigsaw (:
    grid[0][0] = twos[0];
    switch (grid[0][0])
    {
        case 1: y1 = 0; x1 = 0; break;
        case 2: y2 = 0; x2 = 0; break;
        case 3: y3 = 0; x3 = 0; break;
        case 2026: y2026 = 0; x2026 = 0; break;
    }
    int last = 0;
    for (int x = 1; x < sl; ++x)
    {
        for (int i = 0; i < connections[grid[0][x-1]].n; ++i)
        {
            if (connections[connections[grid[0][x-1]].conn[i]].n < 4 && last != connections[grid[0][x-1]].conn[i])
            {
                last = grid[0][x-1];
                grid[0][x] = connections[grid[0][x-1]].conn[i];
                switch (grid[0][x])
                {
                    case 1: y1 = 0; x1 = x; break;
                    case 2: y2 = 0; x2 = x; break;
                    case 3: y3 = 0; x3 = x; break;
                    case 2026: y2026 = 0; x2026 = x; break;
                }
                break;
            }
        }
    }
    for (int y = 1; y < sl; ++y)
    {
        for (int i = 0; i < connections[grid[y-1][sl-1]].n; ++i)
        {
            if (connections[connections[grid[y-1][sl-1]].conn[i]].n < 4 && last != connections[grid[y-1][sl-1]].conn[i])
            {
                last = grid[y-1][sl-1];
                grid[y][sl-1] = connections[grid[y-1][sl-1]].conn[i];
                switch (grid[y][sl-1])
                {
                    case 1: y1 = y; x1 = sl-1; break;
                    case 2: y2 = y; x2 = sl-1; break;
                    case 3: y3 = y; x3 = sl-1; break;
                    case 2026: y2026 = y; x2026 = sl-1; break;
                }
                break;
            }
        }
    }
    for (int x = sl-2; x >= 0; --x)
    {
        for (int i = 0; i < connections[grid[sl-1][x+1]].n; ++i)
        {
            if (connections[connections[grid[sl-1][x+1]].conn[i]].n < 4 && last != connections[grid[sl-1][x+1]].conn[i])
            {
                last = grid[sl-1][x+1];
                grid[sl-1][x] = connections[grid[sl-1][x+1]].conn[i];
                switch (grid[sl-1][x])
                {
                    case 1: y1 = sl-1; x1 = x; break;
                    case 2: y2 = sl-1; x2 = x; break;
                    case 3: y3 = sl-1; x3 = x; break;
                    case 2026: y2026 = sl-1; x2026 = x; break;
                }
                break;
            }
        }
    }
    for (int y = sl-2; y > 0; --y)
    {
        for (int i = 0; i < connections[grid[y+1][0]].n; ++i)
        {
            if (connections[connections[grid[y+1][0]].conn[i]].n < 4 && last != connections[grid[y+1][0]].conn[i])
            {
                last = grid[y+1][0];
                grid[y][0] = connections[grid[y+1][0]].conn[i];
                switch (grid[y][0])
                {
                    case 1: y1 = y; x1 = 0; break;
                    case 2: y2 = y; x2 = 0; break;
                    case 3: y3 = y; x3 = 0; break;
                    case 2026: y2026 = y; x2026 = 0; break;
                }
                break;
            }
        }
    }

    // next row
    for (int x = 1; x < sl-1; ++x)
    {
        for (int n = 0; n < 3; ++n)
        {
            const int v = connections[grid[0][x]].conn[n];
            if (v != grid[0][x-1] && v != grid[0][x+1])
            {
                grid[1][x] = v;
                switch (v)
                {
                    case 1: y1 = 1; x1 = x; break;
                    case 2: y2 = 1; x2 = x; break;
                    case 3: y3 = 1; x3 = x; break;
                    case 2026: y2026 = 1; x2026 = x; break;
                }
                break;
            }
        }
    }

    // rest of the fucking owl
    for (int y = 2; y < sl-1; ++y)
    {
        for (int x = 1; x < sl-1; ++x)
        {
            for (int n = 0; n < 4; ++n)
            {
                const int v = connections[grid[y-1][x]].conn[n];
                if (v != grid[y-1][x-1] && v != grid[y-1][x+1] && v != grid[y-2][x])
                {
                    grid[y][x] = v;
                    switch (v)
                    {
                        case 1: y1 = y; x1 = x; break;
                        case 2: y2 = y; x2 = x; break;
                        case 3: y3 = y; x3 = x; break;
                        case 2026: y2026 = y; x2026 = x; break;
                    }
                    break;
                }
            }
        }
    }

    DEBUGLOG("grid:\n");
    for (int y = 0; y < sl; ++y)
    {
        for (int x = 0; x < sl; ++x)
            DEBUGLOG("% 4d ", grid[y][x]);
        DEBUGLOG("\n");
    }

    uint64_t result1 = grid[sl/2][sl/2];

    print_uint64(result1);

    DEBUGLOG("1 @ (%d,%d); 2 @ (%d,%d); 3 @ (%d,%d); 2026 @ (%d,%d)\n", x1, y1, x2, y2, x3, y3, x2026, y2026);

    // 1 --> 2: x -18 y +29
    // 1 --> 3: x +9  y +5
    // 2 --> 3: x +27 y -24

    const int tx1 = 47, ty1 = 30;
    const int tx2 = 29, ty2 = 59;
    const int tx3 = 56, ty3 = 35;

    int xadd = 0, yadd = 0;

    int xxmul = 0, xymul = 0;
    if (x2 - x1 == tx2 - tx1 && x3 - x1 == tx3 - tx1 && x3 - x2 == tx3 - tx2)
    {
        xxmul = 1;
    }
    else if (x2 - x1 == tx1 - tx2 && x3 - x1 == tx1 - tx3 && x3 - x2 == tx2 - tx3)
    {
        xxmul = -1;
        xadd = sl-1;
    }
    else if (x2 - x1 == ty2 - ty1 && x3 - x1 == ty3 - ty1 && x3 - x2 == ty3 - ty2)
    {
        xymul = 1;
    }
    else if (x2 - x1 == ty1 - ty2 && x3 - x1 == ty1 - ty3 && x3 - x2 == ty2 - ty3)
    {
        xymul = -1;
        yadd = sl-1;
    }

    int yxmul = 0, yymul = 0;
    if (y2 - y1 == tx2 - tx1 && y3 - y1 == tx3 - tx1 && y3 - y2 == tx3 - tx2)
    {
        yxmul = 1;
    }
    else if (y2 - y1 == tx1 - tx2 && y3 - y1 == tx1 - tx3 && y3 - y2 == tx2 - tx3)
    {
        yxmul = -1;
        xadd = sl-1;
    }
    else if (y2 - y1 == ty2 - ty1 && y3 - y1 == ty3 - ty1 && y3 - y2 == ty3 - ty2)
    {
        yymul = 1;
    }
    else if (y2 - y1 == ty1 - ty2 && y3 - y1 == ty1 - ty3 && y3 - y2 == ty2 - ty3)
    {
        yymul = -1;
        yadd = sl-1;
    }

    DEBUGLOG("xmul (%d,%d) xadd %d; ymul(%d,%d) yadd %d\n", xxmul, xymul, xadd, yxmul, yymul, yadd);

    int fx1 = (x1*xxmul + y1*yxmul + xadd);
    int fy1 = (x1*xymul + y1*yymul + yadd);
    int fx2 = (x2*xxmul + y2*yxmul + xadd);
    int fy2 = (x2*xymul + y2*yymul + yadd);
    int fx3 = (x3*xxmul + y3*yxmul + xadd);
    int fy3 = (x3*xymul + y3*yymul + yadd);

    DEBUGLOG("f1 (%d,%d); f2 (%d,%d); f3 (%d,%d)\n", fx1, fy1, fx2, fy2, fx3, fy3);

    int offx = tx1 - fx1;
    int offy = ty1 - fy1;
    DEBUGLOG("offset (%d,%d)\n", offx, offy);

    int fx2026 = (x2026*xxmul + y2026*yxmul + xadd);
    int fy2026 = (x2026*xymul + y2026*yymul + yadd);

    DEBUGLOG("f2026 (%d,%d)\n", fx2026, fy2026);

    int result2x = fx2026 + offx;
    int result2y = fy2026 + offy;

    printf("%d,%d\n", result2x, result2y);

    return 0;
}
