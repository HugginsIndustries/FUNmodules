// Unit tests for the Scala .scl parser (src/core/ScalaParser): the golden files in tests/scala/ and
// each edge case of the format, from strings.
#include "../src/core/ScalaParser.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifndef PQ_SCALA_FILES
#error "PQ_SCALA_FILES must name the folder of the .scl golden files"
#endif

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) { std::fprintf(stderr, "  Scala parser test failed: %s\n", what.c_str()); ++failures; }
}

using hi::dsp::ScalaError;
using hi::dsp::ScalaParse;

double ratioCents(double n, double d) { return 1200.0 * std::log2(n / d); }

std::string readFile(const std::string& name) {
    std::ifstream in(std::string(PQ_SCALA_FILES) + "/" + name, std::ios::binary);
    check(in.good(), "golden file " + name + " opens");
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// The text parses to a table of these notes and period, each within `tol` cents, that holds the
// invariants and allows every note.
void expectTable(const std::string& text, const std::vector<double>& notes, double period, const std::string& what,
                 double tol = 1e-9) {
    const ScalaParse r = hi::dsp::parseScala(text);
    if (!r.ok()) {
        check(false, what + " parses, but was rejected on line " + std::to_string(r.line) + ": " + r.reason);
        return;
    }
    check(r.reason.empty(), what + " has no error reason");
    const hi::dsp::TuningTable& t = r.table;
    bool same = t.offsets.size() == notes.size();
    for (size_t i = 0; same && i < notes.size(); ++i) same = std::fabs(t.offsets[i] - notes[i]) <= tol;
    check(same, what + " has its notes");
    check(std::fabs(t.periodCents - period) <= tol, what + " has its period");
    check(t.periodOct == (float)(t.periodCents / 1200.0), what + " has its period in octaves");
    check(hi::dsp::checkTable(t) == nullptr, what + " holds the table's invariants");
    bool all = true;
    for (uint8_t a : t.allowed) all = all && a;
    check(all, what + " allows every note");
}

// The text is rejected with this error on this line, with a reason.
void expectError(const std::string& text, ScalaError error, int line, const std::string& what) {
    const ScalaParse r = hi::dsp::parseScala(text);
    check(r.error == error, what + " gives its error, not " + std::to_string((int)r.error));
    check(r.line == line, what + " is on line " + std::to_string(line) + ", not " + std::to_string(r.line));
    check(!r.reason.empty(), what + " has a reason");
}

std::string nameOf(const std::string& text) { return hi::dsp::parseScala(text).table.name; }

// Whether s is valid UTF-8: each lead byte followed by as many continuation bytes as it says.
bool validUtf8(const std::string& s) {
    for (size_t i = 0; i < s.size();) {
        const unsigned char c = (unsigned char)s[i];
        const int more = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
        if (more < 0 || i + (size_t)more >= s.size()) return false;
        for (int k = 1; k <= more; ++k)
            if (((unsigned char)s[i + (size_t)k] & 0xC0) != 0x80) return false;
        i += 1 + (size_t)more;
    }
    return true;
}

// Each golden file parses to its expected table or error.
void testGoldenFiles() {
    const std::string major = readFile("12-tet-major.scl");
    expectTable(major, {0, 200, 400, 500, 700, 900, 1100}, 1200, "12-tet-major.scl");
    check(nameOf(major) == "Major scale in 12-tone equal temperament", "12-tet-major.scl's description is its name");

    std::vector<double> edo19;
    for (int i = 0; i < 19; ++i) edo19.push_back(1200.0 * i / 19.0);
    expectTable(readFile("19-edo.scl"), edo19, 1200, "19-edo.scl", 1e-5);

    std::vector<double> just = {0};
    for (const auto& r : std::vector<std::pair<int, int>>{{9, 8}, {5, 4}, {4, 3}, {3, 2}, {5, 3}, {15, 8}})
        just.push_back(ratioCents(r.first, r.second));
    expectTable(readFile("just-major.scl"), just, 1200, "just-major.scl");

    std::vector<double> bp = {0};
    for (const auto& r : std::vector<std::pair<int, int>>{{27, 25}, {25, 21}, {9, 7}, {7, 5}, {75, 49}, {5, 3}, {9, 5},
                                                          {49, 25}, {15, 7}, {7, 3}, {63, 25}, {25, 9}})
        bp.push_back(ratioCents(r.first, r.second));
    expectTable(readFile("bohlen-pierce.scl"), bp, ratioCents(3, 1), "bohlen-pierce.scl");

    expectError(readFile("descending.scl"), ScalaError::Descending, 7, "descending.scl");
    expectError(readFile("missing-notes.scl"), ScalaError::MissingNotes, 4, "missing-notes.scl");
    expectError(readFile("zero-denominator.scl"), ScalaError::ZeroDenominator, 7, "zero-denominator.scl");
    expectError(readFile("not-a-number.scl"), ScalaError::BadValue, 7, "not-a-number.scl");

    const std::string latin1 = readFile("latin1-description.scl");
    expectTable(latin1, {0, ratioCents(5, 4)}, 1200, "latin1-description.scl");
    check(nameOf(latin1) == "Gr\xC3\xA9try's major third, in Latin-1", "latin1-description.scl's Latin-1 description is read as UTF-8");
    const std::string empty = readFile("no-description.scl");
    expectTable(empty, {0, ratioCents(3, 2)}, 1200, "no-description.scl");
    check(nameOf(empty).empty(), "no-description.scl's empty description gives an empty name");
}

// Text that isn't valid UTF-8 is read as Latin-1, the Scala archive's character set, so the name and the reasons
// are always UTF-8; valid UTF-8 is read as it is.
void testCharacterSet() {
    check(nameOf("Caf\xE9 \xB5\n 1\n 2/1\n") == "Caf\xC3\xA9 \xC2\xB5", "a Latin-1 description is converted to UTF-8");
    check(nameOf("Caf\xC3\xA9 \xE2\x82\xAC\n 1\n 2/1\n") == "Caf\xC3\xA9 \xE2\x82\xAC", "a UTF-8 description is kept as it is");
    check(nameOf("\xEF\xBB\xBF" "Caf\xC3\xA9\n 1\n 2/1\n") == "Caf\xC3\xA9", "a UTF-8 file's BOM is still dropped");
    // Bytes that aren't UTF-8: a lone continuation byte, a cut-off sequence, an overlong form and a surrogate
    for (const char* bytes : {"\x80", "\xC3", "\xC0\xAF", "\xED\xA0\x80"}) {
        std::string latin1;
        for (const char* b = bytes; *b; ++b) {
            const unsigned char c = (unsigned char)*b;
            latin1 += c < 0x80 ? std::string(1, (char)c) : std::string{(char)(0xC0 | (c >> 6)), (char)(0x80 | (c & 0x3F))};
        }
        check(nameOf(std::string("X") + bytes + "\n 1\n 2/1\n") == "X" + latin1, "a description with bytes that aren't UTF-8 is read as Latin-1");
    }
    const ScalaParse r = hi::dsp::parseScala("Desc\n 1\n caf\xE9\n");
    check(r.error == ScalaError::BadValue && r.reason.find("\"caf\xC3\xA9\"") != std::string::npos,
          "a reason quoting a Latin-1 value quotes it in UTF-8");
}

// Line endings, a BOM, whitespace, comments and blank lines don't change what a file holds.
void testLayout() {
    const double fifth = ratioCents(3, 2);
    expectTable("Desc\r\n 2\r\n 3/2\r\n 2/1\r\n", {0, fifth}, 1200, "CRLF line endings");
    check(nameOf("Desc\r\n 2\r\n 3/2\r\n 2/1\r\n") == "Desc", "CRLF stays out of the description");
    expectTable("! a\r\n!\r\nDesc\r\n\r\n 2\r\n! b\r\n\r\n 3/2\r\n 2/1", {0, fifth}, 1200, "CRLF with comments and blank lines");

    expectTable("\xEF\xBB\xBF! comment\nDesc\n 1\n 2/1\n", {0}, 1200, "a BOM before a comment");
    check(nameOf("\xEF\xBB\xBF" "Desc\n 1\n 2/1\n") == "Desc", "a BOM before the description stays out of it");

    expectTable("Desc \t\n 2 \t\n 3/2 \t \n 2/1   \n", {0, fifth}, 1200, "trailing whitespace");
    check(nameOf("  Desc \t\n 1\n 2/1\n") == "Desc", "whitespace around the description is trimmed");

    expectTable("\n 1\n 2/1\n", {0}, 1200, "an empty description");
    check(nameOf("\n 1\n 2/1\n") == "", "an empty description gives an empty name");
    expectTable("! c\nDesc\n\n! c\n 2\n\n! c\n 100.0\n\n 2/1\n", {0, 100}, 1200, "comments and blank lines among the lines");
    expectTable("Desc\n 2\n 100.0\n 2/1", {0, 100}, 1200, "no newline at the end");

    expectError("", ScalaError::NoCount, 0, "an empty file");
    expectError("! only\n! comments\n", ScalaError::NoCount, 0, "a file of comments");
    expectError("! c\nDesc\n\n", ScalaError::NoCount, 0, "a file that ends after its description");
}

// The note count must be a whole number above 0 and the file must list that many notes; lines past
// them are ignored.
void testCount() {
    expectError("D\n 3\n 100.0\n 2/1\n", ScalaError::MissingNotes, 2, "a count above the notes listed");
    expectError("D\n 3\n 100.0\n\n\n 2/1\n\n", ScalaError::MissingNotes, 2, "a count above the notes, with blank lines");
    expectTable("D\n 2\n 100.0\n 2/1\n abc\n -5\n 1/0\n", {0, 100}, 1200, "lines past the count, even malformed ones");
    expectTable("D\n 2 notes\n 100.0\n 2/1\n", {0, 100}, 1200, "text after the count");
    expectError("D\n -3\n 100.0\n 2/1\n", ScalaError::BadCount, 2, "a negative count");
    expectError("D\n twelve\n", ScalaError::BadCount, 2, "a count in words");
    expectError("D\n 2.5\n 100.0\n 2/1\n", ScalaError::BadCount, 2, "a count that isn't whole");
    expectError("D\n 0\n", ScalaError::NoNotes, 2, "a count of 0");
}

// Ratios and cents, and what follows them.
void testValues() {
    expectTable("D\n 2\n 3/2 fifth\n 2/1! octave\n", {0, ratioCents(3, 2)}, 1200, "text after a value");
    expectTable("D\n 2\n 701.955cents\n 2\n", {0, 701.955}, 1200, "text right after cents, and a bare whole number");
    expectTable("D\n 3\n .5\n 100.\n +1200.0\n", {0, 0.5, 100}, 1200, "cents without whole or fraction digits, and with a +");
    expectTable("D\n 2\n\t100.0\n\t2/1\n", {0, 100}, 1200, "tabs before values");

    expectError("D\n 2\n 3/0\n 2/1\n", ScalaError::ZeroDenominator, 3, "n/0");
    expectError("D\n 2\n 0/0\n 2/1\n", ScalaError::ZeroDenominator, 3, "0/0");
    expectError("D\n 2\n 0/1\n 2/1\n", ScalaError::ZeroRatio, 3, "0/1");
    expectError("D\n 2\n 0\n 2/1\n", ScalaError::ZeroRatio, 3, "a bare 0");

    expectError("D\n 2\n abc\n 2/1\n", ScalaError::BadValue, 3, "text instead of a value");
    expectError("D\n 2\n -3/2\n 2/1\n", ScalaError::BadValue, 3, "a negative ratio");
    expectError("D\n 2\n 3/\n 2/1\n", ScalaError::BadValue, 3, "a ratio without a denominator");
    expectError("D\n 2\n /2\n 2/1\n", ScalaError::BadValue, 3, "a ratio without a numerator");
    expectError("D\n 2\n .\n 2/1\n", ScalaError::BadValue, 3, "a point without digits");
    expectError("D\n 2\n 100.0\n -\n", ScalaError::BadValue, 4, "a sign without digits");

    // A ratio has one slash, and a value with a point is cents, as the format says, so a second slash or
    // point, or both in one value, isn't a value.
    expectError("D\n 2\n 3/2/5\n 2/1\n", ScalaError::BadValue, 3, "a ratio with two slashes");
    expectError("D\n 2\n 1.2.3\n 2/1\n", ScalaError::BadValue, 3, "cents with two points");
    expectError("D\n 2\n 3/2.5\n 2/1\n", ScalaError::BadValue, 3, "a ratio with a point");
    expectError("D\n 2\n 1.5/2\n 2/1\n", ScalaError::BadValue, 3, "cents with a slash");

    // The format's own examples of pitch lines (https://www.huygens-fokker.org/scala/scl_format.html) read
    // as their values. Its -5.0 and 10/20 read too, and are then rejected as below 1/1, as Descending Scala
    // files are rejected in docs/design.md says.
    const struct { const char* line; double cents; } examples[] = {
        {"81/64", ratioCents(81, 64)}, {"408.0", 408}, {"408.", 408}, {"5", ratioCents(5, 1)},
        {"100.0 cents", 100}, {" 100.0 C#", 100}, {" 5/4   E\\", ratioCents(5, 4)},
    };
    for (const auto& e : examples)
        expectTable(std::string("D\n 2\n") + e.line + "\n 9/1\n", {0, e.cents}, ratioCents(9, 1), std::string("the format's example ") + e.line);
    expectError("D\n 2\n-5.0\n 2/1\n", ScalaError::Descending, 3, "the format's example -5.0");
    expectError("D\n 2\n10/20\n 2/1\n", ScalaError::Descending, 3, "the format's example 10/20");

    // A long value's reason is cut at a character's start, so it stays UTF-8.
    const ScalaParse longWord = hi::dsp::parseScala("D\n 2\n " + std::string(23, 'x') + "\xC3\xA9xxxx\n 2/1\n");
    check(longWord.error == ScalaError::BadValue && validUtf8(longWord.reason), "a long value's reason is cut between characters");

    // The Scala format reads numerators and denominators up to 2^31-1, and longer ones don't overflow.
    expectTable("D\n 1\n 2147483647/1073741824\n", {0}, ratioCents(2147483647.0, 1073741824.0), "2^31-1 as a numerator");
    expectTable("D\n 1\n 36893488147419103232/18446744073709551616\n", {0}, 1200, "2^65/2^64 as 20-digit numbers");
    const std::string huge(400, '9');
    expectError("D\n 2\n " + huge + "/1\n 2/1\n", ScalaError::TooLarge, 3, "a 400-digit numerator");
    expectError("D\n 2\n 2/" + huge + "\n 2/1\n", ScalaError::TooLarge, 3, "a 400-digit denominator");
    expectError("D\n 2\n " + huge + ".0\n 2/1\n", ScalaError::TooLarge, 3, "400 digits of cents");

    // A period whose octaves are too large for a float is too large, on its line.
    const std::string e42 = "1" + std::string(42, '0') + ".0";
    expectError("D\n 1\n " + e42 + "\n", ScalaError::TooLarge, 3, "a period of 1e42 cents");
    expectError("D\n 2\n 100.0\n " + e42 + "\n", ScalaError::TooLarge, 4, "a period of 1e42 cents after a note");
}

// The notes must ascend from 1/1 to the period; a note within 0.01 cents of the one before it is the
// same note.
void testOrder() {
    expectError("D\n 3\n 400.0\n 300.0\n 2/1\n", ScalaError::Descending, 4, "a descending note");
    expectError("D\n 2\n 1300.0\n 2/1\n", ScalaError::Descending, 4, "a note above the period");
    expectError("D\n 2\n -50.0\n 2/1\n", ScalaError::Descending, 3, "negative cents as the first note");
    expectError("D\n 3\n 100.0\n -50.0\n 2/1\n", ScalaError::Descending, 4, "negative cents after a note");
    expectError("D\n 1\n -1200.0\n", ScalaError::Descending, 3, "a negative period");
    expectError("D\n 2\n 1/2\n 2/1\n", ScalaError::Descending, 3, "a ratio below 1/1");
    expectError("D\n 3\n 100.0\n 99.99\n 2/1\n", ScalaError::Descending, 4, "a note 0.01 cents below the one before");

    expectTable("D\n 3\n 1/1\n 3/2\n 2/1\n", {0, ratioCents(3, 2)}, 1200, "an explicit 1/1");
    expectTable("D\n 3\n 0.0\n 3/2\n 2/1\n", {0, ratioCents(3, 2)}, 1200, "an explicit 0 cents");
    expectTable("D\n 3\n -0.005\n 100.0\n 2/1\n", {0, 100}, 1200, "a note just below 1/1");
    expectTable("D\n 4\n 100.0\n 100.005\n 200.0\n 2/1\n", {0, 100, 200}, 1200, "a note just above the one before");
    expectTable("D\n 4\n 100.0\n 99.995\n 200.0\n 2/1\n", {0, 100, 200}, 1200, "a note just below the one before");
    expectTable("D\n 4\n 100.0\n 100.01\n 200.0\n 2/1\n", {0, 100, 100.01, 200}, 1200, "a note 0.01 cents above the one before");
    expectTable("D\n 3\n 100.0\n 1199.995\n 2/1\n", {0, 100}, 1200, "a note just below the period");
    expectTable("D\n 3\n 100.0\n 1200.005\n 2/1\n", {0, 100}, 1200, "a note just above the period");
    expectTable("D\n 4\n 100.0\n 1199.99\n 1200.005\n 1199.998\n", {0, 100}, 1199.998, "notes just below and just above the period");
}

// A file of one value is a tuning of one note, unless that value is 1/1.
void testSingleEntry() {
    expectTable("D\n 1\n 2/1\n", {0}, 1200, "a single octave");
    expectTable("D\n 1\n 3/1\n", {0}, ratioCents(3, 1), "a single tritave");
    expectTable("D\n 1\n 100.0\n", {0}, 100, "a single 100 cents");
    expectError("D\n 1\n 1/1\n", ScalaError::PeriodAtUnison, 3, "a single 1/1");
    expectError("D\n 1\n 0.005\n", ScalaError::PeriodAtUnison, 3, "a single value within 0.01 cents of 1/1");
    expectError("D\n 2\n 0.005\n 0.0\n", ScalaError::PeriodAtUnison, 4, "a period at 1/1 after a duplicate of it");
}

} // namespace

namespace pqtests {
int run_scala_parser_tests() {
    failures = 0;
    testGoldenFiles();
    testCharacterSet();
    testLayout();
    testCount();
    testValues();
    testOrder();
    testSingleEntry();
    if (failures) std::fprintf(stderr, "Scala parser tests: %d failed\n", failures);
    return failures ? 1 : 0;
}
}
