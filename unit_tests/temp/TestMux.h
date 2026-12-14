#ifndef TESTMUX_H
#define TESTMUX_H

#include "helpers.h"

class TestMux: public ::testing::Test
{
public:
    TestMux();

    ProjectController logisim;
    CircuitId mux;
    std::vector<ComponentId> mux_input;
    std::vector<ComponentId> mux_select;
    std::vector<ComponentId> mux_output;
};

TEST_F(LogisimpTest, SelectsCorrectInput)
{
    const size_t sel_bits = 2;
    const size_t data_bits = size_t{1} << sel_bits;

    // auto mux = logisim.circuits_by_id_[MUX];

    CircuitLayout layout;
    EditorController e(logisim, mux, layout);
    
    for (size_t sel = 0; sel < (size_t{1} << sel_bits); ++sel)
    {
        for (size_t data = 0; data < (size_t{1} << data_bits); ++data)
        {
            auto input  = to_vector(data, data_bits);
            auto select = to_vector(sel, sel_bits);
            
            for (int i = 0; i < input.size(); i++)
            {
                e.set_input(mux_input[i], input[i]);
            }
            
            for (int i = 0; i < select.size(); i++)
            {
                e.set_input(mux_select[i], select[i]);
            }

            e.run_simulation();
            
            auto output_pin = mux_output[0];
            auto vec = e.value(output_pin);
            
            EXPECT_EQ(vec[0], input[sel])
                << "sel=" << sel << " data=" << data;
        }
    }
}

#endif
