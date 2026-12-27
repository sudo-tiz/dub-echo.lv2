// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "../src/dub_echo.c"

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
  DubEcho timing = {.bpm = 120.0f, .beat_unit = 4.0f, .beats_per_bar = 4.0f};
  assert(fabsf(delay_time(&timing, true, 3, 0.0f) - 0.5f) < 0.001f);
  assert(fabsf(delay_time(&timing, true, 4, 0.0f) - 0.75f) < 0.001f);
  assert(fabsf(delay_time(&timing, true, 9, 0.0f) - 2.0f) < 0.001f);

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
  float in_l[256], in_r[256], out_l[256], out_r[256];
  descriptor->connect_port(instance, PORT_IN_L, in_l);
  descriptor->connect_port(instance, PORT_IN_R, in_r);
  descriptor->connect_port(instance, PORT_OUT_L, out_l);
  descriptor->connect_port(instance, PORT_OUT_R, out_r);
  descriptor->connect_port(instance, PORT_TIME, &time);
  connect_controls(descriptor, instance, &delay, &sync, &division, &feedback,
                   &throw_echo, &drive, &hp, &lp, &ping_pong, &mix);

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

  descriptor->cleanup(instance);
  return 0;
}
