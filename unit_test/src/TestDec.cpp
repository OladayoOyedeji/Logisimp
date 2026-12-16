#include "TestDec.h"

TestDec::TestDec()
    : dec(logisim.add_circuit("Decoder"))
{
    CircuitLayout layout;
    EditorController editor(logisim, dec, layout);

    ComponentId a0 = editor.add_component(ComponentKind::InputPin, {0, 0});
    ComponentId a1 = editor.add_component(ComponentKind::InputPin, {0, 0});
    dec_input.push_back(a0);
    dec_input.push_back(a1);

    ComponentId not0 = editor.add_component(ComponentKind::NotGate, {0, 0});
    ComponentId not1 = editor.add_component(ComponentKind::NotGate, {0, 0});

    ComponentId and0 = editor.add_component(ComponentKind::AndGate, {0, 0});
    ComponentId and1 = editor.add_component(ComponentKind::AndGate, {0, 0});
    ComponentId and2 = editor.add_component(ComponentKind::AndGate, {0, 0});
    ComponentId and3 = editor.add_component(ComponentKind::AndGate, {0, 0});

    ComponentId y0 = editor.add_component(ComponentKind::OutputPin, {0, 0});
    ComponentId y1 = editor.add_component(ComponentKind::OutputPin, {0, 0});
    ComponentId y2 = editor.add_component(ComponentKind::OutputPin, {0, 0});
    ComponentId y3 = editor.add_component(ComponentKind::OutputPin, {0, 0});
    
    dec_output.push_back(y0);
    dec_output.push_back(y1);
    dec_output.push_back(y2);
    dec_output.push_back(y3);

    wire(a0, not0, 0);
    wire(a1, not1, 0);

    wire(not1, and0, 0); wire(not0, and0, 1);   // 00
    wire(not1, and1, 0); wire(a0,   and1, 1);   // 01
    wire(a1,   and2, 0); wire(not0, and2, 1);   // 10
    wire(a1,   and3, 0); wire(a0,   and3, 1);   // 11

    wire(and0, y0, 0); wire(and1, y1, 0);
    wire(and2, y2, 0); wire(and3, y3, 0);
}
