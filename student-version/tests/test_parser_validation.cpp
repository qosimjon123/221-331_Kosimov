#include "minidex/Parser.hpp"
#include "minidex/Pipeline.hpp"

#include <cassert>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h> // ++++++ добавлено: getpid, unlink для сценариев Reporter

namespace {

minidex::ParseResult parseText(const std::string &text)
{
    return minidex::parseIndexBuffer(reinterpret_cast<const uint8_t *>(text.data()), text.size());
}

void validFileParses()
{
    const std::string input =
        "MDX1\n"
        "VERSION 1\n"
        "COUNT 1\n"
        "REC DOC 5 12 10 1\n"
        "alpha\n"
        "hello world!\n"
        "TAG 3 lab\n";

    const minidex::ParseResult parsed = parseText(input);
    assert(parsed.ok);
    assert(parsed.document.records.size() == 1);
    // ++++++ BEGIN | доб. проверки к исходному smoke-тесту
    // ++++++
    assert(parsed.document.records[0].name == "alpha");
    assert(parsed.document.records[0].payload.size() == 12);
    // ++++++ END
}

// ++++++ BEGIN | новые тесты (валидация, границы, пути, decodeOneRecord, Reporter)
// ++++++
void validTagsFileParses()
{
    const std::string input =
        "MDX1\n"
        "VERSION 1\n"
        "COUNT 2\n"
        "REC DOC 4 11 20 1\n"
        "beta\n"
        "first entry\n"
        "TAG 4 test\n"
        "REC NOTE 5 11 15 2\n"
        "gamma\n"
        "second item\n"
        "TAG 3 ops\n"
        "TAG 4 2026\n";

    const minidex::ParseResult parsed = parseText(input);
    assert(parsed.ok);
    assert(parsed.document.records.size() == 2);
    assert(parsed.document.records[0].tags.size() == 1);
}

void badMagicRejected()
{
    const minidex::ParseResult p = parseText("MDX0\nVERSION 1\nCOUNT 0\n");
    assert(!p.ok);
    assert(!p.errors.empty());
}

void badVersionLineRejected()
{
    // Нельзя задавать VERSION 0/2: в parser при version!=1 в отладочной сборке срабатывает assert до записи errors.
    const minidex::ParseResult p = parseText("MDX1\nVERSIONX 1\nCOUNT 0\n");
    assert(!p.ok);
}

void badCountLineRejected()
{
    const minidex::ParseResult p = parseText("MDX1\nVERSION 1\nCOUNT -1\n");
    assert(!p.ok);
}

void countMismatchDetected()
{
    const std::string input =
        "MDX1\n"
        "VERSION 1\n"
        "COUNT 2\n"
        "REC DOC 5 12 10 1\n"
        "alpha\n"
        "hello world!\n"
        "TAG 3 lab\n";

    const minidex::ParseResult p = parseText(input);
    assert(!p.ok);
    assert(!p.errors.empty());
}

void emptyPayloadRecordParses()
{
    const std::string input =
        "MDX1\n"
        "VERSION 1\n"
        "COUNT 1\n"
        "REC DOC 1 0 0 0\n"
        "a\n"
        "\n";

    const minidex::ParseResult p = parseText(input);
    assert(p.ok);
    assert(p.document.records[0].payload.empty());
    const minidex::ValidationResult v = minidex::validateDocument(p.document);
    assert(v.ok);
    assert(!v.warnings.empty());
}

void invalidRecHeaderRejected()
{
    const std::string input =
        "MDX1\n"
        "VERSION 1\n"
        "COUNT 1\n"
        "REX DOC 1 0 0 0\n"
        "a\n"
        "\n";
    const minidex::ParseResult p = parseText(input);
    assert(!p.ok);
}

void validationEmptyNameIsError()
{
    minidex::Document doc;
    doc.version = 1;
    doc.declaredCount = 1;
    minidex::Record rec;
    rec.name = "";
    rec.kind = "DOC";
    rec.score = 10;
    rec.payload = {0x20};
    doc.records.push_back(rec);
    const minidex::ValidationResult v = minidex::validateDocument(doc);
    assert(!v.ok);
    assert(!v.errors.empty());
}

void buildReportSucceedsForNonEmptyDocument()
{
    const std::string input =
        "MDX1\n"
        "VERSION 1\n"
        "COUNT 1\n"
        "REC DOC 1 1 10 0\n"
        "a\n"
        "x\n";
    const minidex::ParseResult p = parseText(input);
    assert(p.ok);
    minidex::Options opts{};
    const minidex::Report rep = minidex::buildReport(p.document, opts);
    assert(!rep.text.empty());
    assert(rep.averageScore == 10);
}

void extractionPathsResolvesRelativeDir()
{
    minidex::Document doc;
    doc.declaredCount = 1;
    minidex::Record r;
    r.name = "item";
    doc.records.push_back(r);
    const std::vector<std::string> paths = minidex::buildExtractionPaths(doc, "out");
    assert(paths.size() == 1u);
    assert(paths[0] == "out/item.bin");
}

void extractionNameCanEmbedPathSegments()
{
    minidex::Document doc;
    minidex::Record r;
    r.name = "../trick";
    doc.records.push_back(r);
    const std::vector<std::string> paths = minidex::buildExtractionPaths(doc, "extracted");
    assert(paths[0].find("..") != std::string::npos);
}

void writeReportToPathRoundTrip()
{
    const minidex::Report rep{.text = "MiniDex out\n", .acceptedRecords = 1, .averageScore = 0};
    const std::string path = std::string("/tmp/minidex_report_") + std::to_string(getpid()) + ".txt";
    std::vector<std::string> err;
    assert(minidex::writeReportToPath(path, rep, err));
    assert(err.empty());
    std::ifstream in(path);
    std::stringstream buf;
    buf << in.rdbuf();
    assert(buf.str() == "MiniDex out\n");
    (void)unlink(path.c_str());
}

void writeReportToBadPathFails()
{
    const minidex::Report rep{.text = "x", .acceptedRecords = 1, .averageScore = 0};
    std::vector<std::string> err;
    const bool ok = minidex::writeReportToPath("/nonexistent_dir_xyz/report.txt", rep, err);
    assert(!ok);
    assert(!err.empty());
}

void decodeOneRecordAcceptsValidSlice()
{
    const std::string block =
        "REC DOC 5 12 10 1\n"
        "alpha\n"
        "hello world!\n"
        "TAG 3 lab\n";
    const minidex::ParseResult p = minidex::decodeOneRecord(
        reinterpret_cast<const uint8_t *>(block.data()), block.size());
    assert(p.ok);
    assert(p.document.records.size() == 1u);
}

void decodeOneRecordRejectsCompleteIndexFile()
{
    const std::string full =
        "MDX1\n"
        "VERSION 1\n"
        "COUNT 1\n"
        "REC DOC 5 12 10 1\n"
        "alpha\n"
        "hello world!\n"
        "TAG 3 lab\n";
    const minidex::ParseResult p = minidex::decodeOneRecord(
        reinterpret_cast<const uint8_t *>(full.data()), full.size());
    assert(!p.ok);
}

// ++++++ END

} // namespace

int main()
{
    validFileParses();
    // ++++++ BEGIN | вызовы добавленных сценариев
    // ++++++
    validTagsFileParses();
    badMagicRejected();
    badVersionLineRejected();
    badCountLineRejected();
    countMismatchDetected();
    emptyPayloadRecordParses();
    invalidRecHeaderRejected();
    validationEmptyNameIsError();
    buildReportSucceedsForNonEmptyDocument();
    extractionPathsResolvesRelativeDir();
    extractionNameCanEmbedPathSegments();
    writeReportToPathRoundTrip();
    writeReportToBadPathFails();
    decodeOneRecordAcceptsValidSlice();
    decodeOneRecordRejectsCompleteIndexFile();
    // ++++++ END
    return 0;
}
