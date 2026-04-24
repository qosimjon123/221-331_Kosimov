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
    // TODO: вызовите целевую функцию парсинга для полного MDX-документа.
    // // Подумайте, нужно ли дополнительно вызывать валидацию или построение отчета.
    // (void)data;
    // (void)size;
    const minidex::ParseResult pr = minidex::parseIndexBuffer(data, size);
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
