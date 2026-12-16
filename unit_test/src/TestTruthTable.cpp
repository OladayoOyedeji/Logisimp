#include "helpers.h"

TEST(TruthTable, PrintFullAdder)
{
    TruthTable table(build_full_adder, 3);
    table.compute();

    std::cout << "a b cin | sum cout\n";
    std::cout << "--------+---------\n";

    for (long long row = 0; row < (long long)table.rows(); ++row)
    {
        long long out = table.output(row);

        std::cout << (row & 1) << " "
                  << ((row >> 1) & 1) << " "
                  << ((row >> 2) & 1) << "   |  "
                  << (out & 1) << "    "
                  << ((out >> 1) & 1) << "\n";
    }
}
