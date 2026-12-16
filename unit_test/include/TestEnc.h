#ifndef TESTENC_H
#define TESTENC_H

#include "helpers.h"

class TestEncoder : public ::testing::Test
{
public:
    TestEncoder();

    ProjectController logisim;
    CircuitId enc;
    std::vector<ComponentId> enc_input;    // i0..i3
    std::vector<ComponentId> enc_output;   // o0, o1
};

TEST_F(TestEncoder, OneHotToBinary)
{
    CircuitLayout layout;
    EditorController e(logisim, enc, layout);
    for (size_t k = 0; k < 4; ++k)
    {
        for (size_t i = 0; i < 4; i++)
        {
            e.set_input(enc_input[i], i == k);
        }

        e.run_simulation();

        auto expected = to_vector(k, 2);
        
        for (size_t o = 0; o < 2; ++o)
        {
            auto vec = e.value(enc_output[o]);
            EXPECT_EQ(bool(e.value(enc_output[o])[0]), bool(expected[o]))
                << "k=" << k << " o=" << o;
        }
    }
}

#endif
