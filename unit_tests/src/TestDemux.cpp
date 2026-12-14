#include "TestDemux.h"

TestDemux::TestDemux()
{
    CircuitLayout layout;
    EditorController editor(Logisim, demux, layout);
    auto wire = make_wire(editor);

    ComponentId d  = editor.add_component(ComponentKind::InputPin);
    ComponentId s0 = editor.add_component(ComponentKind::InputPin);
    ComponentId s1 = editor.add_component(ComponentKind::InputPin);

    ComponentId not0 = editor.add_component(ComponentKind::NotGate);
    ComponentId not1 = editor.add_component(ComponentKind::NotGate);

    ComponentId and0 = editor.add_component(ComponentKind::AndGate);
    ComponentId and1 = editor.add_component(ComponentKind::AndGate);
    ComponentId and2 = editor.add_component(ComponentKind::AndGate);
    ComponentId and3 = editor.add_component(ComponentKind::AndGate);

    ComponentId y0 = editor.add_component(ComponentKind::OutputPin);
    ComponentId y1 = editor.add_component(ComponentKind::OutputPin);
    ComponentId y2 = editor.add_component(ComponentKind::OutputPin);
    ComponentId y3 = editor.add_component(ComponentKind::OutputPin);

    wire(s0, not0);
    wire(s1, not1);

    wire(d, and0); wire(not1, and0); wire(not0, and0);  // 00
    wire(d, and1); wire(not1, and1); wire(s0,   and1);  // 01
    wire(d, and2); wire(s1,   and2); wire(not0, and2;  // 10
                                          wire(d, and3); wire(s1,   and3); wire(s0,   and3);  // 11

                                          wire(and0, y0); wire(and1, y1);
                                          wire(and2, y2); wire(and3, y3);
                                          }
    
};
