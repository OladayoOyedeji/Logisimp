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
