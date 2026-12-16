#include "TestHalfAdder.h"

TestHalfAdder::TestHalfAdder()
    : HA(logisim.add_circuit("Half Adder"))
{
    CircuitLayout layout;
    EditorController editor(logisim, HA, layout);

    ComponentId a = editor.add_component(ComponentKind::InputPin);
    ComponentId b = editor.add_component(ComponentKind::InputPin);
    ha_input.push_back(a);
    ha_input.push_back(b);

    ComponentId x   = editor.add_component(ComponentKind::XorGate);
    ComponentId and0 = editor.add_component(ComponentKind::AndGate);

    ComponentId sum   = editor.add_component(ComponentKind::OutputPin);
    ComponentId carry = editor.add_component(ComponentKind::OutputPin);
    ha_output.push_back(sum);
    ha_output.push_back(carry);
    
    wire(a, x);    wire(b, x);
    wire(a, and0); wire(b, and0);

    wire(x,    sum,   0);
    wire(and0, carry);
};
