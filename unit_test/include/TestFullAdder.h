#ifndef TESTFULLADDER_H
#define TESTFULLADDER_H

#include "helpers.h"

class TestFullAdder : public ::testing::Test
{
public:
    TestFullAdder();

    ProjectController logisim;
    CircuitId FA;
    std::vector<ComponentId> fa_input;    // a, b, cin
    std::vector<ComponentId> fa_output;   // sum, cout
};

TEST_F(TestFullAdder, Adds)
{
    CircuitLayout layout;
    EditorController e(logisim, FA, layout);

    for (size_t v = 0; v < 8; ++v)
    {
        auto input = to_vector(v, 3);
        for (size_t i = 0; i < input.size(); i++)
            e.set_input(fa_input[i], input[i]);

        e.run_simulation();

        int s = input[0] + input[1] + input[2];
        EXPECT_EQ(bool(e.value(fa_output[0])[0]), bool(s & 1)) << "v=" << v;
        EXPECT_EQ(bool(e.value(fa_output[1])[0]), bool(s >> 1)) << "v=" << v;
    }
}

#endif
