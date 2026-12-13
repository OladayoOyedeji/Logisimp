#include "TestDFlipFlop.h"

TestDFlipFlop::TestDFlipFlop()
    : dff(logisim.add_circuit("D Flip-Flop"))
{
    CircuitLayout layout;
    EditorController editor(logisim, dff, layout);
    
    auto gate = [&](ComponentKind k)
    { return editor.add_component(k); };

    // gated D latch: transparent while E=1, holds while E=0; returns Q
    auto d_latch = [&](ComponentId D, ComponentId E)
    {
        ComponentId notD   = gate(ComponentKind::NotGate);
        ComponentId s      = gate(ComponentKind::AndGate);   // D & E
        ComponentId r      = gate(ComponentKind::AndGate);   // !D & E
        ComponentId nor_q  = gate(ComponentKind::NorGate);   // Q  = NOR(R, Qn)
        ComponentId nor_qn = gate(ComponentKind::NorGate);   // Qn = NOR(S, Q)

        wire(D, notD, 0);
        wire(D, s, 0);     wire(E, s, 1);
        wire(notD, r, 0);  wire(E, r, 1);
        wire(r, nor_q, 0);  wire(nor_qn, nor_q, 1);
        wire(s, nor_qn, 0); wire(nor_q,  nor_qn, 0);
        return nor_q;
    };
    
    ComponentId D   = editor.add_component(ComponentKind::InputPin);
    ComponentId clk = editor.add_component(ComponentKind::InputPin);
    ComponentId nclk = gate(ComponentKind::NotGate);
    wire(clk, nclk, 0);

    ComponentId master = d_latch(D, nclk);      // open while CLK=0
    ComponentId slave  = d_latch(master, clk);  // open while CLK=1

    ComponentId Q = editor.add_component(ComponentKind::OutputPin);
    wire(slave, Q, 0);

    dff_input.push_back(D);
    dff_input.push_back(clk);
    dff_output.push_back(Q);
}
        
