#pragma once
// CentsText: how PolyQuanta shows a value in cents, without Rack. Every cents value it shows has two decimals,
// such as "5.00¢", in its menus, its knobs and its readings (Cents to two decimals in docs/design.md).
#include <string>

namespace hi { namespace ui {

// `cents` rounded to a hundredth, half away from 0, with two decimals and "¢", such as "5.00¢" or "-13.69¢",
// and with a "+" before a value that isn't negative when `withSign`, such as "+0.00¢". A value that rounds to
// 0 shows no minus sign.
std::string centsText(double cents, bool withSign = false);

// Whether `cents` rounds to 0 at a hundredth, so centsText shows it as 0.00.
bool roundsToZeroCents(double cents);

// `cents` rounded down to a hundredth, beyond 1e-7 cents, so a limit shows no more than it is and a limit
// computed a hair under a hundredth, such as 120-EDO's 4 cents, still shows it.
double floorToHundredth(double cents);

}} // namespace hi::ui
