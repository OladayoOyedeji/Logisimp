#ifndef TESTSRLATCH_H
#define TESTSRLATCH_H

#include "helpers.h"

class TestSRLatch : public ::testing::Test
{
public:
    TestSRLatch();

    ProjectController logisim;
    CircuitId sr;
    std::vector<ComponentId> sr_input;    // S, R
    std::vector<ComponentId> sr_output;   // Q, Qn
};

TEST_F(TestSRLatch, SetHoldReset)
{
    CircuitLayout layout;
    EditorController e(logisim, sr, layout);

    auto apply = [&](bool S, bool R)
    {
        e.set_input(sr_input[0], S);
        e.set_input(sr_input[1], R);
        e.run_simulation();
        return bool(e.value(sr_output[0])[0]);
    };

    EXPECT_TRUE(apply(1, 0));    // set
    EXPECT_TRUE(apply(0, 0));    // hold 1
    EXPECT_FALSE(apply(0, 1));   // reset
    EXPECT_FALSE(apply(0, 0));   // hold 0
}

#endif
