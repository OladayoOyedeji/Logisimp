#include "TestSRLatch.h"

TestSRLatch::TestSRLatch()
    : sr(logisim.add_circuit("SR Latch"))
{
    CircuitLayout layout;
    EditorController editor(logisim, sr, layout);

    ComponentId S = editor.add_component(ComponentKind::InputPin);
    ComponentId R = editor.add_component(ComponentKind::InputPin);
    sr_input.push_back(S);
    sr_input.push_back(R);

    ComponentId nor_q  = editor.add_component(ComponentKind::NorGate);  // Q  = NOR(R, Qn)
    ComponentId nor_qn = editor.add_component(ComponentKind::NorGate);  // Qn = NOR(S, Q)

    ComponentId Q  = editor.add_component(ComponentKind::OutputPin);
    ComponentId Qn = editor.add_component(ComponentKind::OutputPin);
    sr_output.push_back(Q);
    sr_output.push_back(Qn);

    wire(R, nor_q, 0);       wire(nor_qn, nor_q, 1);
    wire(S, nor_qn, 0);      wire(nor_q,  nor_qn, 1);

    wire(nor_q, Q, 0);
    wire(nor_qn, Qn, 0);
}
