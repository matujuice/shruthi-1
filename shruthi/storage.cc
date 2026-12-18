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
// Storage for patches, sequences and system settings.

#include "shruthi/storage.h"

#include <avr/pgmspace.h>

#include "avrlib/devices/shift_register.h"
#include "avrlib/serial.h"
#include "shruthi/display.h"
#include "shruthi/editor.h"
#include "shruthi/midi_dispatcher.h"
#include "shruthi/oscillator.h"
#include "shruthi/part.h"
#include "shruthi/ui.h"
#include "avrlib/op.h"

using namespace avrlib;

static const uint8_t kSysExBulkDumpBlockSize = 128;

namespace shruthi {

ExternalEeprom<kMaxNumBanks * kBankSize> external_eeprom;

SpiMaster<IOEnableLine, MSB_FIRST, 4> ProgressBar;

/* static */
uint8_t Storage::load_buffer_[sizeof(Patch)];

/* static */
uint8_t Storage::sysex_rx_buffer_[129];

/* static */
uint8_t* Storage::sysex_rx_destination_;

/* static */
uint8_t Storage::undo_buffer_[PATCH_SIZE];

/* static */
uint16_t Storage::sysex_rx_bytes_received_;

/* static */
uint8_t Storage::sysex_rx_checksum_;

/* static */
uint8_t Storage::sysex_rx_state_;

/* static */
uint16_t Storage::sysex_rx_expected_size_;

/* static */
uint8_t Storage::sysex_rx_command_[2];

/* static */
uint8_t Storage::num_accessible_banks_;

/* static */
uint8_t Storage::sysex_tx_checksum_;
uint8_t Storage::sysex_tx_command_;
uint32_t Storage::sysex_tx_end_;

/* static */
uint16_t Storage::audition_until_;

typedef Serial<MidiPort, 31250, DISABLED, POLLED> MidiOutput;


static const prog_char sysex_rx_header[] PROGMEM = {
  0xf0,  // <SysEx>
  0x00, 0x21, 0x02,  // Mutable Instruments manufacturer ID.
  0x00, 0x02,  // Product ID for Shruthi-1.
  // Then:
  // * Command byte:
  // - 0x01: patch transfer
  // - 0x02: audition: loads the patch, plays C3 for 1 s, then the kept edit
  //   buffer comes back by itself
  // - 0x11: patch transfer request
  // - 0x12: name list request (reply 0x12: last patch, then per slot 8 chars,
  //   category, packed-bytes sum hi, lo)
  // - 0x23 (sent): patch saved on the unit: slot hi, slot lo, patch
  // - 0x21: patch write request (reply 0x22: slot hi, slot lo, 1 = verified)
  // - 0x4n: big dump, n-th 16kb of addressable space
  // * Argument byte:
  // Not used for 0x01-0x22, but used for block numbering for 0x4n.
};

// Bits kept per byte of the 92-byte patch, LSB first; 0x80 = signed. 528 bits
// = 66 bytes. Unused extra_data_[5..7] and version_ are dropped; the PVK
// booleans keep 1 bit, the filter modes 5. Must match shruthi/patch_translator.py.
static const prog_uint8_t kPatchBits[PATCH_SIZE] PROGMEM = {
  6, 7, 0x86, 4, 6, 7, 0x86, 7,  // Oscillators.
  6, 6, 6, 4,  // Mixer.
  7, 6, 6, 6,  // Filter.
  7, 7, 7, 7, 7, 7, 7, 7,  // Envelopes.
  5, 0x87, 4, 3, 5, 0x87, 4, 3,  // LFOs.
  5, 5, 0x87, 5, 5, 0x87, 5, 5, 0x87, 5, 5, 0x87,  // Matrix.
  5, 5, 0x87, 5, 5, 0x87, 5, 5, 0x87, 5, 5, 0x87,
  5, 5, 0x87, 5, 5, 0x87, 5, 5, 0x87, 5, 5, 0x87,
  8, 8, 8, 8, 8, 8, 8, 8,  // Name: starts at bit 394.
  8, 2, 7, 7, 7, 0, 0, 0,  // Voice, FX, volume.
  1, 1, 5, 8, 8, 8, 8, 0,  // PVK overdrive, FM, modes; math ops.
};

static const uint8_t kPackedPatchSize = StorageConfiguration<Patch>::packed_size;

/* static */
void Storage::WritePatch(uint16_t slot, uint8_t announce) {
  Patch* patch = part.mutable_patch();
  patch->PrepareForWrite();
  const uint8_t* src = patch->saved_data();
  memset(load_buffer_, 0, kPackedPatchSize);
  uint16_t bit = 0;
  for (uint8_t i = 0; i < PATCH_SIZE; ++i) {
    uint8_t n = pgm_read_byte(kPatchBits + i) & 0x0f;
    uint8_t v = n == 1 ? src[i] != 0 : src[i];
    if (uint8_t(i - 68) < 3) {  // Category bits in the names' free bit 7.
      v |= (src[82] >> (i - 68)) << 7;
    }
    for (; n; --n, ++bit, v >>= 1) {
      if (v & 1) {
        load_buffer_[bit >> 3] |= 1 << (bit & 7);
      }
    }
  }
  uint8_t* a = address<Patch>(slot);
  if (slot < StorageConfiguration<Patch>::num_internal) {
    eeprom_write_block(load_buffer_, a, kPackedPatchSize);
  } else {
    WriteExternal(load_buffer_, (uint16_t)(a), kPackedPatchSize);
  }
  if (announce) {  // Saved on the unit: 0x23, slot hi, lo, then the patch.
    uint8_t s[2] = { uint8_t(slot >> 8), uint8_t(slot) };
    SysExBegin(0x23, 0);
    SysExWrite(s, 2);
    SysExWrite(src, PATCH_SIZE);
    SysExEnd();
  }
}

/* static */
bool Storage::AuditionTick() {
  if (!audition_until_ ||
      static_cast<int16_t>(milliseconds() - audition_until_) < 0) {
    return false;
  }
  audition_until_ = 0;
  part.AllSoundOff();
  part.mutable_voice()->Kill();  // No release tail.
  Restore(part.mutable_patch());
  part.Touch();
  return true;  // Redraw.
}

/* static */
void Storage::LoadPatch(uint16_t slot) {
  audition_until_ = 0;  // A slot load ends any audition left open.
  // Packed bytes sit at the end: unpacking forward never overwrites unread ones.
  const uint8_t* src = load_buffer_ + sizeof(load_buffer_) - kPackedPatchSize;
  LoadBytes<Patch>((uint8_t*)src, 0, kPackedPatchSize, slot);
  uint16_t bit = 0;
  for (uint8_t i = 0; i < PATCH_SIZE; ++i) {
    uint8_t w = pgm_read_byte(kPatchBits + i);
    uint8_t n = w & 0x0f;
    uint8_t v = 0;
    for (uint8_t j = 0; j < n; ++j, ++bit) {
      if (src[bit >> 3] & (1 << (bit & 7))) {
        v |= 1 << j;
      }
    }
    if ((w & 0x80) && (v & (1 << (n - 1)))) {
      v |= 0xff << n;
    }
    load_buffer_[i] = v;
  }
  for (uint8_t k = 0; k < 3; ++k) {
    load_buffer_[82] |= (load_buffer_[68 + k] >> 7) << k;
    load_buffer_[68 + k] &= 0x7f;
  }
  // Erased EEPROM unpacks to shape 63: no version, so the load is refused.
  // A zeroed slot unpacks to a NUL name: refused too.
  load_buffer_[91] = load_buffer_[0] < WAVEFORM_LAST &&
      load_buffer_[68] >= ' ' ? '+' : 0;
  AcceptData(part.mutable_patch(), load_buffer_);
}

/* static */
uint8_t Storage::LoadPatchName(uint8_t* destination, uint16_t slot) {
  // Returns the category. Erased slots keep chars 3-7 at 0xff.
  uint8_t b[kPatchNameSize + 1];  // Bit 394 = byte 49, bit 2.
  LoadBytes<Patch>(b, 49, sizeof(b), slot);
  uint8_t category = 0;
  for (uint8_t i = 0; i < kPatchNameSize; ++i) {
    uint8_t c = (b[i] >> 2) | (b[i + 1] << 6);
    if (i < 3) {
      category |= (c >> 7) << i;
      c &= 0x7f;
    }
    destination[i] = c;
  }
  return category;
}

/* static */
void Storage::SysExBegin(uint8_t command, uint8_t argument) {
  MidiOutput midi_output;
  midi_dispatcher.Flush();
  // Outputs the SysEx header.
  for (uint8_t i = 0; i < sizeof(sysex_rx_header); ++i) {
    midi_output.Write(pgm_read_byte(sysex_rx_header + i));
  }
  midi_output.Write(command);
  midi_output.Write(argument);
  sysex_tx_checksum_ = 0;
  sysex_tx_command_ = command;
}

/* static */
void Storage::SysExWrite(const uint8_t* data, uint8_t size) {
  MidiOutput midi_output;
  for (uint8_t i = 0; i < size; ++i) {
    sysex_tx_checksum_ += data[i];
    midi_output.Write(U8ShiftRight4(data[i]));
    midi_output.Write(data[i] & 0x0f);
  }
}

/* static */
void Storage::SysExEnd() {
  MidiOutput midi_output;
  midi_output.Write(U8ShiftRight4(sysex_tx_checksum_));
  midi_output.Write(sysex_tx_checksum_ & 0x0f);
  midi_output.Write(0xf7);  // </SysEx>
  sysex_tx_end_ = milliseconds();
}

/* static */
void Storage::SysExDumpBuffer(
    uint8_t* data,
    uint8_t command,
    uint8_t argument,
    uint8_t size) {
  SysExBegin(command, argument);
  SysExWrite(data, size);
  SysExEnd();
}

/* static */
void Storage::SysExNames() {
  // One message: last patch (hi, lo), then per slot 8 chars, category and
  // the sum mod 65536 of its 66 packed bytes (hi, lo).
  uint8_t b[kPatchNameSize + 3];
  uint16_t last = part.system_settings().last_patch;
  b[0] = last >> 8;
  b[1] = last;
  SysExBegin(0x12, 0);
  SysExWrite(b, 2);
  for (uint16_t slot = 0; slot < size<Patch>(); ++slot) {
    b[kPatchNameSize] = LoadPatchName(b, slot);
    LoadBytes<Patch>(load_buffer_, 0, kPackedPatchSize, slot);
    uint16_t sum = 0;
    for (uint8_t i = 0; i < kPackedPatchSize; ++i) {
      sum += load_buffer_[i];
    }
    b[kPatchNameSize + 1] = sum >> 8;
    b[kPatchNameSize + 2] = sum;
    SysExWrite(b, sizeof(b));
  }
  ui.ResetDisplay();
  SysExEnd();
}

/* static */
void Storage::SysExBulkDump() {
  uint8_t message_id = 0x40;
  uint8_t block_id = 0;
  uint16_t delay;

  ui.BeginProgressBar();
  for (uint16_t start = 0;
       start < addressable_space_size();
       start += kSysExBulkDumpBlockSize) {
    if (start < kInternalEepromSize) {
      eeprom_read_block(
          sysex_rx_buffer_,
          (void*)(start),
          kSysExBulkDumpBlockSize);
      delay = 500;
    } else {
      ReadExternal(
          sysex_rx_buffer_,
          start - kInternalEepromSize,
          kSysExBulkDumpBlockSize);
      delay = 100;
    }
    SysExDumpBuffer(
        sysex_rx_buffer_,
        message_id,
        block_id++,
        kSysExBulkDumpBlockSize);
    if (block_id == 128) {
      block_id = 0;
      ++message_id;
    }
    ui.StepProgressBar();
    Delay(delay);
  }
  ui.EndProgressBar();
  ui.ResetDisplay();
  sysex_tx_end_ = milliseconds();  // The echo is read only after the last Delay.
}

/* static */
void Storage::SysExParseCommand() {
  sysex_rx_bytes_received_ = 0;
  sysex_rx_state_ = RECEIVING_DATA;
  sysex_rx_destination_ = sysex_rx_buffer_;
  switch (sysex_rx_command_[0]) {
    case 0x01:  // Patch transfer
    case 0x02:  // Audition
      sysex_rx_expected_size_ = StorageConfiguration<Patch>::size;
      break;

    case 0x11:  // Patch request
    case 0x12:  // Name list request
      sysex_rx_expected_size_ = 0;
      break;

    case 0x21:  // Patch write request
      sysex_rx_expected_size_ = 2;
      break;

    case 0x40:  // Bulk transfer
    case 0x41:
    case 0x42:
    case 0x43:
      sysex_rx_expected_size_ = kSysExBulkDumpBlockSize;
      break;

    case 0x50:  // Bulk transfer requests
      sysex_rx_expected_size_ = 0;
      break;

    default:
      sysex_rx_state_ = RECEIVING_FOOTER;
      break;
  }
}

/* static */
void Storage::SysExAcceptBuffer() {
  uint8_t success = 0;

  // Add a delay for Request commands
  if ((sysex_rx_command_[0] & 0xf0) == 0x10 ||
      (sysex_rx_command_[0] & 0xf0) == 0x50) {
    Delay(100);
    success = 1;
  }

  switch (sysex_rx_command_[0]) {
    case 0x02:  // Audition: play C3 for 1 s, then put the edit buffer back.
      // A second one restarts the second and keeps the first kept buffer.
      // ponytail: shares the undo buffer with COMPARE; using COMPARE on the
      // unit during an audition loses the kept buffer.
      if (!audition_until_) {
        Backup(part.mutable_patch());
      }
      // Bad data needs no guard: the restore 1 s later puts the kept one back.
      success = AcceptData(part.mutable_patch(), sysex_rx_buffer_);
      part.NoteOn(0, 60, 100);
      editor.ShowAudition();
      audition_until_ = (uint16_t(milliseconds()) + 1000) | 1;
      break;

    case 0x01:  // Patch transfer
      success = AcceptData(part.mutable_patch(), sysex_rx_buffer_);
      break;

    case 0x11:
      Storage::SysExDump(part.mutable_patch());
      break;

    case 0x12:
      SysExNames();
      break;

    case 0x21:
      {
        uint16_t slot = (sysex_rx_buffer_[0] << 8) | sysex_rx_buffer_[1];
        success = slot < size<Patch>();  // Else the address wraps onto another bank.
        if (success) {
          WritePatch(slot, 0);  // Leaves the packed bytes in load_buffer_.
          LoadBytes<Patch>(sysex_rx_buffer_ + 2, 0, kPackedPatchSize, slot);
          success = !memcmp(sysex_rx_buffer_ + 2, load_buffer_, kPackedPatchSize);
        }
        sysex_rx_buffer_[2] = success;
        SysExDumpBuffer(sysex_rx_buffer_, 0x22, 0, 3);
      }
      break;

    case 0x40:  // Raw data dump
    case 0x41:
    case 0x42:
    case 0x43:
      {
        uint16_t address = sysex_rx_command_[1] * kSysExBulkDumpBlockSize;
        while (sysex_rx_command_[0] > 0x40) {
          address += kSysExBulkDumpBlockSize * 128;
          --sysex_rx_command_[0];
        }
        success = address < addressable_space_size();
        if (!success) {
          break;
        }
        if (address < kInternalEepromSize) {
          eeprom_write_block(
              sysex_rx_buffer_,
              (void*)(address),
              kSysExBulkDumpBlockSize);
          if (address == 0 || address + kSysExBulkDumpBlockSize >= 2044) {
            // A library carries patches: keep this unit's settings and perf
            // knobs (EEPROM 0-15, 2044-2047), which RAM still holds.
            Editor::SaveSystemSettings();
          }
        } else {
          address -= kInternalEepromSize;
          WriteExternal(
              sysex_rx_buffer_,
              address,
              kSysExBulkDumpBlockSize);
        }
      }
      break;

    case 0x50:
      SysExBulkDump();
      break;
  }
  sysex_rx_state_ = success ? RECEPTION_OK : RECEPTION_ERROR;
}

/* static */
void Storage::SysExReceive(uint8_t sysex_rx_byte) {
  if (sysex_rx_byte == 0xf0) {
    sysex_rx_checksum_ = 0;
    sysex_rx_bytes_received_ = 0;
    sysex_rx_state_ = RECEIVING_HEADER;
  }
  switch (sysex_rx_state_) {
    case RECEIVING_HEADER:
      if (pgm_read_byte(sysex_rx_header + sysex_rx_bytes_received_) == \
          sysex_rx_byte) {
        sysex_rx_bytes_received_++;
        if (sysex_rx_bytes_received_ >= sizeof(sysex_rx_header)) {
          sysex_rx_state_ = RECEIVING_COMMAND;
          sysex_rx_bytes_received_ = 0;
        }
      } else {
        sysex_rx_state_ = RECEIVING_FOOTER;
      }
      break;

    case RECEIVING_COMMAND:
      // Echo guard: a MIDI loop sends our own dump straight back (echoed
      // 0x40 blocks rewrite the EEPROM, an echoed 0x12 loops). Drop our last
      // command (any 0x4x after a 0x4x) if it starts within 50 ms of our send.
      if (!sysex_rx_bytes_received_ &&
          (sysex_rx_byte == sysex_tx_command_ ||
           (sysex_rx_byte & sysex_tx_command_ & 0x40)) &&
          milliseconds() - sysex_tx_end_ < 50) {
        sysex_rx_state_ = RECEPTION_ERROR;
        break;
      }
      sysex_rx_command_[sysex_rx_bytes_received_++] = sysex_rx_byte;
      if (sysex_rx_bytes_received_ == 2) {
        SysExParseCommand();
      }
      break;

    case RECEIVING_DATA:
      {
        uint16_t i = sysex_rx_bytes_received_ >> 1;
        if (sysex_rx_bytes_received_ & 1) {
          sysex_rx_destination_[i] |= sysex_rx_byte & 0xf;
          if (i < sysex_rx_expected_size_) {
            sysex_rx_checksum_ += sysex_rx_destination_[i];
          }
        } else {
          sysex_rx_destination_[i] = U8ShiftLeft4(sysex_rx_byte);
        }
        sysex_rx_bytes_received_++;
        if (sysex_rx_bytes_received_ >= (1 + sysex_rx_expected_size_) * 2) {
          sysex_rx_state_ = RECEIVING_FOOTER;
        }
      }
    break;

  case RECEIVING_FOOTER:
    if (sysex_rx_byte == 0xf7 &&
        sysex_rx_checksum_ == sysex_rx_destination_[sysex_rx_expected_size_]) {
      SysExAcceptBuffer();
    } else {
      sysex_rx_state_ = RECEPTION_ERROR;
    }
    break;
  }
}

/* static */
void Storage::WriteExternal(
    const uint8_t* data,
    uint16_t address,
    uint8_t size) {
  external_eeprom.Write(address, data, size);
}

/* static */
void Storage::ReadExternal(
    uint8_t* data,
    uint16_t address,
    uint8_t size) {
  external_eeprom.Read(address, size, data);
}

/* static */
void Storage::Init() {
  uint16_t data;
  external_eeprom.Init();
  uint16_t address = kMaxNumBanks * kBankSize - 2;
  // Write the sequence 0xfadN at the end of each bank, where N is the
  // bank number.
  for (uint8_t i = kMaxNumBanks; i > 0; --i) {
    data = 0xfad0 + i;
    WriteExternal((uint8_t*)&data, address, 2);
    address -= kBankSize;
  }
  // Try to read back this data to figure out the actual number of banks.
  address = kMaxNumBanks * kBankSize - 2;
  num_accessible_banks_ = kMaxNumBanks;
  while (num_accessible_banks_ > 0) {
    ReadExternal((uint8_t*)&data, address, 2);
    if (data == 0xfad0 + num_accessible_banks_) {
      break;
    }
    --num_accessible_banks_;
    address -= kBankSize;
  }
}

}  // shruthi
