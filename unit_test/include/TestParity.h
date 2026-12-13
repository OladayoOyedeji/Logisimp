#endif

class TestParity : public ::testing::Test
{
public:
    TestParity();

    ProjectController logisim;
    CircuitId parity;
    std::vector<ComponentId> parity_input;    // a, b, c
    std::vector<ComponentId> parity_output;   // p
};

TEST_F(TestParity, OddParity)
{
    CircuitLayout layout;
    EditorController e(logisim, parity, layout);

    for (size_t v = 0; v < 8; ++v)
    {
        auto input = to_vector(v, 3);
        for (size_t i = 0; i < input.size(); i++)
            e.set_input(parity_input[i], input[i]);

        e.run_simulation();

        int ones = input[0] + input[1] + input[2];
        EXPECT_EQ(bool(e.value(parity_output[0])[0]), bool(ones & 1)) << "v=" << v;
    }
}

#endif
