// Copyright 2009 Emilie Gillet.
//
// Author: Emilie Gillet (emilie.o.gillet@gmail.com)
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//
// -----------------------------------------------------------------------------
//
// Instance of the midi out filter class.

#include "shruthi/midi_dispatcher.h"

#include <string.h>

#include "avrlib/time.h"

namespace shruthi {

/* static */
uint8_t MidiDispatcher::current_bank_ = 0;

/* static */
uint8_t MidiDispatcher::running_status_ = 0;

/* static */
uint8_t MidiDispatcher::sent_[8][3];

/* static */
uint8_t MidiDispatcher::sent_time_[8];

/* static */
uint8_t MidiDispatcher::sent_ptr_;

MidiDispatcher midi_dispatcher;

/* static */
uint8_t MidiDispatcher::Thru(uint8_t status, uint8_t* data, uint8_t size) {
  // Soft thru that survives a MIDI loop (out routed back to in): our copy
  // comes back within a few ms, so an exact repeat of one of the last 8
  // messages sent is dropped, neither played nor sent again, if it comes
  // within 5 ms (realtime) or 15 ms (others).
  // ponytail: an echo held up longer (a burst of 9+ messages, a slow
  // interface) still loops; a real repeat that fast is lost (clock above
  // 500 bpm, retrigs faster than 15 ms). RAM is too tight for more.
  // SysEx is not passed: it could circle forever.
  if (part.system_settings().midi_out_mode != MIDI_OUT_SOFT_THRU ||
      !status || status == 0xf0) {
    return 0;
  }
  uint8_t m[3] = { status, 0, 0 };
  if (status >= 0xf8) {
    size = 0;  // Realtime: data_ belongs to the message it interrupted.
  }
  for (uint8_t i = 0; i < size; ++i) {
    m[i + 1] = data[i];
  }
  uint8_t now = milliseconds();
  uint8_t window = status >= 0xf8 ? 5 : 15;
  for (uint8_t i = 0; i < 8; ++i) {
    if (!memcmp(m, sent_[i], 3) &&
        static_cast<uint8_t>(now - sent_time_[i]) < window) {
      return 1;
    }
  }
  sent_ptr_ = (sent_ptr_ + 1) & 7;
  memcpy(sent_[sent_ptr_], m, 3);
  sent_time_[sent_ptr_] = now;
  running_status_ = 0;  // Thru always sends the status byte.
  for (uint8_t i = 0; i <= size; ++i) {
    OutputBuffer::Overwrite(m[i]);
  }
  return 0;
}

/* static */
void MidiDispatcher::Send3(uint8_t status, uint8_t a, uint8_t b) {
  if ((status & 0xf0) == 0xf0) {
    running_status_ = 0;
  }
  if (status != running_status_) {
    OutputBuffer::Overwrite(status);
    running_status_ = status;
  }
  OutputBuffer::Overwrite(a);
  OutputBuffer::Overwrite(b);
}

}  // namespace shruthi
