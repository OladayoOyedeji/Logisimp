#pragma once
#ifndef TESTDEC_H
#define TESTDEC_H

#include "helpers.h"

class TestDec: public ::testing::Test
{
public:
    TestDec();

    ProjectController logisim;
    CircuitId dec;
    std::vector<ComponentId> dec_input;
    std::vector<ComponentId> dec_output;
};

TEST_F(TestDec, OneHotOutput)
{
    CircuitLayout layout;
    EditorController e(logisim, dec, layout);

    for (size_t v = 0; v < 4; ++v)
    {
        auto input = to_vector(v, 2);
        for (size_t i = 0; i < input.size(); i++)
            e.set_input(dec_input[i], input[i]);

        e.run_simulation();

        for (size_t y = 0; y < 4; ++y)
            EXPECT_EQ(bool(e.value(dec_output[y])[0]), y == v)
                << "in=" << v << " y=" << y;
    }
}

#endif
