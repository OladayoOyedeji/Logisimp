#ifndef TESTHALFADDER_H
#define TESTHALFADDER_H

#include "helpers.h"

class TestHalfAdder : public ::testing::Test
{
public:
    TestHalfAdder();

    ProjectController logisim;
    CircuitId HA;
    std::vector<ComponentId> ha_input;    // a, b
    std::vector<ComponentId> ha_output;   // sum, carry
};

TEST_F(TestHalfAdder, Adds)
{
    CircuitLayout layout;
    EditorController e(logisim, HA, layout);

    for (size_t v = 0; v < 4; ++v)
    {
        auto input = to_vector(v, 2);
        for (size_t i = 0; i < input.size(); i++)
            e.set_input(ha_input[i], input[i]);

        e.run_simulation();

        int s = input[0] + input[1];
        EXPECT_EQ(bool(e.value(ha_output[0])[0]), bool(s & 1)) << "v=" << v;
        EXPECT_EQ(bool(e.value(ha_output[1])[0]), bool(s >> 1)) << "v=" << v;
    }
}

#endif
