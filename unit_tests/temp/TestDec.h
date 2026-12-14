#ifndef TESTDEC_H
#define TESTDEC_H

#include "helpers.h"

class TestMux: public ::testing::Test
{
public:
    TestMux();

    ProjectController logisim;
    CircuitId dec;
    std::vector<ComponentId> dec_input;
    std::vector<ComponentId> dec_select;
    std::vector<ComponentId> dec_output;
};

TEST_F(CircuitsTest, Decoder)
{
    logisim.select(dec);
    for (size_t k = 0; k < 4; ++k) {
        project.set_input(to_vector(k, 2));
        for (size_t y = 0; y < 4; ++y)
            EXPECT_EQ(project.output()[y], y == k) << "k=" << k << " y=" << y;
    }
}

#endif
