// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "../src/dub_echo.c"

typedef struct {
  LV2_Atom_Event event;
  LV2_Atom_Object_Body object;
  LV2_Atom_Property_Body bpm_property;
  float bpm_value;
  uint32_t pad;
} TempoEvent;

static LV2_URID
map_uri(void* handle, const char* uri)
{
  (void)handle;
  uint32_t hash = 2166136261u;
  for (const unsigned char* c = (const unsigned char*)uri; *c; ++c) {
    hash = (hash ^ *c) * 16777619u;
  }
  return hash ? hash : 1;
}

static void
connect_controls(const LV2_Descriptor* descriptor, LV2_Handle instance,
                 float* delay, float* sync, float* division, float* feedback,
                 float* throw_echo, float* drive, float* hp, float* lp,
                 float* ping_pong, float* mix)
{
  const float* controls[] = {
    delay, sync, division, feedback, throw_echo, drive, hp, lp, ping_pong, mix
  };
  for (uint32_t i = 0; i < 10; ++i) {
    descriptor->connect_port(instance, PORT_DELAY + i, (void*)controls[i]);
  }
}

int
main(void)
{
  DubEcho timing = {
    .bpm = 120.0f, .host_bpm = 120.0f,
    .beat_unit = 4.0f, .host_beat_unit = 4.0f,
    .beats_per_bar = 4.0f, .host_beats_per_bar = 4.0f
  };
  assert(fabsf(delay_time(&timing, true, 3, 0.0f) - 0.5f) < 0.001f);
  assert(fabsf(delay_time(&timing, true, 4, 0.0f) - 0.75f) < 0.001f);
  assert(fabsf(delay_time(&timing, true, 9, 0.0f) - 2.0f) < 0.001f);

  timing.uris.object = map_uri(NULL, LV2_ATOM__Object);
  timing.uris.atom_float = map_uri(NULL, LV2_ATOM__Float);
  timing.uris.position = map_uri(NULL, LV2_TIME__Position);
  timing.uris.bpm = map_uri(NULL, LV2_TIME__beatsPerMinute);
  timing.uris.beat_unit = map_uri(NULL, LV2_TIME__beatUnit);
  timing.uris.beats_per_bar = map_uri(NULL, LV2_TIME__beatsPerBar);
  TempoEvent tempo = {0};
  tempo.event.body.type = timing.uris.object;
  tempo.event.body.size = sizeof(tempo.object) + sizeof(tempo.bpm_property) + sizeof(float) + sizeof(uint32_t);
  tempo.object.otype = timing.uris.position;
  tempo.bpm_property.key = timing.uris.bpm;
  tempo.bpm_property.value.type = timing.uris.atom_float;
  tempo.bpm_property.value.size = sizeof(float);
  tempo.bpm_value = 90.0f;
  update_transport_event(&timing, &tempo.event, true);
  assert(fabsf(timing.bpm - 90.0f) < 0.001f);
  assert(fabsf(delay_time(&timing, true, 3, 0.0f) - 60.0f / 90.0f) < 0.001f);

  DubEcho tapped = {.sample_rate = 48000.0};
  record_tap(&tapped, true);
  tapped.sample_clock = 100;
  record_tap(&tapped, false);
  tapped.sample_clock = 24000;
  record_tap(&tapped, true);
  assert(tapped.has_tap && fabsf(tapped.tap_bpm - 120.0f) < 0.01f);
  select_tempo(&tapped, true);
  assert(fabsf(delay_time(&tapped, true, 3, 0.0f) - 0.5f) < 0.001f);

  LV2_URID_Map map = {NULL, map_uri};
  LV2_Feature map_feature = {LV2_URID__map, &map};
  const LV2_Feature* features[] = {&map_feature, NULL};
  const LV2_Descriptor* descriptor = lv2_descriptor(0);
  LV2_Handle instance = descriptor->instantiate(descriptor, 48000.0, NULL, features);
  assert(instance);

  LV2_Atom_Sequence time = {
    {sizeof(LV2_Atom_Sequence_Body), 1}, {0, 0}
  };
  float delay = 0.02f, sync = 0.0f, division = 3.0f;
  float feedback = 55.0f, throw_echo = 0.0f, drive = 0.0f;
  float hp = 20.0f, lp = 18000.0f, ping_pong = 0.0f, mix = 100.0f;
  float tap = 0.0f, tempo_source = 1.0f, bpm_out = 0.0f;
  float in_l[256], in_r[256], out_l[256], out_r[256];
  descriptor->connect_port(instance, PORT_IN_L, in_l);
  descriptor->connect_port(instance, PORT_IN_R, in_r);
  descriptor->connect_port(instance, PORT_OUT_L, out_l);
  descriptor->connect_port(instance, PORT_OUT_R, out_r);
  descriptor->connect_port(instance, PORT_TIME, &time);
  connect_controls(descriptor, instance, &delay, &sync, &division, &feedback,
                   &throw_echo, &drive, &hp, &lp, &ping_pong, &mix);
  descriptor->connect_port(instance, PORT_TAP, &tap);
  descriptor->connect_port(instance, PORT_TEMPO_SOURCE, &tempo_source);
  descriptor->connect_port(instance, PORT_BPM_OUT, &bpm_out);

  descriptor->activate(instance);
  float first_echo = 0.0f;
  for (unsigned block = 0; block < 5; ++block) {
    memset(in_l, 0, sizeof(in_l));
    memset(in_r, 0, sizeof(in_r));
    if (block == 0) in_l[0] = 1.0f;
    descriptor->run(instance, 256);
    for (unsigned i = 0; i < 256; ++i) first_echo = fmaxf(first_echo, out_l[i]);
  }
  assert(first_echo > 0.5f);

  descriptor->activate(instance);
  ping_pong = 1.0f;
  float right_echo = 0.0f;
  for (unsigned block = 0; block < 9; ++block) {
    memset(in_l, 0, sizeof(in_l));
    memset(in_r, 0, sizeof(in_r));
    if (block == 0) in_l[0] = 1.0f;
    descriptor->run(instance, 256);
    for (unsigned i = 0; i < 256; ++i) right_echo = fmaxf(right_echo, out_r[i]);
  }
  assert(right_echo > 0.05f);

  descriptor->activate(instance);
  ping_pong = 0.0f;
  throw_echo = 1.0f;
  float peak = 0.0f;
  for (unsigned block = 0; block < 80; ++block) {
    for (unsigned i = 0; i < 256; ++i) {
      in_l[i] = in_r[i] = 1.0f;
    }
    descriptor->run(instance, 256);
    for (unsigned i = 0; i < 256; ++i) {
      assert(isfinite(out_l[i]) && isfinite(out_r[i]));
      peak = fmaxf(peak, fmaxf(fabsf(out_l[i]), fabsf(out_r[i])));
    }
  }
  assert(peak <= 1.0f);
  assert(fabsf(bpm_out - 120.0f) < 0.001f);

  descriptor->cleanup(instance);
  return 0;
}
