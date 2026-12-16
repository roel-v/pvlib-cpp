#include "scalar_check.hpp"
int main() {
    // All three intentionally bad comparisons must be rejected independently.
    check("finite", 0, 1000, 1001);
    if (passed) return 1;
    passed = true;
    check("missing", 0, 0, missing);
    if (passed) return 1;
    passed = true;
    check("infinite", 0, -infinity, infinity);
    return passed ? 1 : 0;
}
