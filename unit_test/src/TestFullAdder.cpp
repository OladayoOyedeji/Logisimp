#include "TestFullAdder.h"

TestFullAdder::TestFullAdder()
    : FA(logisim.add_circuit("Full Adder"))
{
    CircuitLayout layout;
    EditorController editor(logisim, FA, layout);

    // ADAPT THE BODY to your real connect API
    auto wire = [&](ComponentId from, ComponentId to, int idx = 0)
    {
        editor.connect_ports(editor.output_port(from),
                             editor.input_port(to, idx));
    };

    ComponentId a   = editor.add_component(ComponentKind::InputPin);
    ComponentId b   = editor.add_component(ComponentKind::InputPin);
    ComponentId cin = editor.add_component(ComponentKind::InputPin);
    fa_input.push_back(a);
    fa_input.push_back(b);
    fa_input.push_back(cin);

    ComponentId x1   = editor.add_component(ComponentKind::XorGate);  // a ^ b
    ComponentId x2   = editor.add_component(ComponentKind::XorGate);  // x1 ^ cin
    ComponentId and0 = editor.add_component(ComponentKind::AndGate);  // a & b
    ComponentId and1 = editor.add_component(ComponentKind::AndGate);  // x1 & cin
    ComponentId or0  = editor.add_component(ComponentKind::OrGate);   // cout

    ComponentId sum  = editor.add_component(ComponentKind::OutputPin);
    ComponentId cout_pin = editor.add_component(ComponentKind::OutputPin);
    fa_output.push_back(sum);
    fa_output.push_back(cout_pin);

    wire(a,  x1, 0);   wire(b,   x1, 1);
    wire(x1, x2, 0);   wire(cin, x2, 1);
    wire(a,  and0, 0); wire(b,   and0, 1);
    wire(x1, and1, 0); wire(cin, and1, 1);
    wire(and0, or0, 0); wire(and1, or0, 1);

    wire(x2,  sum, 0);
    wire(or0, cout_pin, 0);
}
