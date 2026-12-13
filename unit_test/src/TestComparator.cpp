#include "TestComparator.h"

TestComparator::TestComparator()
    : cmp(logisim.add_circuit("Comparator"))
{
    CircuitLayout layout;
    EditorController editor(logisim, cmp, layout);

    ComponentId a = editor.add_component(ComponentKind::InputPin);
    ComponentId b = editor.add_component(ComponentKind::InputPin);
    cmp_input.push_back(a);
    cmp_input.push_back(b);

    ComponentId nota = editor.add_component(ComponentKind::NotGate);
    ComponentId notb = editor.add_component(ComponentKind::NotGate);
    ComponentId xr   = editor.add_component(ComponentKind::XorGate);
    ComponentId noteq = editor.add_component(ComponentKind::NotGate);
    ComponentId and_lt = editor.add_component(ComponentKind::AndGate);  // !a & b
    ComponentId and_gt = editor.add_component(ComponentKind::AndGate);  // a & !b

    ComponentId lt = editor.add_component(ComponentKind::OutputPin);
    ComponentId eq = editor.add_component(ComponentKind::OutputPin);
    ComponentId gt = editor.add_component(ComponentKind::OutputPin);
    
    cmp_output.push_back(lt);
    cmp_output.push_back(eq);
    cmp_output.push_back(gt);

    wire(a, nota, 0);  wire(b, notb, 0);
    wire(a, xr, 0);    wire(b, xr, 1);
    wire(xr, noteq, 0);

    wire(nota, and_lt, 0); wire(b,    and_lt, 1);
    wire(a,    and_gt, 0); wire(notb, and_gt, 1);

    wire(and_lt, lt, 0);
    wire(noteq,  eq, 0);
    wire(and_gt, gt, 0);
};
