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
// Resources definitions.
//
// Automatically generated with:
// make resources


#ifndef SHRUTHI_RESOURCES_H_
#define SHRUTHI_RESOURCES_H_


#include "avrlib/base.h"

#include <avr/pgmspace.h>


#include "avrlib/resources_manager.h"

namespace shruthi {

typedef uint16_t ResourceId;

extern const prog_char* const string_table[];

extern const prog_uint16_t* const lookup_table_table[];


extern const prog_uint8_t* const waveform_table[];


extern const prog_uint16_t lut_res_lfo_increments[] PROGMEM;
extern const prog_uint16_t lut_res_env_portamento_increments[] PROGMEM;
extern const prog_uint16_t lut_res_oscillator_increments[] PROGMEM;
extern const prog_uint16_t lut_res_fm_frequency_ratios[] PROGMEM;
extern const prog_uint8_t wav_res_formant_sine[] PROGMEM;
extern const prog_uint8_t wav_res_formant_square[] PROGMEM;
extern const prog_uint8_t wav_res_sine[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_square_0[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_square_1[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_square_2[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_square_3[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_square_4[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_square_5[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_saw_0[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_saw_1[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_saw_2[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_saw_3[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_saw_4[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_saw_5[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_triangle_0[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_triangle_3[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_triangle_4[] PROGMEM;
extern const prog_uint8_t wav_res_bandlimited_triangle_5[] PROGMEM;
extern const prog_uint8_t wav_res_vowel_data[] PROGMEM;
extern const prog_uint8_t wav_res_distortion[] PROGMEM;
extern const prog_uint8_t wav_res_env_expo[] PROGMEM;
extern const prog_uint8_t wav_res_waves[] PROGMEM;
extern const prog_uint8_t wav_res_wavetables[] PROGMEM;
extern const prog_uint8_t wav_res_version[] PROGMEM;
#define STR_RES_SHAPE 0  // shape
#define STR_RES_PARAMETER 1  // parameter
#define STR_RES_RESONANCE 2  // resonance
#define STR_RES_PRM 3  // prm
#define STR_RES_RANGE 4  // range
#define STR_RES_OPERATOR 5  // operator
#define STR_RES_DETUNE 6  // detune
#define STR_RES_OSC_MIX 7  // osc_mix
#define STR_RES_SUB_OSC_ 8  // sub_osc_
#define STR_RES_ENV1TVCF 9  // env1Tvcf
#define STR_RES_LFO2TVCF 10  // lfo2Tvcf
#define STR_RES_ATTACK 11  // attack
#define STR_RES_DECAY 12  // decay
#define STR_RES_SUSTAIN 13  // sustain
#define STR_RES_RELEASE 14  // release
#define STR_RES_RATE 15  // rate
#define STR_RES_MODULATION 16  // modulation
#define STR_RES_SOURCE 17  // source
#define STR_RES_DEST_ 18  // dest_
#define STR_RES_AMOUNT 19  // amount
#define STR_RES_MODE 20  // mode
#define STR_RES_OVERDRIVE 21  // overdrive
#define STR_RES__FM 22  // _fm
#define STR_RES_LEVEL 23  // level
#define STR_RES_OCTAVE 24  // octave
#define STR_RES_PORTA 25  // porta
#define STR_RES_LEGATO 26  // legato
#define STR_RES_TUNING 27  // tuning
#define STR_RES_MIDI_CHAN 28  // midi_chan
#define STR_RES_MIDI_OUT 29  // midi_out
#define STR_RES_PAUSE 30  // pause
#define STR_RES_SNAP 31  // snap
#define STR_RES_PERFORMANCE 32  // performance
#define STR_RES_FX_ 33  // fx_
#define STR_RES_LPF 34  // lpf
#define STR_RES_BPF 35  // bpf
#define STR_RES_SUB 36  // sub
#define STR_RES_IN1 37  // in1
#define STR_RES_IN2 38  // in2
#define STR_RES_OUT 39  // out
#define STR_RES___OFF 40  // __off
#define STR_RES_ADD 41  // add
#define STR_RES_PRD 42  // prd
#define STR_RES_MAX 43  // max
#define STR_RES_MIN 44  // min
#define STR_RES__XOR 45  // _xor
#define STR_RES_GE 46  // ge
#define STR_RES_LE 47  // le
#define STR_RES_QTZ 48  // qtz
#define STR_RES_LAG 49  // lag
#define STR_RES_NOISE 50  // noise
#define STR_RES_SUBOSC 51  // subosc
#define STR_RES_CUTOFF 52  // cutoff
#define STR_RES_LF1 53  // _lf1
#define STR_RES_LF2 54  // _lf2
#define STR_RES_WHL 55  // whl
#define STR_RES_AFT 56  // aft
#define STR_RES_BND 57  // bnd
#define STR_RES_OFS 58  // ofs
#define STR_RES_CCA 59  // cca
#define STR_RES_CCB 60  // ccb
#define STR_RES_BRE 61  // bre
#define STR_RES_PED 62  // ped
#define STR_RES__NOI 63  // noi
#define STR_RES_EN1 64  // en1
#define STR_RES_EN2 65  // en2
#define STR_RES_VEL 66  // vel
#define STR_RES_RND 67  // rnd
#define STR_RES_NOT 68  // not
#define STR_RES_GAT 69  // gat
#define STR_RES_AUD 70  // aud
#define STR_RES_OP1 71  // op1
#define STR_RES_OP2 72  // op2
#define STR_RES_E4 73  // e4
#define STR_RES_E8 74  // e8
#define STR_RES_E16 75  // e16
#define STR_RES_E32 76  // e32
#define STR_RES_SUM 77  // sum
#define STR_RES_SYNC 78  // sync
#define STR_RES_RING 79  // ring
#define STR_RES_XOR 80  // _xor
#define STR_RES_FUZZ 81  // fuzz
#define STR_RES_GG4 82  // gg4
#define STR_RES_GG8 83  // gg8
#define STR_RES_FOLD 84  // fold
#define STR_RES_BITS 85  // bits
#define STR_RES_DUO 86  // duo
#define STR_RES_2STEPS 87  // 2steps
#define STR_RES_4STEPS 88  // 4steps
#define STR_RES_8STEPS 89  // 8steps
#define STR_RES__OFF 90  // __off
#define STR_RES_THRU 91  // thru
#define STR_RES_TRI 92  // tri
#define STR_RES_SQR 93  // sqr
#define STR_RES_S_H 94  // s_h
#define STR_RES_RAMP 95  // ramp
#define STR_RES_OFF 96  // __off
#define STR_RES_ON 97  // on
#define STR_RES_SQ1 98  // _sq1
#define STR_RES__TR1 99  // tr1
#define STR_RES_PL1 100  // pl1
#define STR_RES_SQ2 101  // _sq2
#define STR_RES__TR2 102  // tr2
#define STR_RES_PL2 103  // pl2
#define STR_RES_CLICK 104  // click
#define STR_RES_GLITCH 105  // glitch
#define STR_RES_BLOW 106  // blow
#define STR_RES_METAL 107  // metal
#define STR_RES_POP 108  // pop
#define LUT_RES_LFO_INCREMENTS 0
#define LUT_RES_LFO_INCREMENTS_SIZE 128
#define LUT_RES_ENV_PORTAMENTO_INCREMENTS 1
#define LUT_RES_ENV_PORTAMENTO_INCREMENTS_SIZE 128
#define LUT_RES_OSCILLATOR_INCREMENTS 2
#define LUT_RES_OSCILLATOR_INCREMENTS_SIZE 97
#define LUT_RES_FM_FREQUENCY_RATIOS 3
#define LUT_RES_FM_FREQUENCY_RATIOS_SIZE 25
#define WAV_RES_FORMANT_SINE 0
#define WAV_RES_FORMANT_SINE_SIZE 256
#define WAV_RES_FORMANT_SQUARE 1
#define WAV_RES_FORMANT_SQUARE_SIZE 256
#define WAV_RES_SINE 2
#define WAV_RES_SINE_SIZE 257
#define WAV_RES_BANDLIMITED_SQUARE_0 3
#define WAV_RES_BANDLIMITED_SQUARE_0_SIZE 257
#define WAV_RES_BANDLIMITED_SQUARE_1 4
#define WAV_RES_BANDLIMITED_SQUARE_1_SIZE 257
#define WAV_RES_BANDLIMITED_SQUARE_2 5
#define WAV_RES_BANDLIMITED_SQUARE_2_SIZE 257
#define WAV_RES_BANDLIMITED_SQUARE_3 6
#define WAV_RES_BANDLIMITED_SQUARE_3_SIZE 257
#define WAV_RES_BANDLIMITED_SQUARE_4 7
#define WAV_RES_BANDLIMITED_SQUARE_4_SIZE 257
#define WAV_RES_BANDLIMITED_SQUARE_5 8
#define WAV_RES_BANDLIMITED_SQUARE_5_SIZE 257
#define WAV_RES_BANDLIMITED_SQUARE_6 9
#define WAV_RES_BANDLIMITED_SQUARE_6_SIZE 257
#define WAV_RES_BANDLIMITED_SAW_0 10
#define WAV_RES_BANDLIMITED_SAW_0_SIZE 257
#define WAV_RES_BANDLIMITED_SAW_1 11
#define WAV_RES_BANDLIMITED_SAW_1_SIZE 257
#define WAV_RES_BANDLIMITED_SAW_2 12
#define WAV_RES_BANDLIMITED_SAW_2_SIZE 257
#define WAV_RES_BANDLIMITED_SAW_3 13
#define WAV_RES_BANDLIMITED_SAW_3_SIZE 257
#define WAV_RES_BANDLIMITED_SAW_4 14
#define WAV_RES_BANDLIMITED_SAW_4_SIZE 257
#define WAV_RES_BANDLIMITED_SAW_5 15
#define WAV_RES_BANDLIMITED_SAW_5_SIZE 257
#define WAV_RES_BANDLIMITED_SAW_6 16
#define WAV_RES_BANDLIMITED_SAW_6_SIZE 257
#define WAV_RES_BANDLIMITED_TRIANGLE_0 17
#define WAV_RES_BANDLIMITED_TRIANGLE_0_SIZE 257
#define WAV_RES__BANDLIMITED_TRIANGLE_0 18
#define WAV_RES__BANDLIMITED_TRIANGLE_0_SIZE 257
#define WAV_RES___BANDLIMITED_TRIANGLE_0 19
#define WAV_RES___BANDLIMITED_TRIANGLE_0_SIZE 257
#define WAV_RES_BANDLIMITED_TRIANGLE_3 20
#define WAV_RES_BANDLIMITED_TRIANGLE_3_SIZE 257
#define WAV_RES_BANDLIMITED_TRIANGLE_4 21
#define WAV_RES_BANDLIMITED_TRIANGLE_4_SIZE 257
#define WAV_RES_BANDLIMITED_TRIANGLE_5 22
#define WAV_RES_BANDLIMITED_TRIANGLE_5_SIZE 257
#define WAV_RES_BANDLIMITED_TRIANGLE_6 23
#define WAV_RES_BANDLIMITED_TRIANGLE_6_SIZE 257
#define WAV_RES_VOWEL_DATA 24
#define WAV_RES_VOWEL_DATA_SIZE 63
#define WAV_RES_DISTORTION 25
#define WAV_RES_DISTORTION_SIZE 256
#define WAV_RES_ENV_EXPO 26
#define WAV_RES_ENV_EXPO_SIZE 257
#define WAV_RES_SSM2164_LINEARIZATION 27
#define WAV_RES_SSM2164_LINEARIZATION_SIZE 64
#define WAV_RES_WAVES 28
#define WAV_RES_WAVES_SIZE 16383
#define WAV_RES_WAVETABLES 29
#define WAV_RES_WAVETABLES_SIZE 324
#define WAV_RES_VERSION 30
#define WAV_RES_VERSION_SIZE 2
#define CHR_RES_SPECIAL_CHARACTERS 0
#define CHR_RES_SPECIAL_CHARACTERS_SIZE 56
typedef avrlib::ResourcesManager<
    ResourceId,
    avrlib::ResourcesTables<
        string_table,
        lookup_table_table> > ResourcesManager; 

}  // namespace shruthi

#endif  // SHRUTHI_RESOURCES_H_
