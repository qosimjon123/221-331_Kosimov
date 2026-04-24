#include "minidex/Parser.hpp"
#include "minidex/Pipeline.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    // TODO: вызовите целевую функцию декодирования одной записи.
    // Эта обертка должна быть компактной и не зависеть от main().
    // (void)data;
    // (void)size;
    const minidex::ParseResult pr = minidex::decodeOneRecord(data, size);
    if (!pr.ok) {
        return 0;
    }
    (void)minidex::validateDocument(pr.document);
    if (pr.document.records.empty()) {
        return 0;
    }
    minidex::Options opts{};
    (void)minidex::buildReport(pr.document, opts);
    return 0;
}

int main(int argc, char **argv)
{
    std::vector<uint8_t> input;

    if (argc > 1) {
        std::ifstream file(argv[1], std::ios::binary);
        input.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    } else {
        input.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
    }

    return LLVMFuzzerTestOneInput(input.data(), input.size());
}
