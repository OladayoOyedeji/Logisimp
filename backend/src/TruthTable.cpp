/**
 * @file TruthTable.cpp
 * @brief Builds a circuit's truth table, simulating rows in parallel.
 */

#include "TruthTable.h"

#include "Circuit.h"
#include "CircuitState.h"
#include "LogicValue.h"
#include "Pin.h"
#include "ProjectController.h"
#include "Simulator.h"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <stdexcept>
#include <thread>

// The single-threaded WebAssembly build has no threads to start.
#if defined(__EMSCRIPTEN__) && !defined(__EMSCRIPTEN_PTHREADS__)
#define LOGISIMP_NO_THREADS 1
#endif

namespace
{
    /// Below this many rows per thread, starting threads costs more than it saves.
    constexpr std::size_t MIN_ROWS_PER_THREAD = 64;

    std::string pin_name(const Pin & pin, const char * prefix, std::size_t index)
    {
        std::string label = pin.label();
        return label.empty() ? prefix + std::to_string(index) : label;
    }

    /// Writes the input values of row number @p row into @p inputs.
    void decode_row(std::uint64_t row,
                    const std::vector< int > & widths,
                    std::vector< LogicVector > & inputs)
    {
        // The last pin holds the least significant bits.
        for (std::size_t p = widths.size(); p-- > 0;)
        {
            LogicVector & value = inputs[p];
            for (int bit = 0; bit < widths[p]; ++bit)
            {
                value[bit] = (row & 1) ? HIGH : LOW;
                row >>= 1;
            }
        }
    }

    /**
     * @brief Simulates rows [first, last) on a private state and simulator.
     *
     * Only reads the circuit, and only writes rows in its own range, so
     * several of these can run at once on the same circuit and table.
     */
    void simulate_rows(const Circuit & circuit,
                       std::vector< TruthTableRow > & rows,
                       const std::vector< int > & input_widths,
                       std::size_t first,
                       std::size_t last)
    {
        const std::vector< Pin * > & input_pins = circuit.input_pins();
        const std::vector< Pin * > & output_pins = circuit.output_pins();

        Simulator simulator;
        CircuitState state(circuit);

        for (std::size_t r = first; r < last; ++r)
        {
            TruthTableRow & row = rows[r];

            row.inputs.reserve(input_pins.size());
            for (int width : input_widths)
                row.inputs.emplace_back(width, LOW);

            decode_row(r, input_widths, row.inputs);

            // Start every row from a fresh circuit, so rows are independent
            // and the table does not depend on how rows are split up.
            bool settled = state.reset(simulator);

            for (std::size_t p = 0; p < input_pins.size(); ++p)
                input_pins[p]->set(row.inputs[p], simulator, state);

            settled = simulator.run() && settled;

            row.outputs.reserve(output_pins.size());
            for (const Pin * pin : output_pins)
                row.outputs.push_back(pin->value(state));

            row.settled = settled;
        }
    }

    unsigned choose_thread_count(unsigned requested, std::size_t rows)
    {
#ifdef LOGISIMP_NO_THREADS
        (void) requested;
        (void) rows;
        return 1;
#else
        unsigned threads = requested;
        if (threads == 0)
            threads = std::max(1u, std::thread::hardware_concurrency());

        std::size_t useful = std::max< std::size_t >(1, rows / MIN_ROWS_PER_THREAD);
        return unsigned(std::min< std::size_t >(threads, useful));
#endif
    }
}

int truth_table_input_bits(const Circuit & circuit)
{
    int bits = 0;
    for (const Pin * pin : circuit.input_pins())
        bits += pin->width();
    return bits;
}

TruthTable generate_truth_table(const Circuit & circuit, unsigned threads)
{
    int bits = truth_table_input_bits(circuit);
    if (bits > MAX_TRUTH_TABLE_INPUT_BITS)
    {
        throw std::invalid_argument(
            "Circuit has " + std::to_string(bits) + " input bits; a truth table allows at most "
            + std::to_string(MAX_TRUTH_TABLE_INPUT_BITS));
    }

    TruthTable table;

    const std::vector< Pin * > & input_pins = circuit.input_pins();
    const std::vector< Pin * > & output_pins = circuit.output_pins();

    for (std::size_t i = 0; i < input_pins.size(); ++i)
    {
        table.input_names.push_back(pin_name(*input_pins[i], "in", i));
        table.input_widths.push_back(input_pins[i]->width());
    }
    for (std::size_t i = 0; i < output_pins.size(); ++i)
    {
        table.output_names.push_back(pin_name(*output_pins[i], "out", i));
        table.output_widths.push_back(output_pins[i]->width());
    }

    std::size_t row_count = std::size_t(1) << bits;
    table.rows.resize(row_count);

    unsigned worker_count = choose_thread_count(threads, row_count);
    table.threads_used = worker_count;
    if (worker_count <= 1)
    {
        simulate_rows(circuit, table.rows, table.input_widths, 0, row_count);
        return table;
    }

#ifndef LOGISIMP_NO_THREADS
    // Contiguous blocks, sized to differ by at most one row.
    std::vector< std::thread > workers;
    std::vector< std::exception_ptr > errors(worker_count);
    workers.reserve(worker_count);

    std::size_t block = row_count / worker_count;
    std::size_t extra = row_count % worker_count;
    std::size_t first = 0;

    for (unsigned w = 0; w < worker_count; ++w)
    {
        std::size_t last = first + block + (w < extra ? 1 : 0);
        workers.emplace_back([&, w, first, last]()
        {
            try
            {
                simulate_rows(circuit, table.rows, table.input_widths, first, last);
            }
            catch (...)
            {
                errors[w] = std::current_exception();
            }
        });
        first = last;
    }

    for (std::thread & worker : workers)
        worker.join();

    for (const std::exception_ptr & error : errors)
    {
        if (error)
            std::rethrow_exception(error);
    }
#endif

    return table;
}

TruthTable generate_truth_table(const ProjectController & controller,
                                CircuitId circuit,
                                unsigned threads)
{
    for (const Circuit * candidate : controller.circuits())
    {
        if (candidate->id() == circuit)
            return generate_truth_table(*candidate, threads);
    }

    throw std::invalid_argument("Circuit ID does not belong to this project");
}

namespace
{
    /// Most significant bit first, as people read binary numbers.
    std::string bits_text(const LogicVector & value)
    {
        std::string text;
        for (int bit = value.width(); bit-- > 0;)
            text += to_string(value[bit]);
        return text;
    }
}

std::string to_string(const TruthTable & table)
{
    std::vector< std::string > headers = table.input_names;
    headers.insert(headers.end(), table.output_names.begin(), table.output_names.end());

    std::vector< int > widths = table.input_widths;
    widths.insert(widths.end(), table.output_widths.begin(), table.output_widths.end());

    std::vector< std::size_t > columns(headers.size());
    for (std::size_t c = 0; c < headers.size(); ++c)
        columns[c] = std::max< std::size_t >(headers[c].size(), std::size_t(widths[c]));

    std::size_t inputs = table.input_names.size();
    auto pad = [](const std::string & text, std::size_t width)
    {
        return text + std::string(width - text.size(), ' ');
    };

    std::string out;
    for (std::size_t c = 0; c < headers.size(); ++c)
    {
        out += (c == inputs && c != 0) ? " | " : (c == 0 ? "" : " ");
        out += pad(headers[c], columns[c]);
    }
    out += '\n';

    for (const TruthTableRow & row : table.rows)
    {
        for (std::size_t c = 0; c < headers.size(); ++c)
        {
            const LogicVector & value = c < inputs ? row.inputs[c] : row.outputs[c - inputs];
            out += (c == inputs && c != 0) ? " | " : (c == 0 ? "" : " ");
            out += pad(bits_text(value), columns[c]);
        }
        if (!row.settled)
            out += "  (did not settle)";
        out += '\n';
    }

    return out;
}
