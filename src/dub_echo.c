// SPDX-License-Identifier: GPL-3.0-only
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <lv2/atom/atom.h>
#include <lv2/atom/util.h>
#include <lv2/core/lv2.h>
#include <lv2/time/time.h>
#include <lv2/units/units.h>
#include <lv2/urid/urid.h>

#define PLUGIN_URI "urn:lv2-plugins:dub-echo"
#define TWO_PI 6.2831853071795864769f
#define MAX_DELAY_SECONDS 12.0f

enum {
  PORT_IN_L,
  PORT_IN_R,
  PORT_OUT_L,
  PORT_OUT_R,
  PORT_TIME,
  PORT_DELAY,
  PORT_SYNC,
  PORT_DIVISION,
  PORT_FEEDBACK,
  PORT_THROW,
  PORT_DRIVE,
  PORT_HP,
  PORT_LP,
  PORT_PING_PONG,
  PORT_MIX,
  PORT_TAP,
  PORT_TEMPO_SOURCE,
  PORT_BPM_OUT
};

typedef struct {
  LV2_URID object;
  LV2_URID atom_float;
  LV2_URID atom_double;
  LV2_URID atom_int;
  LV2_URID position;
  LV2_URID bpm;
  LV2_URID beat_unit;
  LV2_URID beats_per_bar;
} URIs;

typedef struct {
  const float* in_l;
  const float* in_r;
  float* out_l;
  float* out_r;
  const LV2_Atom_Sequence* time;
  const float* delay;
  const float* sync;
  const float* division;
  const float* feedback;
  const float* throw_echo;
  const float* drive;
  const float* hp;
  const float* lp;
  const float* ping_pong;
  const float* mix;
  const float* tap;
  const float* tempo_source;
  float* bpm_out;
  float* delay_l;
  float* delay_r;
  uint32_t delay_size;
  uint32_t write_pos;
  double sample_rate;
  float delay_samples;
  float bpm;
  float host_bpm;
  float tap_bpm;
  float beat_unit;
  float beats_per_bar;
  float host_beat_unit;
  float host_beats_per_bar;
  uint64_t sample_clock;
  uint64_t last_tap_sample;
  bool has_last_tap;
  bool has_tap;
  bool tap_was_high;
  float feedback_smooth;
  float drive_smooth;
  float mix_smooth;
  float hp_l_state;
  float hp_r_state;
  float lp_l_state;
  float lp_r_state;
  float smooth_alpha;
  URIs uris;
} DubEcho;

typedef struct {
  float feedback;
  float drive;
  float hp_alpha;
  float lp_alpha;
  float mix;
  bool ping_pong;
} EchoParams;

static float
control(const float* port, float fallback, float min, float max)
{
  const float value = port ? *port : fallback;
  return isfinite(value) ? fminf(max, fmaxf(min, value)) : fallback;
}

static float
atom_number(const LV2_Atom* atom, const URIs* uris, float fallback)
{
  if (!atom) {
    return fallback;
  }
  if (atom->type == uris->atom_float && atom->size >= sizeof(float)) {
    return ((const LV2_Atom_Float*)atom)->body;
  }
  if (atom->type == uris->atom_double && atom->size >= sizeof(double)) {
    return (float)((const LV2_Atom_Double*)atom)->body;
  }
  if (atom->type == uris->atom_int && atom->size >= sizeof(int32_t)) {
    return (float)((const LV2_Atom_Int*)atom)->body;
  }
  return fallback;
}

static void
update_transport_event(DubEcho* self, const LV2_Atom_Event* event, bool use_host_tempo)
{
  if (event->body.type != self->uris.object ||
      event->body.size < sizeof(LV2_Atom_Object_Body)) {
    return;
  }
  const LV2_Atom_Object* object = (const LV2_Atom_Object*)&event->body;
  if (object->body.otype != self->uris.position) {
    return;
  }

  const LV2_Atom* bpm = NULL;
  const LV2_Atom* beat_unit = NULL;
  const LV2_Atom* beats_per_bar = NULL;
  lv2_atom_object_get(object,
                      self->uris.bpm, &bpm,
                      self->uris.beat_unit, &beat_unit,
                      self->uris.beats_per_bar, &beats_per_bar,
                      0);

  const float new_bpm = atom_number(bpm, &self->uris, self->host_bpm);
  const float new_unit = atom_number(beat_unit, &self->uris, self->host_beat_unit);
  const float new_bar = atom_number(beats_per_bar, &self->uris, self->host_beats_per_bar);
  if (isfinite(new_bpm) && new_bpm >= 20.0f && new_bpm <= 400.0f) {
    self->host_bpm = new_bpm;
  }
  if (isfinite(new_unit) && new_unit >= 1.0f && new_unit <= 64.0f) {
    self->host_beat_unit = new_unit;
  }
  if (isfinite(new_bar) && new_bar >= 1.0f && new_bar <= 32.0f) {
    self->host_beats_per_bar = new_bar;
  }
  if (use_host_tempo) {
    self->bpm = self->host_bpm;
    self->beat_unit = self->host_beat_unit;
    self->beats_per_bar = self->host_beats_per_bar;
  }
}

static void
record_tap(DubEcho* self, bool down)
{
  if (down && !self->tap_was_high) {
    if (self->has_last_tap) {
      const uint64_t interval = self->sample_clock - self->last_tap_sample;
      const float bpm = interval ? (float)(60.0 * self->sample_rate / interval) : 0.0f;
      if (bpm >= 30.0f && bpm <= 300.0f) {
        self->tap_bpm = self->has_tap ? 0.75f * self->tap_bpm + 0.25f * bpm : bpm;
        self->has_tap = true;
      } else {
        self->has_tap = false;
      }
    }
    self->last_tap_sample = self->sample_clock;
    self->has_last_tap = true;
  }
  self->tap_was_high = down;
}

static void
select_tempo(DubEcho* self, bool tap_source)
{
  if (tap_source) {
    self->bpm = self->has_tap ? self->tap_bpm : 120.0f;
    self->beat_unit = 4.0f;
    self->beats_per_bar = 4.0f;
  } else {
    self->bpm = self->host_bpm;
    self->beat_unit = self->host_beat_unit;
    self->beats_per_bar = self->host_beats_per_bar;
  }
}

static float
delay_time(const DubEcho* self, bool sync, int division, float free_time)
{
  if (!sync) {
    return free_time;
  }

  static const float quarter_notes[] = {
    0.5f, 0.75f, 1.0f / 3.0f,
    1.0f, 1.5f, 2.0f / 3.0f,
    2.0f, 3.0f, 4.0f / 3.0f
  };
  const float quarter_seconds = 60.0f / self->bpm * (self->beat_unit / 4.0f);
  const float beats = division == 9
                        ? self->beats_per_bar * 4.0f / self->beat_unit
                        : quarter_notes[division];
  return quarter_seconds * beats;
}

static float
read_delay(const float* buffer, uint32_t size, uint32_t write_pos, float delay)
{
  delay = fminf((float)(size - 2), fmaxf(1.0f, delay));
  float read_pos = (float)write_pos - delay;
  if (read_pos < 0.0f) {
    read_pos += (float)size;
  }
  const uint32_t index = (uint32_t)read_pos;
  const uint32_t next = index + 1 == size ? 0 : index + 1;
  const float fraction = read_pos - (float)index;
  return buffer[index] + fraction * (buffer[next] - buffer[index]);
}

static float
feedback_filter(float input, float* hp_state, float* lp_state,
                float hp_alpha, float lp_alpha)
{
  *hp_state += hp_alpha * (input - *hp_state);
  const float high_passed = input - *hp_state;
  *lp_state += lp_alpha * (high_passed - *lp_state);
  return *lp_state;
}

static float
alpha_for_cutoff(float frequency, double sample_rate)
{
  return 1.0f - expf(-TWO_PI * frequency / (float)sample_rate);
}

static void
render(DubEcho* self, uint32_t start, uint32_t end, float target_delay,
       const EchoParams* params)
{
  if (start == end) {
    return;
  }
  const float delay_step = (target_delay - self->delay_samples) / (float)(end - start);
  for (uint32_t i = start; i < end; ++i) {
    const float in_l = self->in_l ? self->in_l[i] : 0.0f;
    const float in_r = self->in_r ? self->in_r[i] : 0.0f;
    const float echo_l = read_delay(self->delay_l, self->delay_size, self->write_pos, self->delay_samples);
    const float echo_r = read_delay(self->delay_r, self->delay_size, self->write_pos, self->delay_samples);
    const float feed_l = feedback_filter(params->ping_pong ? echo_r : echo_l,
                                         &self->hp_l_state, &self->lp_l_state,
                                         params->hp_alpha, params->lp_alpha);
    const float feed_r = feedback_filter(params->ping_pong ? echo_l : echo_r,
                                         &self->hp_r_state, &self->lp_r_state,
                                         params->hp_alpha, params->lp_alpha);

    self->feedback_smooth += self->smooth_alpha * (params->feedback - self->feedback_smooth);
    self->drive_smooth += self->smooth_alpha * (params->drive - self->drive_smooth);
    self->mix_smooth += self->smooth_alpha * (params->mix - self->mix_smooth);

    self->delay_l[self->write_pos] = tanhf((in_l + feed_l * self->feedback_smooth) * self->drive_smooth);
    self->delay_r[self->write_pos] = tanhf((in_r + feed_r * self->feedback_smooth) * self->drive_smooth);
    self->out_l[i] = in_l * (1.0f - self->mix_smooth) + echo_l * self->mix_smooth;
    self->out_r[i] = in_r * (1.0f - self->mix_smooth) + echo_r * self->mix_smooth;

    self->write_pos = self->write_pos + 1 == self->delay_size ? 0 : self->write_pos + 1;
    self->delay_samples += delay_step;
  }
}

static LV2_Handle
instantiate(const LV2_Descriptor* descriptor, double rate, const char* path,
            const LV2_Feature* const* features)
{
  (void)descriptor;
  (void)path;
  if (!isfinite(rate) || rate < 8000.0 || rate > 768000.0) {
    return NULL;
  }

  const LV2_URID_Map* map = NULL;
  for (const LV2_Feature* const* feature = features; feature && *feature; ++feature) {
    if (!strcmp((*feature)->URI, LV2_URID__map)) {
      map = (const LV2_URID_Map*)(*feature)->data;
      break;
    }
  }
  if (!map) {
    return NULL;
  }

  DubEcho* self = (DubEcho*)calloc(1, sizeof(DubEcho));
  if (!self) {
    return NULL;
  }
  self->sample_rate = rate;
  self->bpm = self->host_bpm = self->tap_bpm = 120.0f;
  self->beat_unit = self->host_beat_unit = 4.0f;
  self->beats_per_bar = self->host_beats_per_bar = 4.0f;
  self->delay_size = (uint32_t)ceil(rate * MAX_DELAY_SECONDS) + 2;
  self->delay_l = (float*)calloc(self->delay_size, sizeof(float));
  self->delay_r = (float*)calloc(self->delay_size, sizeof(float));
  self->delay_samples = 0.375f * (float)rate;
  self->feedback_smooth = 0.55f;
  self->drive_smooth = 1.0f;
  self->mix_smooth = 1.0f;
  self->smooth_alpha = 1.0f - expf(-1.0f / (0.01f * (float)rate));

  self->uris.object = map->map(map->handle, LV2_ATOM__Object);
  self->uris.atom_float = map->map(map->handle, LV2_ATOM__Float);
  self->uris.atom_double = map->map(map->handle, LV2_ATOM__Double);
  self->uris.atom_int = map->map(map->handle, LV2_ATOM__Int);
  self->uris.position = map->map(map->handle, LV2_TIME__Position);
  self->uris.bpm = map->map(map->handle, LV2_TIME__beatsPerMinute);
  self->uris.beat_unit = map->map(map->handle, LV2_TIME__beatUnit);
  self->uris.beats_per_bar = map->map(map->handle, LV2_TIME__beatsPerBar);

  if (!self->delay_l || !self->delay_r || !self->uris.object ||
      !self->uris.atom_float || !self->uris.position || !self->uris.bpm) {
    free(self->delay_l);
    free(self->delay_r);
    free(self);
    return NULL;
  }
  return self;
}

static void
connect_port(LV2_Handle instance, uint32_t port, void* data)
{
  DubEcho* self = (DubEcho*)instance;
  switch (port) {
  case PORT_IN_L: self->in_l = (const float*)data; break;
  case PORT_IN_R: self->in_r = (const float*)data; break;
  case PORT_OUT_L: self->out_l = (float*)data; break;
  case PORT_OUT_R: self->out_r = (float*)data; break;
  case PORT_TIME: self->time = (const LV2_Atom_Sequence*)data; break;
  case PORT_DELAY: self->delay = (const float*)data; break;
  case PORT_SYNC: self->sync = (const float*)data; break;
  case PORT_DIVISION: self->division = (const float*)data; break;
  case PORT_FEEDBACK: self->feedback = (const float*)data; break;
  case PORT_THROW: self->throw_echo = (const float*)data; break;
  case PORT_DRIVE: self->drive = (const float*)data; break;
  case PORT_HP: self->hp = (const float*)data; break;
  case PORT_LP: self->lp = (const float*)data; break;
  case PORT_PING_PONG: self->ping_pong = (const float*)data; break;
  case PORT_MIX: self->mix = (const float*)data; break;
  case PORT_TAP: self->tap = (const float*)data; break;
  case PORT_TEMPO_SOURCE: self->tempo_source = (const float*)data; break;
  case PORT_BPM_OUT: self->bpm_out = (float*)data; break;
  }
}

static void
activate(LV2_Handle instance)
{
  DubEcho* self = (DubEcho*)instance;
  memset(self->delay_l, 0, self->delay_size * sizeof(float));
  memset(self->delay_r, 0, self->delay_size * sizeof(float));
  self->write_pos = 0;
  self->sample_clock = self->last_tap_sample = 0;
  self->has_last_tap = self->has_tap = self->tap_was_high = false;
  self->hp_l_state = self->hp_r_state = 0.0f;
  self->lp_l_state = self->lp_r_state = 0.0f;
  self->feedback_smooth = 0.55f;
  self->drive_smooth = 1.0f;
  self->mix_smooth = 1.0f;
}

static void
run(LV2_Handle instance, uint32_t n_samples)
{
  DubEcho* self = (DubEcho*)instance;
  if (!self->out_l || !self->out_r || !n_samples) {
    return;
  }

  const bool tap_source = control(self->tempo_source, 0.0f, 0.0f, 1.0f) >= 0.5f;
  record_tap(self, control(self->tap, 0.0f, 0.0f, 1.0f) >= 0.5f);
  select_tempo(self, tap_source);
  const float free_time = control(self->delay, 0.375f, 0.02f, MAX_DELAY_SECONDS);
  const bool sync = control(self->sync, 0.0f, 0.0f, 1.0f) >= 0.5f;
  const int division = (int)control(self->division, 3.0f, 0.0f, 9.0f);
  const bool throwing = control(self->throw_echo, 0.0f, 0.0f, 1.0f) >= 0.5f;
  const float drive_db = control(self->drive, 0.0f, 0.0f, 24.0f);
  const EchoParams params = {
    throwing ? 0.985f : control(self->feedback, 55.0f, 0.0f, 97.0f) * 0.01f,
    powf(10.0f, drive_db / 20.0f),
    alpha_for_cutoff(control(self->hp, 80.0f, 20.0f, 1000.0f), self->sample_rate),
    alpha_for_cutoff(fminf(control(self->lp, 7000.0f, 500.0f, 20000.0f),
                           (float)self->sample_rate * 0.45f), self->sample_rate),
    control(self->mix, 100.0f, 0.0f, 100.0f) * 0.01f,
    control(self->ping_pong, 0.0f, 0.0f, 1.0f) >= 0.5f
  };
  uint32_t cursor = 0;

  if (self->time && self->time->atom.size >= sizeof(LV2_Atom_Sequence_Body)) {
    LV2_ATOM_SEQUENCE_FOREACH(self->time, event) {
      if (event->body.type != self->uris.object ||
          event->body.size < sizeof(LV2_Atom_Object_Body) ||
          ((const LV2_Atom_Object*)&event->body)->body.otype != self->uris.position ||
          event->time.frames < 0 || (uint64_t)event->time.frames > n_samples) {
        continue;
      }
      uint32_t frame = (uint32_t)event->time.frames;
      if (frame < cursor) {
        frame = cursor;
      }
      const float target_delay = fminf(MAX_DELAY_SECONDS,
          fmaxf(0.02f, delay_time(self, sync, division, free_time))) * (float)self->sample_rate;
      render(self, cursor, frame, target_delay, &params);
      update_transport_event(self, event, !tap_source);
      cursor = frame;
    }
  }

  const float target_delay = fminf(MAX_DELAY_SECONDS,
      fmaxf(0.02f, delay_time(self, sync, division, free_time))) * (float)self->sample_rate;
  render(self, cursor, n_samples, target_delay, &params);
  if (self->bpm_out) {
    *self->bpm_out = self->bpm;
  }
  self->sample_clock += n_samples;
}

static void
cleanup(LV2_Handle instance)
{
  DubEcho* self = (DubEcho*)instance;
  free(self->delay_l);
  free(self->delay_r);
  free(self);
}

static const LV2_Descriptor descriptor = {
  PLUGIN_URI, instantiate, connect_port, activate, run, NULL, cleanup, NULL
};

LV2_SYMBOL_EXPORT
const LV2_Descriptor*
lv2_descriptor(uint32_t index)
{
  return index == 0 ? &descriptor : NULL;
}
