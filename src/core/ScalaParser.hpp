#pragma once
// ScalaParser: reads a Scala .scl file's text into a tuning table, or says why the file can't be one.
// The format is the Scala program's own, described at https://www.huygens-fokker.org/scala/scl_format.html.
// The table holds the file's notes and period, with every note allowed; the scale and the root are set
// by whoever uses it.
#include "TuningTable.hpp"
#include <string>

namespace hi { namespace dsp {

// Why a .scl file was rejected.
enum class ScalaError {
    None,
    NoCount,          // the file ends before its note count
    BadCount,         // the note count isn't a whole number
    NoNotes,          // the note count is 0, so there is no period
    MissingNotes,     // the file lists fewer notes than its count says
    BadValue,         // a note is neither a ratio nor a cents value
    ZeroDenominator,  // a ratio's denominator is 0
    ZeroRatio,        // a ratio is 0
    TooLarge,         // a number is too large to read
    Descending,       // a note, the period included, is lower than the one before it or than 1/1
    PeriodAtUnison,   // the period, the last note, is 1/1
    BadTable,         // the notes break an invariant of TuningTable, which checkTable names
};

// A parse's result: the table when `error` is None, otherwise the error, its line and its reason.
struct ScalaParse {
    TuningTable table;
    ScalaError error = ScalaError::None;
    int line = 0;              // the file's line the error is on, counting from 1, or 0 for the whole file
    std::string reason;        // the error in words, for the user; empty when there is none

    bool ok() const { return error == ScalaError::None; }
};

// Parses a .scl file's text as the format's description says:
// - lines whose first character is ! are comments;
// - the first other line is the description, which becomes the table's name and may be empty;
// - the next line is the note count, then one note per line, as cents when it has a '.', otherwise as a
//   ratio n/d with one slash, or n for n/1, and a negative ratio is an error;
// - spaces and tabs around a value are ignored, and so is anything after it, but a second slash or point
//   makes it malformed;
// - unison is implicit;
// - the text is ASCII or 8-bit, so text that isn't valid UTF-8 is read as Latin-1, which the description
//   asks of the Scala archive's files, and the table's name and the reasons are always UTF-8, which
//   Jansson's json_string needs to save the name in a patch (Scala files in Latin-1 in docs/design.md).
// Where the description says nothing, a UTF-8 BOM is dropped, lines end in LF or CRLF, blank lines after
// the description are skipped, text after the count and lines past the count are ignored, and the last
// note is the period. A count of 0, which the description allows, is rejected, since a tuning needs a
// period. Notes must ascend, as Descending Scala files are rejected in docs/design.md says, so a note below
// 1/1, such as the description's own -5.0, is rejected; a note within kMinNoteGapCents of the note before
// it is dropped as a duplicate of it.
ScalaParse parseScala(const std::string& text);

}} // namespace hi::dsp
