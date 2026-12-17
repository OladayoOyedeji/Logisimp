/**
 * @file TruthTable.h
 * @brief Builds a circuit's truth table, simulating rows in parallel.
 */

#ifndef TRUTH_TABLE_H
#define TRUTH_TABLE_H

#include "Handles.h"
#include "LogicVector.h"

#include <cstdint>
#include <string>
#include <vector>

class Circuit;
class ProjectController;

/**
 * @brief One row of a truth table: an input combination and its outputs.
 */
struct TruthTableRow
{
    /// One value per input pin, in the circuit's input pin order.
    std::vector< LogicVector > inputs;

    /// One value per output pin, in the circuit's output pin order.
    std::vector< LogicVector > outputs;

    /// False if the simulation hit its evaluation limit (an oscillation).
    bool settled = true;
};

/**
 * @brief The full truth table of a circuit.
 *
 * Rows count up in binary. The first input pin holds the most significant
 * bits and, within a multi-bit pin, bit 0 is the least significant.
 */
struct TruthTable
{
    std::vector< std::string > input_names;  ///< Pin labels, or in0, in1, ...
    std::vector< std::string > output_names; ///< Pin labels, or out0, out1, ...
    std::vector< int > input_widths;         ///< Bit width of each input pin.
    std::vector< int > output_widths;        ///< Bit width of each output pin.
    std::vector< TruthTableRow > rows;       ///< 2^(total input bits) rows.
    unsigned threads_used = 1;               ///< Threads that computed the rows.
};

/// The most input bits a table may have: 2^20 rows, about a million.
constexpr int MAX_TRUTH_TABLE_INPUT_BITS = 20;

/**
 * @brief Computes the truth table of a circuit.
 *
 * Every row is simulated from a freshly reset circuit, so a row never
 * depends on the rows before it. A circuit that stores state, such as a
 * latch, shows UNKNOWN where it would hold its previous value.
 *
 * Rows are split into contiguous blocks, one per thread. Each thread owns
 * its own Simulator and CircuitState over the shared circuit, which is
 * only read, so the threads need no locks. The result does not depend on
 * the thread count.
 *
 * The circuit must not be edited while this runs. It blocks until done.
 *
 * @param circuit Circuit to tabulate.
 * @param threads Worker threads to use, or 0 for one per CPU core.
 *                Builds without thread support always use one.
 * @return The table, one row per input combination.
 * @throws std::invalid_argument If the circuit has more than
 *         MAX_TRUTH_TABLE_INPUT_BITS input bits.
 */
TruthTable generate_truth_table(const Circuit & circuit, unsigned threads = 0);

/**
 * @brief Computes the truth table of a project circuit by its ID.
 *
 * @throws std::invalid_argument If the ID does not name a circuit, or the
 *         circuit has too many input bits.
 * @see generate_truth_table(const Circuit &, unsigned)
 */
TruthTable generate_truth_table(const ProjectController & controller,
                                CircuitId circuit,
                                unsigned threads = 0);

/// Returns the total number of input bits of a circuit's input pins.
int truth_table_input_bits(const Circuit & circuit);

/// Formats a table as aligned text, one row per line.
std::string to_string(const TruthTable & table);

#endif // TRUTH_TABLE_H
