// The reference pitch's arithmetic and the standards "Reference pitch ▸" lists, each with its sources.
#include "ReferencePitch.hpp"
#include "ScaleMask.hpp"
#include <cmath>
#include <cstdio>

namespace hi { namespace dsp {

double referenceNoteCents(const ReferencePitch& reference) { return 100.0 * (double)reference.note; }

// The reference's cents above Rack's A4, less its note's cents above A4 by Rack's standard, so an A4 reference adds 0
// and A4 = 440 Hz comes out exactly 0
double referenceShiftCents(const ReferencePitch& reference) {
    return 1200.0 * std::log2(reference.hz / kRackA4Hz) - (referenceNoteCents(reference) - 900.0);
}

}} // namespace hi::dsp

namespace hi { namespace music {

namespace {
hi::dsp::ReferencePitch a4(double hz) {
    hi::dsp::ReferencePitch r;
    r.note = 9;
    r.hz = hz;
    return r;
}
} // namespace

const std::vector<ReferenceStandard>& referenceStandards() {
    static const std::vector<ReferenceStandard> kStandards = [] {
        hi::dsp::ReferencePitch scientific;
        scientific.note = 0;
        scientific.hz = 256.0;
        return std::vector<ReferenceStandard>{
            // A French Baroque pitch, a whole tone below 440, which period ensembles use for Lully, Rameau and
            // Charpentier: https://www.jeremymontagu.co.uk/415.pdf, https://en.wikipedia.org/wiki/Concert_pitch
            {a4(392.0), "French Baroque"},
            // The period-instrument movement's Baroque pitch, a semitone below 440:
            // https://en.wikipedia.org/wiki/Concert_pitch, https://www.jeremymontagu.co.uk/415.pdf
            {a4(415.0), "Baroque"},
            // A tuning fork linked to Handel, its date given as 1740 or 1751:
            // https://en.wikipedia.org/wiki/Concert_pitch,
            // https://en.wikisource.org/wiki/1911_Encyclop%C3%A6dia_Britannica/Pitch,_Musical
            {a4(422.5), "Handel's fork"},
            // The modern Classical convention, for Haydn and Mozart: https://mozartists.com/our-orchestra/,
            // https://de.wikipedia.org/wiki/Kammerton
            {a4(430.0), "Classical"},
            // Sauveur's scientific pitch of 1713, every C a power of two, A4 = 430.54 Hz in 12-EDO:
            // https://en.wikipedia.org/wiki/Scientific_pitch
            {scientific, "Scientific"},
            // Italy's pitch of 1884, which Verdi accepted, 27/16 above C4 = 256 Hz:
            // https://www.cambridge.org/core/product/916BC4B2B1E69D460158640DFAA95957/core-reader,
            // https://en.wikipedia.org/wiki/Concert_pitch, https://de.wikipedia.org/wiki/Kammerton
            {a4(432.0), "Verdi"},
            // France's diapason normal, set on 16 February 1859: https://catalogue.bnf.fr/ark:/12148/cb305698643,
            // https://www.universalis.fr/encyclopedie/diapason/4-le-diapason-materialise/,
            // https://en.wikipedia.org/wiki/Concert_pitch
            {a4(435.0), "Diapason normal"},
            // London's Philharmonic Society's new pitch of 1896: http://www.wam.hr/sadrzaj/us/Cavanagh_440Hz.pdf,
            // https://en.wikisource.org/wiki/1911_Encyclop%C3%A6dia_Britannica/Pitch,_Musical
            {a4(439.0), "New Philharmonic"},
            // Concert pitch, ISO 16: https://en.wikipedia.org/wiki/A440_(pitch_standard),
            // http://www.wam.hr/sadrzaj/us/Cavanagh_440Hz.pdf
            {a4(440.0), "Concert pitch"},
            // Common orchestral working pitches, without formal names: https://de.wikipedia.org/wiki/Kammerton,
            // https://en.wikipedia.org/wiki/Concert_pitch
            {a4(442.0), ""},
            {a4(443.0), ""},
            {a4(444.0), ""},
            // London's old Philharmonic pitch and the British Army's, about 452 to 452.5:
            // https://en.wikisource.org/wiki/1911_Encyclop%C3%A6dia_Britannica/Pitch,_Musical,
            // https://en.wikipedia.org/wiki/Concert_pitch,
            // https://api.parliament.uk/historic-hansard/commons/1905/jul/13/army-band-instruments
            {a4(452.5), "Old Philharmonic"},
            // American high pitch, stamped H or HP on early band instruments, which the sources give as 452 to 457:
            // https://en.wikipedia.org/wiki/Saxophone, https://www.robbstewart.com/high-pitch-and-low-pitch,
            // https://stohrermusic.com/preservation-hall/cybersax/QA/Q&A_High_Pitch_or_Low_Pitch.html
            {a4(456.0), "US high pitch"},
            // Chorton, the high pitch of 17th-century organs and cornetts: https://en.wikipedia.org/wiki/Concert_pitch,
            // https://de.wikipedia.org/wiki/Chorton
            {a4(466.0), "Chorton"},
        };
    }();
    return kStandards;
}

std::string referenceText(const hi::dsp::ReferencePitch& reference) {
    char hz[32];
    std::snprintf(hz, sizeof(hz), "%g", reference.hz);
    return std::string(noteName(reference.note)) + "4 = " + hz + " Hz";
}

std::string referenceRowText(const ReferenceStandard& standard) {
    const std::string text = referenceText(standard.pitch);
    return standard.name[0] ? text + " (" + standard.name + ")" : text;
}

}} // namespace hi::music
