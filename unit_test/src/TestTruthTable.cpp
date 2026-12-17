#include "TestTruthTable.h"

TestTruthTable::TestTruthTable()
    : fullAdder(logisim.add_circuit("Full Adder")),
      parity(logisim.add_circuit("Parity")),
      wide(logisim.add_circuit("Wide"))
{
    CircuitLayout layout;

    {
        EditorController editor(logisim, fullAdder, layout);
        ComponentId a   = editor.add_component(ComponentKind::InputPin);
        ComponentId b   = editor.add_component(ComponentKind::InputPin);
        ComponentId cin = editor.add_component(ComponentKind::InputPin);

        ComponentId x1   = editor.add_component(ComponentKind::XorGate);
        ComponentId x2   = editor.add_component(ComponentKind::XorGate);
        ComponentId and0 = editor.add_component(ComponentKind::AndGate);
        ComponentId and1 = editor.add_component(ComponentKind::AndGate);
        ComponentId or0  = editor.add_component(ComponentKind::OrGate);

        ComponentId sum  = editor.add_component(ComponentKind::OutputPin);
        ComponentId cout = editor.add_component(ComponentKind::OutputPin);

        wire(a,  x1, 0);    wire(b,   x1, 1);
        wire(x1, x2, 0);    wire(cin, x2, 1);
        wire(a,  and0, 0);  wire(b,   and0, 1);
        wire(x1, and1, 0);  wire(cin, and1, 1);
        wire(and0, or0, 0); wire(and1, or0, 1);
        wire(x2, sum, 0);   wire(or0, cout, 0);
    }

    {
        // Chains of 2-input gates: XOR of all inputs and AND of all inputs.
        EditorController editor(logisim, parity, layout);
        std::vector< ComponentId > in;
        for (int i = 0; i < 10; ++i)
            in.push_back(editor.add_component(ComponentKind::InputPin));

        ComponentId xorChain = in[0];
        ComponentId andChain = in[0];
        for (int i = 1; i < 10; ++i)
        {
            ComponentId x = editor.add_component(ComponentKind::XorGate);
            wire(xorChain, x, 0); wire(in[i], x, 1);
            xorChain = x;

            ComponentId g = editor.add_component(ComponentKind::AndGate);
            wire(andChain, g, 0); wire(in[i], g, 1);
            andChain = g;
        }

        ComponentId odd = editor.add_component(ComponentKind::OutputPin);
        ComponentId all = editor.add_component(ComponentKind::OutputPin);
        wire(xorChain, odd, 0);
        wire(andChain, all, 0);
    }

    {
        EditorController editor(logisim, wide, layout);
        for (int i = 0; i < MAX_TRUTH_TABLE_INPUT_BITS + 1; ++i)
            editor.add_component(ComponentKind::InputPin);
    }
}
