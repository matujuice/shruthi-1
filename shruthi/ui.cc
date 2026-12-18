// Copyright 2013 Emilie Gillet.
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
// User interface handler.

#include "shruthi/ui.h"

#include "shruthi/editor.h"
#include "shruthi/part.h"

namespace avrlib {
template class EventQueue<32>;
}  // namespace avrlib

namespace shruthi {

using namespace avrlib;

/* static */
bool Ui::inhibit_encoder_release_;
uint8_t Ui::switch_state_[SWITCH_LAST];
uint16_t Ui::switch_delay_[SWITCH_LAST];
uint8_t Ui::sub_clock_;
uint8_t Ui::sub_clock_2_;
uint8_t Ui::progress_bar_;
uint8_t Ui::led_pattern_;
uint8_t Ui::led_pwm_counter_;
volatile uint8_t Ui::led_pulse_;
volatile uint8_t Ui::led_pulse_mask_;
volatile uint8_t Ui::led_levels_[8];
uint8_t Ui::pots_multiplexer_address_;
int16_t Ui::adc_values_[4];
int8_t Ui::adc_thresholds_[4];
uint8_t Ui::adc_warm_up_cycles_;
uint8_t Ui::adc_hot_address_;
uint8_t Ui::adc_resume_scan_to_;
uint32_t Ui::idle_time_;
uint16_t Ui::encoder_time_;
bool Ui::freeze_display_;
Adc Ui::adc_;
EventQueue<> Ui::queue_;
SpiMaster<IOEnableLine, MSB_FIRST, 4> Ui::io_;
SpiMaster<IOEnableLineAux, MSB_FIRST, 4> Ui::aux_io_;
RotaryEncoder<EncoderALine, EncoderBLine, EncoderClickLine> Ui::encoder_;

static const int16_t kAdcThresholdLocked = 32;
static const int16_t kAdcThresholdUnlocked = 8;

/* static */
void Ui::Init() {
  io_.Init();
  aux_io_.Init();
  encoder_.Init();

  ResetDisplay();

  editor.Init();
  queue_.Flush();

  progress_bar_ = 0;
  pots_multiplexer_address_ = 0;

  memset(switch_state_, 0xff, sizeof(switch_state_));
  
  adc_.Init();
  adc_.set_reference(ADC_DEFAULT);
  adc_.set_alignment(ADC_RIGHT_ALIGNED);
  adc_.StartConversion(0);
  pots_multiplexer_address_ = 0;
    
  for (uint8_t i = 0; i < 4; ++i) {
    adc_values_[i] = -1;
    adc_thresholds_[i] = kAdcThresholdUnlocked;
  }
  adc_warm_up_cycles_ = 8;
  adc_hot_address_ = 0;
  adc_resume_scan_to_ = 0;
}

/* static */
void Ui::ShowSplash() {
  editor.DisplaySplashScreen();
}

/* static */
void Ui::LockPotentiometers() {
  adc_thresholds_[0] = kAdcThresholdLocked;
  adc_thresholds_[1] = kAdcThresholdLocked;
  adc_thresholds_[2] = kAdcThresholdLocked;
  adc_thresholds_[3] = kAdcThresholdLocked;
}

/* static */
void Ui::ScanPotentiometers() {
  adc_.Wait();
  uint8_t address = pots_multiplexer_address_;
  uint8_t physical_address = address;
  int16_t value = adc_.ReadOut();
  
  *PortA::Mode::ptr() = 0x00;
  pots_multiplexer_address_ = (pots_multiplexer_address_ + 1) & 3;
  if (adc_resume_scan_to_ == 0) {
    adc_resume_scan_to_ = pots_multiplexer_address_ + 1;
    pots_multiplexer_address_ = adc_hot_address_;
  } else {
    pots_multiplexer_address_ = adc_resume_scan_to_ - 1;
    adc_resume_scan_to_ = 0;
  }
  adc_.StartConversion(pots_multiplexer_address_);
  
  if (adc_warm_up_cycles_) {
    // Register the value and move on.
    adc_values_[address] = value;
    if (address == 0) {
      --adc_warm_up_cycles_;
    }
  } else {
    int16_t previous_value = adc_values_[address];
    int16_t delta = value - previous_value;
    int16_t threshold = adc_thresholds_[address];
    if (delta > threshold || delta < -threshold) {
      adc_hot_address_ = physical_address;
      adc_thresholds_[address] = kAdcThresholdUnlocked;
      queue_.AddEvent(CONTROL_POT, address, value >> 3);
      adc_values_[address] = value;
    }
  }
}

/* static */
void Ui::ResetDisplay() {
  // Resyncs the LCD after a long SysEx send. Waits until Poll (ISR) has sent
  // every queued nibble, so its lcd.Tick never runs during the init.
  while (lcd.readable() || lcd.busy()) { }
  lcd.Init();
  display.Init();  // Marks every cell stale: the next ticks resend it all.
}

/* static */
void Ui::WriteShiftRegister() {
  led_pwm_counter_ += 8;
  io_.Begin();
  io_.Send(part.pvk_routing_byte());

  // PWM compared here, in step with each write: no main-loop jitter.
  uint8_t pattern = led_pulse_ > led_pwm_counter_ ?
      led_pattern_ | led_pulse_mask_ : led_pattern_;
  for (uint8_t i = 0; i < 8; ++i) {
    if (led_levels_[i] > led_pwm_counter_) {
      pattern |= 1 << i;
    }
  }
  io_.Send(pattern);
  io_.End();
}

/* static */
void Ui::DebounceSwitches() {
  io_.Begin();
  io_.End();
  
  uint8_t data = io_.Receive();
  uint8_t mask = 0x20;
  uint16_t now = milliseconds();
  for (uint8_t i = 0; i <= SWITCH_ENCODER; ++i) {
    if (i == SWITCH_ENCODER) {
      switch_state_[i] = encoder_.ReadSwitch();
      continue;
    }
    switch_state_[i] <<= 1;
    if (data & mask) {
      switch_state_[i] |= 1;
    }
    mask >>= 1;
  }
  
  // Handle basic switches. Page keys (S1-S4) act on release, so a hold can
  // show the page's numbers instead; switch_delay_ = 0 means no tap pending.
  for (uint8_t i = 0; i <= SWITCH_MODE; ++i) {
    if (switch_state_[i] == 0x80) {
      if (switch_state_[SWITCH_SHIFT] == 0x00) {
        queue_.AddEvent(CONTROL_SWITCH, i, 0xff);
        switch_delay_[i] = 0;
      } else if (i == SWITCH_MODE) {
        queue_.AddEvent(CONTROL_SWITCH, i, 0);
      } else {
        switch_delay_[i] = now | 1;
      }
      if (i == SWITCH_MODE) {
        switch_delay_[i] = now | 1;  // Hold timer for perform mode.
      }
    } else if (switch_state_[i] == 0x7f && i != SWITCH_MODE) {
      if (switch_delay_[i] && uint16_t(now - switch_delay_[i]) <= 300) {
        queue_.AddEvent(CONTROL_SWITCH, i, 0);
      }
      switch_delay_[i] = 0;
    }
  }
  
  // Handle encoder
  if (switch_state_[SWITCH_ENCODER] == 0x80) {
    switch_delay_[SWITCH_ENCODER] = now + 1000;
    inhibit_encoder_release_ = false;
  } else if (switch_state_[SWITCH_ENCODER] == 0x00) {
    int16_t delta = now - switch_delay_[SWITCH_ENCODER];
    if (!inhibit_encoder_release_ && delta > 0) {
      // Hold: 7 with FUNC (quick save), 6 alone (page tools).
      queue_.AddEvent(CONTROL_SWITCH, SWITCH_ENCODER,
          switch_state_[SWITCH_SHIFT] == 0x00 ? 7 : 6);
      inhibit_encoder_release_ = true;
    }
  } else if (switch_state_[SWITCH_ENCODER] == 0x7f) {
    if (!inhibit_encoder_release_) {
      if (switch_state_[SWITCH_SHIFT] == 0x00) {
        // FUNC + click.
        queue_.AddEvent(CONTROL_SWITCH, SWITCH_ENCODER, 1);
      } else {
        queue_.AddEvent(CONTROL_SWITCH, SWITCH_ENCODER, 0);
      }
    }
    inhibit_encoder_release_ = false;
  }
}

/* static */
void Ui::RefreshLeds() {
  bool ticker = !progress_bar_ && editor.ticker_shown();
  if (ticker) {
    editor.ticker_levels(led_levels_);
  } else {
    for (uint8_t i = 0; i < 8; ++i) {
      led_levels_[i] = 0;
    }
  }
  // The progress bar overrides the default pattern.
  if (progress_bar_) {
    led_pattern_ = progress_bar_;
    led_pulse_ = 0;
    return;
  }

  uint8_t led_pattern = editor.leds_pattern();
  uint8_t pulse = 0;
  uint8_t pulse_mask = 0xff;
  uint8_t page = editor.current_page();
  if (ticker) {
    led_pattern = 0;
  } else if (page == PAGE_MOD_MATRIX || page == PAGE_MOD_OPERATORS) {
    // Bar on the red LEDs (no page lights). Matrix: the selected row's source
    // x amount, as voice.cc applies it: two-way sources (LFOs, bend, note,
    // audio) fill out from LEDs 3-4 (right = up, both dim at zero), the others
    // from LED 1. A negative amount flips. Operators: the output, from LED 1.
    uint8_t source = MOD_SRC_OP_1 + editor.subpage();
    uint8_t amount = 63;
    bool two_way = false;
    uint8_t value;
    if (page == PAGE_MOD_MATRIX) {
      const Modulation& m = part.patch().modulation_matrix.modulation[
          editor.subpage()];
      source = m.source;
      amount = m.amount < 0 ? -m.amount : m.amount;
      if (amount > 63) {
        amount = 63;  // A -64 or -128 from a bad patch would wrap to 0.
      }
      two_way = source <= MOD_SRC_LFO_2 || source == MOD_SRC_PITCH_BEND ||
          source == MOD_SRC_NOTE || source == MOD_SRC_AUDIO;
      value = part.modulation_source(0, source);
      if (m.amount < 0) {
        value = ~value;
      }
    } else {
      value = part.modulation_source(0, source);
    }
    if (two_way) {
      bool up = value & 0x80;
      uint8_t distance = (up ? value : ~value) << 1;  // 0..254 from centre.
      uint16_t level = U8U8Mul(U8U8MulShift8(distance, amount << 2), 3);
      uint8_t n = level >> 8;  // Full LEDs on this side, 0-2.
      pulse = level;  // Low byte: the next LED fades in.
      if (level < 16) {
        led_pattern = 0;
        pulse_mask = LED_3_MASK | LED_4_MASK;
        pulse = 16;
      } else if (up) {
        led_pattern = ((1 << n) - 1) << LED_4;
        pulse_mask = LED_4_MASK << n;
      } else {
        led_pattern = ((1 << n) - 1) << (LED_3 + 1 - n);
        pulse_mask = LED_3_MASK >> n;
      }
    } else {
      value = U8U8MulShift8(value, amount << 2);
      uint16_t level = U8U8Mul(value, 5);  // LEDs 2-6, 256 steps each.
      led_pattern = (2 << (level >> 8)) - 1;
      pulse_mask = 2 << (level >> 8);  // The next LED fades in.
      pulse = level;  // Low byte.
    }
  }
  if (switch_state_[SWITCH_SHIFT] == 0x00) {
    led_pattern |= LED_WRITE_MASK;  // FUNC held.
  }
  led_pattern_ = led_pattern;
  led_pulse_mask_ = pulse_mask;
  led_pulse_ = pulse;
}

/* static */
void Ui::DoEvents() {
  bool refresh_display = false;

  uint8_t previous_page = editor.current_page();
  uint16_t now = milliseconds();
  editor.set_func(switch_state_[SWITCH_SHIFT] == 0x00);

  while (queue_.available()) {
    Event e = queue_.PullEvent();
    queue_.Touch();
    if (e.control_type != CONTROL_POT) {
      encoder_time_ = now;
    }
    switch (e.control_type) {
      case CONTROL_ENCODER:
        editor.OnIncrement(e.value);
        break;

      case CONTROL_SWITCH:
        if (e.control_id <= SWITCH_LOAD_SAVE) {
          editor.OnSwitch(e);
        } else if (e.control_id == SWITCH_ENCODER) {
          if (e.value == 1) {
            editor.ReloadPatch();
          } else if (e.value == 7) {
            editor.QuickSaveConfirm();
          } else if (e.value == 6) {
            editor.PageToolsMenu();  // Hold: rand / copy / paste.
          } else {
            editor.OnClick();
          }
        }
        break;

      case CONTROL_POT:
        editor.OnInput(e.control_id, e.value);
        break;
    }
    idle_time_ = 0;
    refresh_display = true;
  }

  // Perform mode: hold SYS (S5) for 1 s to leave.
  if (editor.current_page() == PAGE_PERFORM &&
      switch_state_[SWITCH_MODE] == 0x00 && switch_delay_[SWITCH_MODE] &&
      uint16_t(now - switch_delay_[SWITCH_MODE]) > 1000) {
    switch_delay_[SWITCH_MODE] = 0;
    editor.ExitPerform();
    refresh_display = true;
  }

  if (editor.current_page() != previous_page) {
    LockPotentiometers();
  }

  uint16_t pause_ms = ((part.system_settings().display_delay & 0xf) << 7) + 100;
  if (queue_.idle_time_ms() > pause_ms) {
    idle_time_ += queue_.idle_time_ms();
    queue_.Touch();
    refresh_display |= editor.Relax();
    bool show_screen_saver = idle_time_ >= 100000 && \
        (part.system_settings().display_delay & 0x10);
    if (show_screen_saver) {
      idle_time_ = 100000;
      editor.ScreenSaver();
    }
    if (part.dirty()) {
      refresh_display = true;
    }
  }
  
  // Patch loads and MIDI redraws wait for the encoder only: a knob being
  // turned (or a noisy pot) must not hold them back.
  if (uint16_t(now - encoder_time_) > 80 &&
      (editor.FinishLoadingPatch() || part.dirty())) {
    queue_.Touch();
    refresh_display = true;
    idle_time_ = 0;
  }
  if (part.note_seen()) {
    idle_time_ = 0;  // MIDI notes count as activity, like knobs and keys.
  }
  if (idle_time_ < 100000) {
    editor.WakeUp();  // Any key, knob or patch change ends the screen saver.
  }
  
  // Holding a page key shows the page's values as numbers (Elektron style).
  bool numbers = false;
  for (uint8_t i = 0; i < SWITCH_MODE; ++i) {
    numbers |= switch_state_[i] == 0x00 && switch_delay_[i] &&
        uint16_t(now - switch_delay_[i]) > 300;
  }
  if (numbers != editor.show_numbers()) {
    editor.set_show_numbers(numbers);
    refresh_display = true;
  }

  refresh_display |= editor.PopupTick();

  if (!encoder_.immediate_value() && freeze_display_) {
    refresh_display = false;
  }
  
  // Redraw only once the LCD shows the previous screen: glyph slots are then
  // reused only when no cell displays them (no flicker under fast knob moves).
  static bool refresh_pending;
  refresh_pending |= refresh_display;
  if (refresh_pending && editor.display_idle()) {
    refresh_pending = false;
    editor.Refresh();
  }

  RefreshLeds();
  editor.UploadGlyphs();
  display.Tick();
}

/* extern */
Ui ui;

}  // namespace shruthi
