#include "Timing.h"
#include <cassert>
#include <limits>

int main()
{
    using klang::delayMs;
    assert (delayMs (0, 128, 321) == 321);
    assert (delayMs (1, 120, 321) == 125);
    assert (delayMs (2, 120, 321) == 250);
    assert (delayMs (3, 120, 321) == 375);
    assert (delayMs (4, 120, 321) == 500);
    assert (delayMs (4, 20, 321) == 2000);
    assert (delayMs (4, 0, 321) == 321);
    assert (delayMs (4, std::numeric_limits<double>::quiet_NaN(), 321) == 321);
    for (int capacity : { 1, 31, 64, 512, 2048 })
        for (int n : { 0, 1, 63, 64, 65, 1024, 8193 })
        {
            int seen = 0;
            klang::forBlocks (n, capacity, [&] (int start, int count) {
                assert (start == seen && count > 0 && count <= capacity);
                seen += count;
            });
            assert (seen == n);
        }
}
