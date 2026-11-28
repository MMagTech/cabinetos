// The battery row's measures (#293): its two halves use them (batteryrow.cpp),
// and the bar leaves kToName before the name (bar.cpp). Moved out of the
// bar's draw as they were (#398, restructure batch d).

#pragma once

#include "text.h"

// THE NAME'S SIZE, AND A BATTERY AS HEAVY AS ITS LETTERS. A step
// down (Caption1, a 34x18 outline of 2) was tried first and
// MMagTech, on the TV: it "just doesn't look right" beside the
// name and the destinations (2026-10-08).
const ui::TextStyle ls = ui::TextStyle::Callout;
constexpr float kToName = 36.0f, kBetween = 36.0f, kLabelGap = 12.0f;
constexpr float kBodyW = 44.0f, kBodyH = 23.0f, kNubW = 4.0f, kNubH = 9.0f;
constexpr float kInset = 5.0f, kSegGap = 2.5f;
constexpr float kBoltGap = 7.0f, kBoltW = 13.0f, kBoltH = 23.0f;
// A LIGHT GUN'S MARK (#575): the gun as tall as a battery, then its number.
constexpr float kGunW = 34.5f, kGunH = 23.0f, kGunGap = 8.0f;
