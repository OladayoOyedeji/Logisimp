#ifndef TESTDEC_H
#define TESTDEC_H

#include "helpers.h"

class TestDemux : public ::testing::Test
{
public:
    TestDemux();

    ProjectController logisim;
    CircuitId demux;
    std::vector<ComponentId> demux_input;    // d
    std::vector<ComponentId> demux_select;   // s0, s1
    std::vector<ComponentId> demux_output;   // y0..y3
};

TEST_F(TestDemux, RoutesToSelectedOutput)
{
    CircuitLayout layout;
    EditorController e(logisim, demux, layout);

    for (size_t sel = 0; sel < 4; ++sel)
    {
        for (size_t d = 0; d < 2; ++d)
        {
            auto select = to_vector(sel, 2);
            e.set_input(demux_input[0], d);
            for (size_t i = 0; i < select.size(); i++)
                e.set_input(demux_select[i], select[i]);

            e.run_simulation();

            for (size_t y = 0; y < 4; ++y)
                EXPECT_EQ(bool(e.value(demux_output[y])[0]), bool(d) && y == sel)
                    << "sel=" << sel << " d=" << d << " y=" << y;
        }
    }
}
