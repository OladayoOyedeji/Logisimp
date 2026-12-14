#include "../backend/include/ProjectController.h"
#include "../backend/include/EditorController.h"
#include <limits.h>
#include "gtest/gtest.h"

#define wire(from, to, idx)                                         \
    editor.connect_ports(editor.output_port(from),              \
                         editor.input_port(to, idx))                \

std::vector<LogicValue> to_vector(long long int databits, size_t size)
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
