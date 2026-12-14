#ifndef TESTCOMAPRATOR_H
#define TESTCOMAPRATOR_H

#include "helpers.h"

class TestComparator : public ::testing::Test
{
public:
    TestComparator();

    ProjectController logisim;
    CircuitId cmp;
    std::vector<ComponentId> cmp_input;    // a, b
    std::vector<ComponentId> cmp_output;   // lt, eq, gt
};

TEST_F(TestComparator, Compares)
{
    CircuitLayout layout;
    EditorController e(logisim, cmp, layout);

    for (size_t v = 0; v < 4; ++v)
    {
        auto input = to_vector(v, 2);
        for (size_t i = 0; i < input.size(); i++)
            e.set_input(cmp_input[i], input[i]);

        e.run_simulation();

        EXPECT_EQ(bool(e.value(cmp_output[0])[0]), input[0] <  input[1]) << "v=" << v;
        EXPECT_EQ(bool(e.value(cmp_output[1])[0]), input[0] == input[1]) << "v=" << v;
        EXPECT_EQ(bool(e.value(cmp_output[2])[0]), input[0] >  input[1]) << "v=" << v;
    }
}

#endif
