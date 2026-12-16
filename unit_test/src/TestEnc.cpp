#include "TestEnc.h"

TestEncoder::TestEncoder()
    : enc(logisim.add_circuit("Encoder"))
{
    CircuitLayout layout;
    EditorController editor(logisim, enc, layout);

    ComponentId i0 = editor.add_component(ComponentKind::InputPin);
    ComponentId i1 = editor.add_component(ComponentKind::InputPin);
    ComponentId i2 = editor.add_component(ComponentKind::InputPin);
    ComponentId i3 = editor.add_component(ComponentKind::InputPin);
    enc_input.push_back(i0);
    enc_input.push_back(i1);
    enc_input.push_back(i2);
    enc_input.push_back(i3);

    ComponentId or0 = editor.add_component(ComponentKind::OrGate);  // o0 = i1 | i3
    ComponentId or1 = editor.add_component(ComponentKind::OrGate);  // o1 = i2 | i3

    ComponentId o0 = editor.add_component(ComponentKind::OutputPin);
    ComponentId o1 = editor.add_component(ComponentKind::OutputPin);
    enc_output.push_back(o0);
    enc_output.push_back(o1);
    
    wire(i1, or0, 0); wire(i3, or0, 1);
    wire(i2, or1, 0); wire(i3, or1, 1);

    wire(or0, o0, 0);
    wire(or1, o1, 0);
    (void)i0;   // unused by design
}
