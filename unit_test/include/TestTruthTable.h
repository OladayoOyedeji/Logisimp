#ifndef TESTTRUTHTABLE_H
#define TESTTRUTHTABLE_H

#include "helpers.h"
#include "TruthTable.h"

class TestTruthTable : public ::testing::Test
{
public:
    TestTruthTable();

    ProjectController logisim;
    CircuitId fullAdder; // inputs a, b, cin; outputs sum, cout
    CircuitId parity;    // 10 inputs; outputs XOR of all, AND of all
    CircuitId wide;      // 21 inputs: too many for a table
};

static bool high(const LogicVector & v) { return v.width() == 1 && v[0] == HIGH; }

TEST_F(TestTruthTable, FullAdderRows)
{
    TruthTable table = generate_truth_table(logisim, fullAdder, 1);

    ASSERT_EQ(table.rows.size(), 8u);
    ASSERT_EQ(table.input_names.size(), 3u);
    ASSERT_EQ(table.output_names.size(), 2u);

    for (size_t r = 0; r < table.rows.size(); ++r)
    {
        const TruthTableRow & row = table.rows[r];
        // The first input is the most significant bit of the row number.
        int a = (r >> 2) & 1, b = (r >> 1) & 1, cin = r & 1;
        EXPECT_EQ(high(row.inputs[0]), bool(a)) << "row " << r;
        EXPECT_EQ(high(row.inputs[1]), bool(b)) << "row " << r;
        EXPECT_EQ(high(row.inputs[2]), bool(cin)) << "row " << r;

        int s = a + b + cin;
        EXPECT_EQ(high(row.outputs[0]), bool(s & 1)) << "row " << r;
        EXPECT_EQ(high(row.outputs[1]), bool(s >> 1)) << "row " << r;
        EXPECT_TRUE(row.settled);
    }
}

TEST_F(TestTruthTable, SameResultForAnyThreadCount)
{
    TruthTable single = generate_truth_table(logisim, parity, 1);
    ASSERT_EQ(single.rows.size(), 1024u);

    for (unsigned threads : {3u, 8u, 0u})
    {
        TruthTable multi = generate_truth_table(logisim, parity, threads);
        ASSERT_EQ(multi.rows.size(), single.rows.size());
        EXPECT_EQ(to_string(multi), to_string(single)) << threads << " threads";
    }

    for (size_t r = 0; r < single.rows.size(); ++r)
    {
        int ones = __builtin_popcount(unsigned(r));
        EXPECT_EQ(high(single.rows[r].outputs[0]), bool(ones & 1)) << "row " << r;
        EXPECT_EQ(high(single.rows[r].outputs[1]), r == 1023) << "row " << r;
    }
}

TEST_F(TestTruthTable, RejectsTooManyInputs)
{
    EXPECT_THROW(generate_truth_table(logisim, wide), std::invalid_argument);
}

TEST_F(TestTruthTable, UnknownCircuitThrows)
{
    ProjectController other;
    CircuitId foreign = other.add_circuit("Elsewhere");
    EXPECT_THROW(generate_truth_table(logisim, CircuitId{foreign.value + 100}),
                 std::invalid_argument);
}

#endif
