#include "TestMux.h"

TestMux::TestMux()
    : mux(logisim.add_circuit("Mutiplexor"))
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
    wire(s0, not0);
    wire(s1, not1);

    // and0 = i0 & !s1 & !s0   (select 00)
    wire(i0, and0);  wire(not1, and0);  wire(not0, and0);
    // and1 = i1 & !s1 &  s0   (select 01)
    wire(i1, and1);  wire(not1, and1);  wire(s0,   and1);
    // and2 = i2 &  s1 & !s0   (select 10)
    wire(i2, and2);  wire(s1,   and2);  wire(not0, and2);
    // and3 = i3 &  s1 &  s0   (select 11)
    wire(i3, and3);  wire(s1,   and3);  wire(s0,   and3);

    // OR tree
    wire(and0, or0); wire(and1, or0);
    wire(and2, or1); wire(and3, or1);
    wire(or0,  or2); wire(or1,  or2);

    // Output
    wire(or2, out0);
}
