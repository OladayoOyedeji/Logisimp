#pragma once
#ifndef TRUTHTABLE_H
#define TRUTHTABLE_H

#include <functional>
#include <memory>
#include <thread>
#include <vector>

#include "ProjectController.h"
#include "EditorController.h"
#include "CircuitLayout.h"

// One simulation "slot": a circuit, its editor, its pins, one input row.
class TCB
{
public:
    TCB(ProjectController& p, CircuitId cir)
        : project(p), circ(cir), c(), e(p, circ, c)
    {}

    TCB(const TCB&) = delete;
    TCB& operator=(const TCB&) = delete;

    void set_inputs(long long value);

    ProjectController& project;
    CircuitId circ;
    CircuitLayout c;                 // must be declared before e
    EditorController e;
    std::vector<ComponentId> inputs;
    std::vector<ComponentId> outputs;
    long long inputs_values  = 0;
    long long outputs_values = 0;
};

// One worker thread. It owns its own ProjectController, so no two
// threads ever touch the same project.
class Thread
{
public:
    Thread() = default;
    Thread(const Thread&) = delete;
    Thread& operator=(const Thread&) = delete;
    ~Thread() { join(); }

    ProjectController project;       // declared first: destroyed last

    void add(std::unique_ptr<TCB> t) { threads.push_back(std::move(t)); }
    void start() { worker = std::thread([this] { run_thread(); }); }
    void join()  { if (worker.joinable()) worker.join(); }

    std::vector<std::unique_ptr<TCB>> threads;

private:
    void run_thread();
    std::thread worker;
};

class ThreadPool
{
public:
    ThreadPool() = default;
    static constexpr size_t kThreads = 4;
    Thread process_thread[kThreads];
};

// Computes the full truth table of a circuit using the thread pool.
class TruthTable
{
public:
    // Builds the circuit inside the given project and returns a TCB
    // with `inputs` and `outputs` filled in (same code as your test constructors).
    using Factory = std::function<std::unique_ptr<TCB>(ProjectController&)>;

    TruthTable(Factory factory, size_t input_count);

    void compute();                              // runs everything, blocks until done

    size_t rows() const { return table.size(); }
    long long output(long long input) const { return table[input]; }

private:
    Factory factory;
    size_t input_count;
    ThreadPool pool;
    std::vector<long long> table;                // table[input] = packed outputs
};
#endif
