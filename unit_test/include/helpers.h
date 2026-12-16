#ifndef HELPERS_H
#define HELPERS_H

#include "ProjectController.h"
#include "EditorController.h"
#include "TruthTable.h"
#include <limits.h>
#include "gtest/gtest.h"

#define wire(from, to, idx)                                         \
    editor.connect_ports(editor.output_port(from),              \
                         editor.input_port(to, idx))                \

static std::vector<LogicValue> to_vector(long long int databits, size_t size)
{
    std::vector<LogicValue> vec;
    for (int i = 0; i < size; ++i)
    {
        LogicValue v = ((databits & 1) ? HIGH : LOW);
        databits >>= 1;
        vec.push_back(v);
    }

    return vec;
}

static std::unique_ptr<TCB> build_full_adder(ProjectController& project)
{
    static std::atomic<int> counter{0};
    CircuitId id = project.add_circuit("FA" + std::to_string(counter++));
    auto tcb = std::make_unique<TCB>(project, id);
    EditorController& editor = tcb->e;

    // ADAPT THE BODY to your real connect API
    auto wire = [&](ComponentId from, ComponentId to, int idx = 0)
    {
        editor.connect_ports(editor.output_port(from),
                             editor.input_port(to, idx));
    };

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

    tcb->inputs  = {a, b, cin};
    tcb->outputs = {sum, cout};
    return tcb;
}
#endif
