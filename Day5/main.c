// #define ENABLE_DEBUGLOG
// #define ENABLE_DSTOPWATCH

#include "../common/mmap.h"
#include "../common/print.h"
#include "../common/view.h"
#include "../common/stopwatch.h"

#include <stdalign.h>
#include <stdatomic.h>
#include <threads.h>

typedef enum op
{
    OP_APPEND,
    OP_MUL,
    OP_DIV,
    OP_REPLACE,
    OP_OCT,
    OP_BKSP,
} op;

typedef struct button
{
    op op;
    int num1;
    int num2;
} button;

typedef struct state
{
    const button* buttons;
    int numbuttons;
    bool* p1reachable;
    atomic_bool* p2reachable;
} state;

static inline FORCEINLINE int apply(int value, const button* btn)
{
    switch (btn->op)
    {
        case OP_APPEND:
            return (value*10) + btn->num1;
        case OP_MUL:
            return value * btn->num1;
        case OP_DIV:
            return value / btn->num1;
        case OP_REPLACE:
            if (value == 0 && btn->num1 == 0)
                return btn->num2;
            int repnum = 0;
            int orgnum = value;
            for (int mul = 1; orgnum; mul *= 10)
            {
                const int orgdigit = orgnum % 10;
                if (orgdigit == btn->num1)
                    repnum += btn->num2 * mul;
                else
                    repnum += orgdigit * mul;
                orgnum /= 10;
            }
            return repnum;
        case OP_OCT:
            int octnum = 0;
            int decnum = value;
            for (int mul = 1; decnum; mul *= 10)
            {
                octnum += (decnum & 7) * mul;
                decnum >>= 3;
            }
            return octnum;
        case OP_BKSP:
            return value / 10;
    }
}

static void performp1(state* state, int pc, int value)
{
    if (pc == 3)
        return;

    for (int i = 0; i < state->numbuttons; ++i)
    {
        int newvalue = apply(value, state->buttons + i);
        state->p1reachable[newvalue] = true;
        performp1(state, pc+1, newvalue);
    }
}


static void performp2(state* state, int pc, int value)
{
    for (int i = 0; i < state->numbuttons; ++i)
    {
        int newvalue = apply(value, state->buttons + i);
        if (newvalue >= 10000 || state->p2reachable[newvalue])
            continue;
        state->p2reachable[newvalue] = true;
        performp2(state, pc+1, newvalue);
    }
}

typedef struct mtstate
{
    _Alignas(64) state* state;
    int value;
    thrd_t thread;
} mtstate;

static void runp2_mt(mtstate* mts)
{
    performp2(mts->state, 1, mts->value);
}

static void performp2_mt(state* state, int value)
{
    mtstate mtstates[32] = {0};

    for (int i = 0; i < state->numbuttons; ++i)
    {
        int newvalue = apply(0, state->buttons + i);
        if (newvalue >= 10000 || state->p2reachable[newvalue])
            continue;
        state->p2reachable[newvalue] = true;

        mtstates[i] = (mtstate){state, newvalue};
    }

    for (int i = 0; i < state->numbuttons; ++i)
    {
        if (mtstates[i].state)
            thrd_create(&mtstates[i].thread, (thrd_start_t)runp2_mt, mtstates + i);
    }

    for (int i = 0; i < state->numbuttons; ++i)
    {
        if (mtstates[i].state)
            thrd_join(mtstates[i].thread, NULL);
    }
}

int main(int argc, char** argv)
{
    mmap_file file = mmap_file_open_ro("input.txt");
    const int fileSize = (int)(file.size);

    const chartype* const data = file.data;
    int idx = 0;

    uint64_t result1 = 0, result2 = 0;

    button buttons[16];
    int numbuttons = 0;

    while (idx < fileSize)
    {
        ++idx; // [
        const char c = data[idx];
        switch (c)
        {
            case '*':
                buttons[numbuttons++] = (button){OP_MUL, data[++idx] - '0'};
                idx += 3; // 'N] '
                break;
            case '/':
                buttons[numbuttons++] = (button){OP_DIV, data[++idx] - '0'};
                idx += 3; // 'N] '
                break;
            case 'o':
                buttons[numbuttons++] = (button){OP_OCT};
                idx += 5; // 'oct] '
                break;
            case 'b':
                buttons[numbuttons++] = (button){OP_BKSP};
                idx += 6; // 'bksp] '
                break;
            default: // 0-9
                switch (data[idx+1])
                {
                    case ']':
                        buttons[numbuttons++] = (button){OP_APPEND, data[idx] - '0'};
                        idx += 3; // 'N] '
                        break;
                    case '-':
                        buttons[numbuttons++] = (button){OP_REPLACE, data[idx] - '0', data[idx+3] - '0'};
                        idx += 6; // 'A->B] '
                        break;
                }
                break;
        }
    }

    DEBUGLOG("found %d buttons:\n", numbuttons);
    for (int i = 0; i < numbuttons; ++i)
    {
        DEBUGLOG("  [%d] ", i);
        switch (buttons[i].op)
        {
            case OP_APPEND: DEBUGLOG("[%d]\n", buttons[i].num1); break;
            case OP_MUL: DEBUGLOG("[*%d]\n", buttons[i].num1); break;
            case OP_DIV: DEBUGLOG("[/%d]\n", buttons[i].num1); break;
            case OP_REPLACE: DEBUGLOG("[%d->%d]\n", buttons[i].num1, buttons[i].num2); break;
            case OP_OCT: DEBUGLOG("[oct]\n"); break;
            case OP_BKSP: DEBUGLOG("[bksp]\n"); break;
        }
    }

    bool p1reachable[1000] = {true};
    atomic_bool p2reachable[10000] = {true};
    state state = {buttons, numbuttons, p1reachable, p2reachable};

    DSTOPWATCH_START(p1);
    performp1(&state, 0, 0);
    DSTOPWATCH_END(p1);
    DSTOPWATCH_PRINT(p1);

    DEBUGLOG("p1 reachable:");
    for (int i = 0; i < 1000; ++i)
    {
        if (p1reachable[i])
        {
            result1 += i;
            DEBUGLOG(" %d", i);
        }
    }
    DEBUGLOG("\n");

    print_uint64(result1);

    DSTOPWATCH_START(p2);
    // performp2_mt(&state, 0);
    performp2(&state, 0, 0);
    DSTOPWATCH_END(p2);
    DSTOPWATCH_PRINT(p2);

    DEBUGLOG("p2 reachable:");
    for (int i = 0; i < 10000; ++i)
    {
        if (p2reachable[i])
        {
            result2 += i;
            DEBUGLOG(" %d", i);
        }
    }
    DEBUGLOG("\n");

    print_uint64(result2);

    return 0;
}
