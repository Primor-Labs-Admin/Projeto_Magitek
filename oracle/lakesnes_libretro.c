/* Oraculo secundario do Projeto Magitek: LakeSnes (MIT, sem patches) atras da API libretro.
 *
 * Existe para que magitek/libretro_host.py (que so conhece a API libretro) rode a ROM do FF6 num
 * segundo emulador independente. Nao faz parte do produto: o motor nativo nao o usa.
 * Cobre apenas o que o host usa: carregar ROM, rodar quadro, botoes da porta 0, WRAM, SRAM,
 * save state, video XRGB8888 256x224.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lakesnes/cart.h"
#include "lakesnes/snes.h"

#define RETRO_API_VERSION 1
#define RETRO_REGION_NTSC 0
#define RETRO_DEVICE_JOYPAD 1
#define RETRO_DEVICE_ID_JOYPAD_MASK 256
#define RETRO_MEMORY_SAVE_RAM 0
#define RETRO_MEMORY_SYSTEM_RAM 2
#define RETRO_ENVIRONMENT_SET_PIXEL_FORMAT 10
#define RETRO_PIXEL_FORMAT_XRGB8888 1

struct retro_game_info { const char* path; const void* data; size_t size; const char* meta; };
struct retro_system_info { const char* library_name; const char* library_version; const char* valid_extensions; bool need_fullpath; bool block_extract; };
struct retro_game_geometry { unsigned base_width, base_height, max_width, max_height; float aspect_ratio; };
struct retro_system_timing { double fps; double sample_rate; };
struct retro_system_av_info { struct retro_game_geometry geometry; struct retro_system_timing timing; };

typedef bool (*env_cb_t)(unsigned, void*);
typedef void (*video_cb_t)(const void*, unsigned, unsigned, size_t);
typedef void (*audio_cb_t)(int16_t, int16_t);
typedef size_t (*audio_batch_cb_t)(const int16_t*, size_t);
typedef void (*poll_cb_t)(void);
typedef int16_t (*input_cb_t)(unsigned, unsigned, unsigned, unsigned);

static env_cb_t g_env;
static video_cb_t g_video;
static audio_cb_t g_audio;
static audio_batch_cb_t g_audio_batch;
static poll_cb_t g_poll;
static input_cb_t g_input;
static Snes* g_snes;

/* Buffer do LakeSnes: 512x480, 4 bytes por pixel (B,G,R,A na memoria). */
static uint8_t g_px[512 * 480 * 4];
static uint32_t g_out[256 * 224];
static int16_t g_samples[2 * 640];
#define SAMPLES_PER_FRAME 534 /* 32040 Hz / ~60,0988 Hz */

void retro_set_environment(env_cb_t cb) { g_env = cb; }
void retro_set_video_refresh(video_cb_t cb) { g_video = cb; }
void retro_set_audio_sample(audio_cb_t cb) { g_audio = cb; }
void retro_set_audio_sample_batch(audio_batch_cb_t cb) { g_audio_batch = cb; }
void retro_set_input_poll(poll_cb_t cb) { g_poll = cb; }
void retro_set_input_state(input_cb_t cb) { g_input = cb; }
void retro_set_controller_port_device(unsigned port, unsigned device) { (void)port; (void)device; }

unsigned retro_api_version(void) { return RETRO_API_VERSION; }
void retro_init(void) {}
void retro_deinit(void) {
  if (g_snes) { snes_free(g_snes); g_snes = NULL; }
}

void retro_get_system_info(struct retro_system_info* info) {
  memset(info, 0, sizeof *info);
  info->library_name = "lakesnes-oracle";
  info->library_version = "048a0d7";
  info->valid_extensions = "sfc|smc";
  info->need_fullpath = false;
  info->block_extract = false;
}

void retro_get_system_av_info(struct retro_system_av_info* info) {
  info->geometry.base_width = 256;
  info->geometry.base_height = 224;
  info->geometry.max_width = 256;
  info->geometry.max_height = 224;
  info->geometry.aspect_ratio = 4.0f / 3.0f;
  info->timing.fps = 60.0988;
  info->timing.sample_rate = 32040.0;
}

bool retro_load_game(const struct retro_game_info* game) {
  if (!game || !game->data || !game->size) return false;
  const uint8_t* data = (const uint8_t*)game->data;
  size_t size = game->size;
  if ((size & 0x3FF) == 0x200) { data += 0x200; size -= 0x200; } /* cabecalho de copiador */
  if (g_snes) snes_free(g_snes);
  g_snes = snes_init();
  if (!g_snes) return false;
  if (!snes_loadRom(g_snes, data, (int)size)) { snes_free(g_snes); g_snes = NULL; return false; }
  if (g_env) { unsigned fmt = RETRO_PIXEL_FORMAT_XRGB8888; g_env(RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &fmt); }
  return true;
}

void retro_unload_game(void) {
  if (g_snes) { snes_free(g_snes); g_snes = NULL; }
}

void retro_reset(void) { if (g_snes) snes_reset(g_snes, true); }

void retro_run(void) {
  if (!g_snes) return;
  if (g_poll) g_poll();
  for (int b = 0; b < 12; b++) {
    /* Mesma ordem de bits nos dois lados: B,Y,SELECT,START,UP,DOWN,LEFT,RIGHT,A,X,L,R. */
    int pressed = g_input ? g_input(0, RETRO_DEVICE_JOYPAD, 0, (unsigned)b) : 0;
    snes_setButtonState(g_snes, 1, b, pressed != 0);
  }
  snes_runFrame(g_snes);
  snes_setPixels(g_snes, g_px);
  for (int y = 0; y < 224; y++)
    for (int x = 0; x < 256; x++) {
      const uint8_t* p = &g_px[((16 + y * 2) * 512 + x * 2) * 4];
      g_out[y * 256 + x] = ((uint32_t)p[2] << 16) | ((uint32_t)p[1] << 8) | p[0];
    }
  if (g_video) g_video(g_out, 256, 224, 256 * sizeof(uint32_t));
  snes_setSamples(g_snes, g_samples, SAMPLES_PER_FRAME);
  if (g_audio_batch) g_audio_batch(g_samples, SAMPLES_PER_FRAME);
}

size_t retro_serialize_size(void) { return g_snes ? (size_t)snes_saveState(g_snes, NULL) : 0; }
bool retro_serialize(void* data, size_t size) {
  if (!g_snes || size < retro_serialize_size()) return false;
  snes_saveState(g_snes, (uint8_t*)data);
  return true;
}
bool retro_unserialize(const void* data, size_t size) {
  return g_snes && snes_loadState(g_snes, (uint8_t*)data, (int)size);
}

void* retro_get_memory_data(unsigned id) {
  if (!g_snes) return NULL;
  if (id == RETRO_MEMORY_SYSTEM_RAM) return g_snes->ram;
  if (id == RETRO_MEMORY_SAVE_RAM) return g_snes->cart->ram;
  return NULL;
}
size_t retro_get_memory_size(unsigned id) {
  if (!g_snes) return 0;
  if (id == RETRO_MEMORY_SYSTEM_RAM) return sizeof g_snes->ram;
  if (id == RETRO_MEMORY_SAVE_RAM) return g_snes->cart->ram ? g_snes->cart->ramSize : 0;
  return 0;
}

unsigned retro_get_region(void) { return RETRO_REGION_NTSC; }
bool retro_load_game_special(unsigned type, const struct retro_game_info* info, size_t n) { (void)type; (void)info; (void)n; return false; }
void retro_cheat_reset(void) {}
void retro_cheat_set(unsigned index, bool enabled, const char* code) { (void)index; (void)enabled; (void)code; }
