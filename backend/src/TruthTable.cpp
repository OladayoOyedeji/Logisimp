#include "TruthTable.h"

void TCB::set_inputs(long long value)
{
    inputs_values = value;
    for (size_t i = 0; i < inputs.size(); ++i)
    {
        bool v = static_cast<bool>((value >> i) & 1);
        e.set_input(inputs[i], v);   // bit 0 = first input
        
    }
}

void Thread::run_thread()
{
    for (auto& t : threads)
    {
        t->e.run_simulation();

        long long out = 0;
        for (size_t j = 0; j < t->outputs.size(); ++j)
            if (t->e.value(t->outputs[j])[0])
                out |= (1LL << j);                   // bit j = output j

        t->outputs_values = out;
    }
}

TruthTable::TruthTable(Factory f, size_t n)
    : factory(std::move(f)), input_count(n), table(size_t{1} << n, 0)
{}

void TruthTable::compute()
{
    const size_t total = size_t{1} << input_count;
    std::vector<TCB*> row_ptr(total);

    // Build everything on this thread BEFORE any worker starts.
    for (size_t row = 0; row < total; ++row)
    {
        Thread& th = pool.process_thread[row % ThreadPool::kThreads];
        auto tcb = factory(th.project);       // builds the circuit in that thread's project
        tcb->set_inputs(static_cast<long long>(row));
        row_ptr[row] = tcb.get();
        th.add(std::move(tcb));
    }

    for (auto& th : pool.process_thread) th.start();
    for (auto& th : pool.process_thread) th.join();

    for (size_t row = 0; row < total; ++row)
        table[row] = row_ptr[row]->outputs_values;
}
