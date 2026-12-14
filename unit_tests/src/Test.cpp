#include "../backend/include/ProjectController.h"
#include "../backend/include/EditorController.h"
#include <limits.h>
#include "gtest/gtest.h"

#define wire(from, to, idx)                                         \
    editor.connect_ports(editor.output_port(from),              \
                         editor.input_port(to, idx))                \

std::vector<LogicValue> to_vector(long long int databits, size_t size)
{
    std::vector<LogicValue> vec;
    for (int i = 0; i < size; ++i)
    {
        LogicValue v = ((databits & 1) ? HIGH : LOW);
        databits >>= 1;
        vec.push_back(v);
    }

    return vec;
}

class LogisimpTest : public ::testing::Test
{
public:
    LogisimpTest()
        : mux(logisim.add_circuit("Mutiplexor"))
    {
        // CircuitId dec = logisim.add_circuit("Decoder");
        // CircuitId enc = logisim.add_circuit("Encoder");
        // CircuitId tri_state_buffer = logisim.add_circuit("Tri state buffer");
        // CircuitId HA = logisim.add_circuit("Half Adder");
        // CircuitId FA = logisim.add_circuit("Full Adder");

        // multiplexor
        {
            CircuitLayout layout;
            EditorController editor(logisim, mux, layout);
//-------------------------Input---------------------------------
            ComponentId i0   = editor.add_component(ComponentKind::InputPin, {0, 0});
            ComponentId i1   = editor.add_component(ComponentKind::InputPin, {0, 0});
            ComponentId i2   = editor.add_component(ComponentKind::InputPin, {0, 0});
            ComponentId i3   = editor.add_component(ComponentKind::InputPin, {0, 0});
            ComponentId s0   = editor.add_component(ComponentKind::InputPin, {0, 0});
            ComponentId s1   = editor.add_component(ComponentKind::InputPin, {0, 0});

            
            mux_input.push_back(i0);
            mux_input.push_back(i1);
            mux_input.push_back(i2);
            mux_input.push_back(i3);

            mux_select.push_back(s0);
            mux_select.push_back(s1);
            
//-------------------------Not Gate------------------------------
            ComponentId not0 = editor.add_component(ComponentKind::NotGate, {0, 0});
            ComponentId not1 = editor.add_component(ComponentKind::NotGate, {0, 0});

//-------------------------And Gate: select decode---------------
            ComponentId dec0 = editor.add_component(ComponentKind::AndGate, {0, 0});  // !s1 & !s0
            ComponentId dec1 = editor.add_component(ComponentKind::AndGate, {0, 0});  // !s1 &  s0
            ComponentId dec2 = editor.add_component(ComponentKind::AndGate, {0, 0});  //  s1 & !s0
            ComponentId dec3 = editor.add_component(ComponentKind::AndGate, {0, 0});  //  s1 &  s0

//-------------------------And Gate------------------------------
            ComponentId and0 = editor.add_component(ComponentKind::AndGate, {0, 0});
            ComponentId and1 = editor.add_component(ComponentKind::AndGate, {0, 0});
            ComponentId and2 = editor.add_component(ComponentKind::AndGate, {0, 0});
            ComponentId and3 = editor.add_component(ComponentKind::AndGate, {0, 0});
            
//-------------------------Or Gate-------------------------------
            ComponentId or0  = editor.add_component(ComponentKind::OrGate, {0, 0});
            ComponentId or1  = editor.add_component(ComponentKind::OrGate, {0, 0});
            ComponentId or2  = editor.add_component(ComponentKind::OrGate, {0, 0});
            
//-------------------------Output--------------------------------
            ComponentId out0 = editor.add_component(ComponentKind::OutputPin, {0, 0});
            mux_output.push_back(out0);

//-------------------------Connections---------------------------
            // Inverted selects
            wire(s0, not0, 0);
            wire(s1, not1, 0);

            // select decode
            wire(not1, dec0, 0); wire(not0, dec0, 1);
            wire(not1, dec1, 0); wire(s0,   dec1, 1);
            wire(s1,   dec2, 0); wire(not0, dec2, 1);
            wire(s1,   dec3, 0); wire(s0,   dec3, 1);

            // data gating
            wire(i0, and0, 0); wire(dec0, and0, 1);
            wire(i1, and1, 0); wire(dec1, and1, 1);
            wire(i2, and2, 0); wire(dec2, and2, 1);
            wire(i3, and3, 0); wire(dec3, and3, 1);

            // OR tree
            wire(and0, or0, 0); wire(and1, or0, 1);
            wire(and2, or1, 0); wire(and3, or1, 1);
            wire(or0,  or2, 0); wire(or1,  or2, 1);

            wire(or2, out0, 0);
        }

        // // Decoder
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, dec, layout);
        //     auto wire = make_wire(editor);

        //     ComponentId a0 = editor.add_component(ComponentKind::InputPin);
        //     ComponentId a1 = editor.add_component(ComponentKind::InputPin);

        //     ComponentId not0 = editor.add_component(ComponentKind::NotGate);
        //     ComponentId not1 = editor.add_component(ComponentKind::NotGate);

        //     ComponentId and0 = editor.add_component(ComponentKind::AndGate);
        //     ComponentId and1 = editor.add_component(ComponentKind::AndGate);
        //     ComponentId and2 = editor.add_component(ComponentKind::AndGate);
        //     ComponentId and3 = editor.add_component(ComponentKind::AndGate);

        //     ComponentId y0 = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId y1 = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId y2 = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId y3 = editor.add_component(ComponentKind::OutputPin);

        //     wire(a0, not0);
        //     wire(a1, not1);

        //     wire(not1, and0); wire(not0, and0);   // 00
        //     wire(not1, and1); wire(a0,   and1);   // 01
        //     wire(a1,   and2); wire(not0, and2);   // 10
        //     wire(a1,   and3); wire(a0,   and3);   // 11

        //     wire(and0, y0); wire(and1, y1);
        //     wire(and2, y2); wire(and3, y3);
        // }

        // // Encoder
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, enc, layout);
        //     auto wire = make_wire(editor);

        //     ComponentId i0 = editor.add_component(ComponentKind::InputPin);
        //     ComponentId i1 = editor.add_component(ComponentKind::InputPin);
        //     ComponentId i2 = editor.add_component(ComponentKind::InputPin);
        //     ComponentId i3 = editor.add_component(ComponentKind::InputPin);

        //     ComponentId or0 = editor.add_component(ComponentKind::OrGate);  // o0 = i1 | i3
        //     ComponentId or1 = editor.add_component(ComponentKind::OrGate);  // o1 = i2 | i3

        //     ComponentId o0 = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId o1 = editor.add_component(ComponentKind::OutputPin);

        //     wire(i1, or0); wire(i3, or0);
        //     wire(i2, or1); wire(i3, or1);

        //     wire(or0, o0);
        //     wire(or1, o1);
        //     (void)i0;   // unused by design
        // }

        // // tri state buffer
        // {
        //     CircuitId tri_state_buffer = project.add_circuit("Tri state buffer");
        //     {
        //         CircuitLayout layout;
        //         EditorController editor(Logisim, tri_state_buffer, layout);
        //         auto wire = make_wire(editor);

        //         ComponentId data   = editor.add_component(ComponentKind::InputPin);
        //         ComponentId enable = editor.add_component(ComponentKind::InputPin);
        //         ComponentId buf    = editor.add_component(ComponentKind::TriStateBuffer);
        //         ComponentId out    = editor.add_component(ComponentKind::OutputPin);

        //         wire(data,   buf);
        //         wire(enable, buf);
        //         wire(buf,    out);
        //     }
        // }
        
        // // Half Adder
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, HA, layout);
        //     auto wire = make_wire(editor);

        //     ComponentId a = editor.add_component(ComponentKind::InputPin);
        //     ComponentId b = editor.add_component(ComponentKind::InputPin);

        //     ComponentId x   = editor.add_component(ComponentKind::XorGate);
        //     ComponentId and0 = editor.add_component(ComponentKind::AndGate);

        //     ComponentId sum   = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId carry = editor.add_component(ComponentKind::OutputPin);

        //     wire(a, x);    wire(b, x);
        //     wire(a, and0); wire(b, and0);

        //     wire(x,    sum,   0);
        //     wire(and0, carry);
        // }

        // CircuitId demux = project.add_circuit("Demultiplexer");
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, demux, layout);
        //     auto wire = make_wire(editor);

        //     ComponentId d  = editor.add_component(ComponentKind::InputPin);
        //     ComponentId s0 = editor.add_component(ComponentKind::InputPin);
        //     ComponentId s1 = editor.add_component(ComponentKind::InputPin);

        //     ComponentId not0 = editor.add_component(ComponentKind::NotGate);
        //     ComponentId not1 = editor.add_component(ComponentKind::NotGate);

        //     ComponentId and0 = editor.add_component(ComponentKind::AndGate);
        //     ComponentId and1 = editor.add_component(ComponentKind::AndGate);
        //     ComponentId and2 = editor.add_component(ComponentKind::AndGate);
        //     ComponentId and3 = editor.add_component(ComponentKind::AndGate);

        //     ComponentId y0 = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId y1 = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId y2 = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId y3 = editor.add_component(ComponentKind::OutputPin);

        //     wire(s0, not0);
        //     wire(s1, not1);

        //     wire(d, and0); wire(not1, and0); wire(not0, and0);  // 00
        //     wire(d, and1); wire(not1, and1); wire(s0,   and1);  // 01
        //     wire(d, and2); wire(s1,   and2); wire(not0, and2;  // 10
        //     wire(d, and3); wire(s1,   and3); wire(s0,   and3);  // 11

        //     wire(and0, y0); wire(and1, y1);
        //     wire(and2, y2); wire(and3, y3);
        // }

        // CircuitId cmp = project.add_circuit("Comparator");
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, cmp, layout);
        //     auto wire = make_wire(editor);

        //     ComponentId a = editor.add_component(ComponentKind::InputPin);
        //     ComponentId b = editor.add_component(ComponentKind::InputPin);

        //     ComponentId nota = editor.add_component(ComponentKind::NotGate);
        //     ComponentId notb = editor.add_component(ComponentKind::NotGate);
        //     ComponentId xr   = editor.add_component(ComponentKind::XorGate);
        //     ComponentId noteq = editor.add_component(ComponentKind::NotGate);
        //     ComponentId and_lt = editor.add_component(ComponentKind::AndGate);  // !a & b
        //     ComponentId and_gt = editor.add_component(ComponentKind::AndGate);  // a & !b

        //     ComponentId lt = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId eq = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId gt = editor.add_component(ComponentKind::OutputPin);

        //     wire(a, nota);  wire(b, notb);
        //     wire(a, xr);    wire(b, xr);
        //     wire(xr, noteq);

        //     wire(nota, and_lt); wire(b,    and_lt);
        //     wire(a,    and_gt); wire(notb, and_gt);

        //     wire(and_lt, lt);
        //     wire(noteq,  eq);
        //     wire(and_gt, gt);
        // }

        // CircuitId parity = project.add_circuit("Parity");
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, parity, layout);
        //     auto wire = make_wire(editor);

        //     ComponentId a = editor.add_component(ComponentKind::InputPin);
        //     ComponentId b = editor.add_component(ComponentKind::InputPin);
        //     ComponentId c = editor.add_component(ComponentKind::InputPin);

        //     ComponentId x1 = editor.add_component(ComponentKind::XorGate);
        //     ComponentId x2 = editor.add_component(ComponentKind::XorGate);
        //     ComponentId p  = editor.add_component(ComponentKind::OutputPin);

        //     wire(a,  x1); wire(b, x1);
        //     wire(x1, x2); wire(c, x2);
        //     wire(x2, p);
        // }

        // CircuitId add4 = project.add_circuit("Adder 4-bit");
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, add4, layout);
        //     auto wire = make_wire(editor);

        //     auto in = [&] { return editor.add_component(ComponentKind::InputPin); };
        //     auto gate = [&](ComponentKind k) { return editor.add_component(k); };

        //     // returns {sum, carry_out}
        //     auto full_adder = [&](ComponentId a, ComponentId b, ComponentId c) {
        //         ComponentId x1 = gate(ComponentKind::XorGate);
        //         ComponentId x2 = gate(ComponentKind::XorGate);
        //         ComponentId g0 = gate(ComponentKind::AndGate);
        //         ComponentId g1 = gate(ComponentKind::AndGate);
        //         ComponentId o  = gate(ComponentKind::OrGate);
        //         wire(a, x1);  wire(b, x1);
        //         wire(x1, x2); wire(c, x2);
        //         wire(a, g0);  wire(b, g0);
        //         wire(x1, g1); wire(c, g1);
        //         wire(g0, o);  wire(g1, o);
        //         return std::pair<ComponentId, ComponentId>{x2, o};
        //     };

        //     ComponentId a[4], b[4];
        //     for (int i = 0; i < 4; ++i) a[i] = in();
        //     for (int i = 0; i < 4; ++i) b[i] = in();
        //     ComponentId carry = in();   // cin

        //     ComponentId sums[4];
        //     for (int i = 0; i < 4; ++i) {
        //         auto [s, c] = full_adder(a[i], b[i], carry);
        //         sums[i] = s;
        //         carry = c;
        //     }

        //     for (int i = 0; i < 4; ++i) {
        //         ComponentId o = editor.add_component(ComponentKind::OutputPin);
        //         wire(sums[i], o);
        //     }
        //     ComponentId cout = editor.add_component(ComponentKind::OutputPin);
        //     wire(carry, cout);
        // }

        // CircuitId sr = project.add_circuit("SR Latch");
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, sr, layout);
        //     auto wire = make_wire(editor);

        //     ComponentId S = editor.add_component(ComponentKind::InputPin);
        //     ComponentId R = editor.add_component(ComponentKind::InputPin);

        //     ComponentId nor_q  = editor.add_component(ComponentKind::NorGate);  // Q  = NOR(R, Qn)
        //     ComponentId nor_qn = editor.add_component(ComponentKind::NorGate);  // Qn = NOR(S, Q)

        //     ComponentId Q  = editor.add_component(ComponentKind::OutputPin);
        //     ComponentId Qn = editor.add_component(ComponentKind::OutputPin);

        //     wire(R, nor_q);       wire(nor_qn, nor_q);
        //     wire(S, nor_qn);      wire(nor_q,  nor_qn);

        //     wire(nor_q, Q);
        //     wire(nor_qn, Qn);
        // }

        // CircuitId dff = project.add_circuit("D Flip-Flop");
        // {
        //     CircuitLayout layout;
        //     EditorController editor(Logisim, dff, layout);
        //     auto wire = make_wire(editor);
        //     auto gate = [&](ComponentKind k) { return editor.add_component(k); };

        //     // gated D latch: transparent while E=1, holds while E=0; returns Q
        //     auto d_latch = [&](ComponentId D, ComponentId E) {
        //         ComponentId notD   = gate(ComponentKind::NotGate);
        //         ComponentId s      = gate(ComponentKind::AndGate);   // D & E
        //         ComponentId r      = gate(ComponentKind::AndGate);   // !D & E
        //         ComponentId nor_q  = gate(ComponentKind::NorGate);   // Q  = NOR(R, Qn)
        //         ComponentId nor_qn = gate(ComponentKind::NorGate);   // Qn = NOR(S, Q)

        //         wire(D, notD);
        //         wire(D, s);     wire(E, s);
        //         wire(notD, r);  wire(E, r);
        //         wire(r, nor_q);  wire(nor_qn, nor_q);
        //         wire(s, nor_qn); wire(nor_q,  nor_qn);
        //         return nor_q;
        //     };

        //     ComponentId D   = editor.add_component(ComponentKind::InputPin);
        //     ComponentId clk = editor.add_component(ComponentKind::InputPin);
        //     ComponentId nclk = gate(ComponentKind::NotGate);
        //     wire(clk, nclk);

        //     ComponentId master = d_latch(D, nclk);      // open while CLK=0
        //     ComponentId slave  = d_latch(master, clk);  // open while CLK=1

        //     ComponentId Q = editor.add_component(ComponentKind::OutputPin);
        //     wire(slave, Q);
        // }
    }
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

// TEST_F(CircuitsTest, Decoder)
// {
//     project.select(dec);
//     for (size_t k = 0; k < 4; ++k) {
//         project.set_input(to_vector(k, 2));
//         for (size_t y = 0; y < 4; ++y)
//             EXPECT_EQ(project.output()[y], y == k) << "k=" << k << " y=" << y;
//     }
// }

// TEST_F(CircuitsTest, Encoder)
// {
//     project.select(enc);
//     for (size_t k = 0; k < 4; ++k) {
//         std::vector<bool> in(4, false);
//         in[k] = true;
//         project.set_input(in);
//         EXPECT_EQ(project.output(), to_vector(k, 2)) << "k=" << k;
//     }
// }

// TEST_F(CircuitsTest, HalfAdder)
// {
//     project.select(HA);
//     for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) {
//             project.set_input({bool(a), bool(b)});
//             EXPECT_EQ(project.output()[0], bool((a + b) & 1)) << a << "+" << b;
//             EXPECT_EQ(project.output()[1], bool((a + b) >> 1)) << a << "+" << b;
//         }
// }

// TEST_F(CircuitsTest, FullAdder)
// {
//     project.select(FA);
//     for (int v = 0; v < 8; ++v) {
//         int a = v & 1, b = (v >> 1) & 1, c = (v >> 2) & 1;
//         project.set_input({bool(a), bool(b), bool(c)});
//         EXPECT_EQ(project.output()[0], bool((a + b + c) & 1)) << v;
//         EXPECT_EQ(project.output()[1], bool((a + b + c) >> 1)) << v;
//     }
// }

// TEST_F(CircuitsTest, Demux) {
//     project.select(demux);
//     for (size_t sel = 0; sel < 4; ++sel)
//         for (int d = 0; d < 2; ++d) {
//             project.set_input({bool(d), bool(sel & 1), bool(sel >> 1)});
//             for (size_t y = 0; y < 4; ++y)
//                 EXPECT_EQ(project.output()[y], bool(d) && y == sel)
//                     << "sel=" << sel << " d=" << d << " y=" << y;
//         }
// }

// TEST_F(CircuitsTest, Comparator) {
//     project.select(cmp);
//     for (int a = 0; a < 2; ++a) for (int b = 0; b < 2; ++b) {
//             project.set_input({bool(a), bool(b)});
//             EXPECT_EQ(project.output()[0], a < b)  << a << "," << b;
//             EXPECT_EQ(project.output()[1], a == b) << a << "," << b;
//             EXPECT_EQ(project.output()[2], a > b)  << a << "," << b;
//         }
// }

// TEST_F(CircuitsTest, Parity) {
//     project.select(parity);
//     for (int v = 0; v < 8; ++v) {
//         project.set_input({bool(v & 1), bool(v & 2), bool(v & 4)});
//         EXPECT_EQ(project.output()[0], bool(__builtin_popcount(v) & 1)) << v;
//     }
// }

// TEST_F(CircuitsTest, Adder4Bit) {
//     project.select(add4);
//     for (int a = 0; a < 16; ++a)
//         for (int b = 0; b < 16; ++b)
//             for (int cin = 0; cin < 2; ++cin) {
//                 auto in = to_vector(a, 4);
//                 auto bv = to_vector(b, 4);
//                 in.insert(in.end(), bv.begin(), bv.end());
//                 in.push_back(bool(cin));
//                 project.set_input(in);

//                 int expected = a + b + cin;
//                 auto out = project.output();
//                 EXPECT_EQ(std::vector<bool>(out.begin(), out.begin() + 4),
//                           to_vector(expected & 0xF, 4))
//                     << a << "+" << b << "+" << cin;
//                 EXPECT_EQ(out[4], bool(expected >> 4)) << a << "+" << b << "+" << cin;
//             }
// }

// TEST_F(CircuitsTest, SRLatch) {
//     project.select(sr);
//     project.set_input({1, 0});  EXPECT_EQ(project.output()[0], true);   // set
//     project.set_input({0, 0});  EXPECT_EQ(project.output()[0], true);   // hold 1
//     project.set_input({0, 1});  EXPECT_EQ(project.output()[0], false);  // reset
//     project.set_input({0, 0});  EXPECT_EQ(project.output()[0], false);  // hold 0
//     // Never test S=R=1 then release both at once; the result is a race.
// }

// TEST_F(CircuitsTest, DFlipFlopCapturesOnRisingEdge) {
//     project.select(dff);
//     // Force a known state: D=0, one full clock pulse
//     project.set_input({0, 0}); project.set_input({0, 1}); project.set_input({0, 0});
//     EXPECT_FALSE(project.output()[0]);

//     project.set_input({1, 0});  EXPECT_FALSE(project.output()[0]);  // D changes, no edge
//     project.set_input({1, 1});  EXPECT_TRUE(project.output()[0]);   // rising edge captures 1
//     project.set_input({0, 1});  EXPECT_TRUE(project.output()[0]);   // D changes while CLK high: ignored
//     project.set_input({0, 0});  EXPECT_TRUE(project.output()[0]);   // falling edge: holds
//     project.set_input({0, 1});  EXPECT_FALSE(project.output()[0]);  // next rising edge captures 0
// }

int main(int argc, char ** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    int gtest = RUN_ALL_TESTS();

    return 0;
}
