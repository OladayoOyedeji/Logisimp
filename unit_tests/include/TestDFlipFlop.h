#ifndef TESTDFLIPFLOP_H
#define TESTDFLIPFLOP_H

#include "helpers.h"

class TestDFlipFlop : public ::testing::Test
{
public:
    TestDFlipFlop();

    ProjectController logisim;
    CircuitId dff;
    std::vector<ComponentId> dff_input;    // D, CLK
    std::vector<ComponentId> dff_output;   // Q
};

TEST_F(TestDFlipFlop, CapturesOnRisingEdge)
{
    CircuitLayout layout;
    EditorController e(logisim, dff, layout);

    auto apply = [&](bool D, bool CLK)
    {
        e.set_input(dff_input[0], D);
        e.set_input(dff_input[1], CLK);
        e.run_simulation();
        return bool(e.value(dff_output[0])[0]);
    };

    apply(0, 0); apply(0, 1); apply(0, 0);   // force Q = 0

    EXPECT_FALSE(apply(1, 0));   // D changes, no edge
    EXPECT_TRUE(apply(1, 1));    // rising edge captures 1
    EXPECT_TRUE(apply(0, 1));    // D changes while CLK high: ignored
    EXPECT_TRUE(apply(0, 0));    // falling edge: holds
    EXPECT_FALSE(apply(0, 1));   // next rising edge captures 0
}

#endif

