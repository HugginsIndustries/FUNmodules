// The Scala .scl parser: the file's lines without comments, the note count and values, the notes'
// order and duplicates, and the table they make.
#include "ScalaParser.hpp"
#include <cmath>
#include <limits>
#include <vector>

namespace hi { namespace dsp {

namespace {

// A line of the file that isn't a comment, without its line ending or trailing whitespace.
struct Line {
    std::string text;
    int number;        // counting from 1, comments included, as an editor does
};

bool isBlank(char c) { return c == ' ' || c == '\t'; }
bool isDigit(char c) { return c >= '0' && c <= '9'; }

// Whether `text` is valid UTF-8: no stray or missing continuation bytes, no overlong forms, no surrogates
// and nothing above U+10FFFF.
bool isUtf8(const std::string& text) {
    size_t i = 0;
    while (i < text.size()) {
        const unsigned char b = (unsigned char)text[i];
        int more;
        unsigned long cp;
        if (b < 0x80) { ++i; continue; }
        else if (b >= 0xC2 && b <= 0xDF) { more = 1; cp = b & 0x1F; }
        else if (b >= 0xE0 && b <= 0xEF) { more = 2; cp = b & 0x0F; }
        else if (b >= 0xF0 && b <= 0xF4) { more = 3; cp = b & 0x07; }
        else return false;
        if (i + (size_t)more >= text.size()) return false;
        for (int k = 1; k <= more; ++k) {
            const unsigned char c = (unsigned char)text[i + (size_t)k];
            if ((c & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (c & 0x3F);
        }
        if ((more == 2 && cp < 0x800) || (more == 3 && (cp < 0x10000 || cp > 0x10FFFF)) || (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        i += (size_t)more + 1;
    }
    return true;
}

// The text as UTF-8: as it is when it's valid UTF-8, otherwise each byte read as Latin-1.
std::string asUtf8(const std::string& text) {
    if (isUtf8(text)) return text;
    std::string out;
    out.reserve(text.size() * 2);
    for (char ch : text) {
        const unsigned char b = (unsigned char)ch;
        if (b < 0x80) {
            out += ch;
        } else {
            out += (char)(0xC0 | (b >> 6));
            out += (char)(0x80 | (b & 0x3F));
        }
    }
    return out;
}

// The text's lines that aren't comments, after a UTF-8 BOM.
std::vector<Line> contentLines(const std::string& text) {
    std::vector<Line> lines;
    size_t pos = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
    int number = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        ++number;
        size_t stop = end;
        while (stop > pos && (isBlank(text[stop - 1]) || text[stop - 1] == '\r')) --stop;
        if (!(stop > pos && text[pos] == '!')) {
            Line line;
            line.text = text.substr(pos, stop - pos);
            line.number = number;
            lines.push_back(line);
        }
        pos = end + 1;
    }
    return lines;
}

size_t skipBlanks(const std::string& s, size_t i) {
    while (i < s.size() && isBlank(s[i])) ++i;
    return i;
}

bool isBlankLine(const Line& line) { return skipBlanks(line.text, 0) == line.text.size(); }

// The line's first word, for a message, shortened when it's long, at the start of a UTF-8 character.
std::string firstWord(const std::string& s) {
    const size_t start = skipBlanks(s, 0);
    size_t end = start;
    while (end < s.size() && !isBlank(s[end])) ++end;
    const size_t kMax = 24;
    if (end - start <= kMax) return s.substr(start, end - start);
    size_t cut = start + kMax;
    while (cut > start && ((unsigned char)s[cut] & 0xC0) == 0x80) --cut;
    return s.substr(start, cut - start) + "...";
}

// Reads the digits from s[i] on into `value`, which carries on from the digits before them, as a double,
// so no number of digits overflows and the process's locale doesn't change it. Returns how many there were.
int readDigits(const std::string& s, size_t& i, double& value) {
    int count = 0;
    for (; i < s.size() && isDigit(s[i]); ++i, ++count) value = value * 10.0 + (double)(s[i] - '0');
    return count;
}

// Whether s[i] carries on a value that has ended: a ratio has one slash, and a value with a point is
// cents, so a slash or a point there makes the value malformed rather than text after it.
bool carriesOn(const std::string& s, size_t i) { return i < s.size() && (s[i] == '/' || s[i] == '.'); }

// A note's value in cents, or the error it gives.
struct Value {
    double cents;
    ScalaError error;
};

Value readValue(const std::string& s) {
    Value v;
    v.cents = 0.0;
    v.error = ScalaError::None;
    size_t i = skipBlanks(s, 0);
    bool sign = false, negative = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) {
        sign = true;
        negative = s[i] == '-';
        ++i;
    }
    double whole = 0.0;
    const int wholeDigits = readDigits(s, i, whole);
    if (i < s.size() && s[i] == '.') {
        // Cents: every digit read as one number and divided once, so a value such as 701.955 is the
        // double nearest it.
        ++i;
        double digits = whole;
        const int fracDigits = readDigits(s, i, digits);
        if (wholeDigits + fracDigits == 0 || carriesOn(s, i)) { v.error = ScalaError::BadValue; return v; }
        double scale = 1.0;
        for (int k = 0; k < fracDigits; ++k) scale *= 10.0;
        v.cents = (negative ? -digits : digits) / scale;
        if (!std::isfinite(v.cents)) v.error = ScalaError::TooLarge;
        return v;
    }
    // A ratio: n/d, or n for n/1. A ratio can't be negative.
    if (sign || wholeDigits == 0) { v.error = ScalaError::BadValue; return v; }
    double den = 1.0;
    if (i < s.size() && s[i] == '/') {
        ++i;
        den = 0.0;
        if (readDigits(s, i, den) == 0) { v.error = ScalaError::BadValue; return v; }
    }
    if (carriesOn(s, i)) { v.error = ScalaError::BadValue; return v; }
    if (!std::isfinite(whole) || !std::isfinite(den)) v.error = ScalaError::TooLarge;
    else if (den == 0.0) v.error = ScalaError::ZeroDenominator;
    else if (whole == 0.0) v.error = ScalaError::ZeroRatio;
    else v.cents = 1200.0 * std::log2(whole / den);
    return v;
}

// The note count: digits, then the line's end or a space before anything else.
bool readCount(const std::string& s, double& count) {
    size_t i = skipBlanks(s, 0);
    count = 0.0;
    return readDigits(s, i, count) > 0 && (i == s.size() || isBlank(s[i]));
}

bool nearDuplicate(double a, double b) { return std::fabs(a - b) < kMinNoteGapCents; }

ScalaParse fail(ScalaError error, int line, const std::string& what) {
    ScalaParse r;
    r.error = error;
    r.line = line;
    r.reason = line > 0 ? "Line " + std::to_string(line) + ": " + what : what;
    return r;
}

std::string quoted(const std::string& s) { return "\"" + firstWord(s) + "\""; }

std::string valueError(ScalaError error, const std::string& text) {
    switch (error) {
        case ScalaError::ZeroDenominator: return quoted(text) + " divides by 0.";
        case ScalaError::ZeroRatio: return quoted(text) + " is a ratio of 0, which isn't a pitch.";
        case ScalaError::TooLarge: return quoted(text) + " is too large.";
        default: return quoted(text) + " isn't a ratio or a cents value.";
    }
}

} // namespace

ScalaParse parseScala(const std::string& text) {
    const std::vector<Line> lines = contentLines(asUtf8(text));
    size_t li = 1;
    while (li < lines.size() && isBlankLine(lines[li])) ++li;
    if (li >= lines.size()) return fail(ScalaError::NoCount, 0, "The file ends before its note count.");

    const Line& countLine = lines[li];
    double count = 0.0;
    if (!readCount(countLine.text, count))
        return fail(ScalaError::BadCount, countLine.number, "the note count " + quoted(countLine.text) + " isn't a whole number.");
    if (count == 0.0) return fail(ScalaError::NoNotes, countLine.number, "the note count is 0, so the file has no notes.");

    // The notes kept so far, from the implicit 1/1, and the period once the last value is read.
    std::vector<double> notes(1, 0.0);
    double period = 0.0;
    double read = 0.0;
    for (++li; li < lines.size() && read < count; ++li) {
        const Line& line = lines[li];
        if (isBlankLine(line)) continue;
        const Value v = readValue(line.text);
        if (v.error != ScalaError::None) return fail(v.error, line.number, valueError(v.error, line.text));
        read += 1.0;
        const bool isPeriod = read == count;
        if (!nearDuplicate(v.cents, notes.back()) && v.cents < notes.back())
            return fail(ScalaError::Descending, line.number, quoted(line.text) +
                        (notes.size() == 1 ? " is below 1/1, and the notes must rise from it." : " is lower than the note before it, and the notes must ascend."));
        if (!isPeriod) {
            if (!nearDuplicate(v.cents, notes.back())) notes.push_back(v.cents);
            continue;
        }
        // Notes within the gap of the period are the next period's 1/1.
        while (notes.size() > 1 && nearDuplicate(v.cents, notes.back())) notes.pop_back();
        if (nearDuplicate(v.cents, 0.0))
            return fail(ScalaError::PeriodAtUnison, line.number, "the last note, " + quoted(line.text) + ", is the period, and it can't be 1/1.");
        // The table keeps the period in octaves as a float too.
        if (v.cents / 1200.0 > (double)std::numeric_limits<float>::max())
            return fail(ScalaError::TooLarge, line.number, "the last note, " + quoted(line.text) + ", is the period, and it is too large.");
        period = v.cents;
    }
    if (read < count)
        return fail(ScalaError::MissingNotes, countLine.number, "the file says it has " + firstWord(countLine.text) +
                    " notes, but lists " + std::to_string((long long)read) + ".");

    ScalaParse r;
    TuningTable& t = r.table;
    t.periodCents = period;
    t.periodOct = (float)(period / 1200.0);
    t.offsets = notes;
    const size_t start = skipBlanks(lines[0].text, 0);
    t.name = lines[0].text.substr(start);
    setScale(t, nullptr, 0, 0);
    if (const char* broken = checkTable(t))
        return fail(ScalaError::BadTable, 0, std::string("The notes don't make a tuning: ") + broken + ".");
    return r;
}

}} // namespace hi::dsp
