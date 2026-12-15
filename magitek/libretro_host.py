"""Direct per-frame Libretro C API host via ctypes (snes9x_libretro.so)."""
from __future__ import annotations

import ctypes
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

import numpy as np
from PIL import Image

from . import EMU_DIR

RETRO_ENVIRONMENT_SET_PIXEL_FORMAT = 10
RETRO_PIXEL_FORMAT_0RGB1555 = 0
RETRO_PIXEL_FORMAT_XRGB8888 = 1
RETRO_PIXEL_FORMAT_RGB565 = 2

RETRO_DEVICE_JOYPAD = 1
RETRO_MEMORY_SAVE_RAM = 0
RETRO_MEMORY_SYSTEM_RAM = 2

BUTTON_BITS = {
    "B": 0, "Y": 1, "SELECT": 2, "START": 3,
    "UP": 4, "DOWN": 5, "LEFT": 6, "RIGHT": 7,
    "A": 8, "X": 9, "L": 10, "R": 11,
}


class RetroGameInfo(ctypes.Structure):
    _fields_ = [
        ("path", ctypes.c_char_p),
        ("data", ctypes.c_void_p),
        ("size", ctypes.c_size_t),
        ("meta", ctypes.c_char_p),
    ]


class RetroSystemInfo(ctypes.Structure):
    _fields_ = [
        ("library_name", ctypes.c_char_p),
        ("library_version", ctypes.c_char_p),
        ("valid_extensions", ctypes.c_char_p),
        ("need_fullpath", ctypes.c_bool),
        ("block_extract", ctypes.c_bool),
    ]


class LibretroHost:
    """Headless, deterministic, frame-accurate Libretro SNES host."""

    def __init__(self, core_path: Path = EMU_DIR / "snes9x_libretro.so") -> None:
        if not core_path.exists():
            raise FileNotFoundError(f"Libretro core not found: {core_path}")
        self.core_path = core_path
        self.lib = ctypes.CDLL(str(core_path))
        self.pixel_format = RETRO_PIXEL_FORMAT_0RGB1555
        self.joypad_mask = 0
        self.last_frame_rgb: Optional[np.ndarray] = None
        self.audio_samples: List[int] = []
        self.rom_loaded = False
        self.frame_count = 0
        self._bind_api()
        self._bind_callbacks()

    def _bind_api(self) -> None:
        self.lib.retro_init.argtypes = []
        self.lib.retro_deinit.argtypes = []
        self.lib.retro_get_system_info.argtypes = [ctypes.POINTER(RetroSystemInfo)]
        self.lib.retro_load_game.argtypes = [ctypes.POINTER(RetroGameInfo)]
        self.lib.retro_load_game.restype = ctypes.c_bool
        self.lib.retro_unload_game.argtypes = []
        self.lib.retro_run.argtypes = []
        self.lib.retro_serialize_size.restype = ctypes.c_size_t
        self.lib.retro_serialize.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        self.lib.retro_serialize.restype = ctypes.c_bool
        self.lib.retro_unserialize.argtypes = [ctypes.c_void_p, ctypes.c_size_t]
        self.lib.retro_unserialize.restype = ctypes.c_bool
        self.lib.retro_get_memory_data.argtypes = [ctypes.c_uint]
        self.lib.retro_get_memory_data.restype = ctypes.c_void_p
        self.lib.retro_get_memory_size.argtypes = [ctypes.c_uint]
        self.lib.retro_get_memory_size.restype = ctypes.c_size_t

    def _bind_callbacks(self) -> None:
        ENV_CB = ctypes.CFUNCTYPE(ctypes.c_bool, ctypes.c_uint, ctypes.c_void_p)
        VID_CB = ctypes.CFUNCTYPE(None, ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint, ctypes.c_size_t)
        AUD_CB = ctypes.CFUNCTYPE(None, ctypes.c_int16, ctypes.c_int16)
        AUDB_CB = ctypes.CFUNCTYPE(ctypes.c_size_t, ctypes.POINTER(ctypes.c_int16), ctypes.c_size_t)
        INP_POLL_CB = ctypes.CFUNCTYPE(None)
        INP_STATE_CB = ctypes.CFUNCTYPE(ctypes.c_int16, ctypes.c_uint, ctypes.c_uint, ctypes.c_uint, ctypes.c_uint)

        def on_env(cmd: int, data: int) -> bool:
            if cmd == RETRO_ENVIRONMENT_SET_PIXEL_FORMAT and data:
                fmt = ctypes.c_uint.from_address(data).value
                if fmt in (RETRO_PIXEL_FORMAT_XRGB8888, RETRO_PIXEL_FORMAT_RGB565, RETRO_PIXEL_FORMAT_0RGB1555):
                    self.pixel_format = fmt
                    return True
            return False

        def on_video(data: int, width: int, height: int, pitch: int) -> None:
            if not data or width == 0 or height == 0:
                return
            if self.pixel_format == RETRO_PIXEL_FORMAT_XRGB8888:
                raw = (ctypes.c_uint8 * (height * pitch)).from_address(data)
                arr = np.frombuffer(raw, dtype=np.uint8).reshape((height, pitch // 4, 4))[:, :width, :3]
                self.last_frame_rgb = arr[:, :, ::-1].copy()
            elif self.pixel_format in (RETRO_PIXEL_FORMAT_RGB565, RETRO_PIXEL_FORMAT_0RGB1555):
                raw = (ctypes.c_uint16 * (height * (pitch // 2))).from_address(data)
                arr = np.frombuffer(raw, dtype=np.uint16).reshape((height, pitch // 2))[:, :width]
                rgb565 = self.pixel_format == RETRO_PIXEL_FORMAT_RGB565
                r = ((arr >> (11 if rgb565 else 10)) & 0x1F) * 255 // 31
                g = ((arr >> 5) & (0x3F if rgb565 else 0x1F)) * 255 // (63 if rgb565 else 31)
                b = (arr & 0x1F) * 255 // 31
                self.last_frame_rgb = np.stack([r, g, b], axis=-1).astype(np.uint8)

        def on_audio(left: int, right: int) -> None:
            self.audio_samples.extend((left, right))

        def on_audio_batch(data_ptr: Any, frames: int) -> int:
            if data_ptr and frames:
                self.audio_samples.extend(data_ptr[i] for i in range(frames * 2))
            return frames

        def on_poll() -> None:
            pass

        def on_input(port: int, device: int, index: int, btn_id: int) -> int:
            if port == 0 and device == RETRO_DEVICE_JOYPAD:
                if btn_id == 256:  # RETRO_DEVICE_ID_JOYPAD_MASK
                    return self.joypad_mask
                return 1 if (self.joypad_mask & (1 << btn_id)) else 0
            return 0

        self._cb_env = ENV_CB(on_env)
        self._cb_vid = VID_CB(on_video)
        self._cb_aud = AUD_CB(on_audio)
        self._cb_audb = AUDB_CB(on_audio_batch)
        self._cb_poll = INP_POLL_CB(on_poll)
        self._cb_inp = INP_STATE_CB(on_input)

        self.lib.retro_set_environment(self._cb_env)
        self.lib.retro_set_video_refresh(self._cb_vid)
        self.lib.retro_set_audio_sample(self._cb_aud)
        self.lib.retro_set_audio_sample_batch(self._cb_audb)
        self.lib.retro_set_input_poll(self._cb_poll)
        self.lib.retro_set_input_state(self._cb_inp)
        self.lib.retro_init()

    def system_info(self) -> Dict[str, str]:
        info = RetroSystemInfo()
        self.lib.retro_get_system_info(ctypes.byref(info))
        return {
            "name": (info.library_name or b"").decode("utf-8", "replace"),
            "version": (info.library_version or b"").decode("utf-8", "replace"),
            "extensions": (info.valid_extensions or b"").decode("utf-8", "replace"),
        }

    def load_rom(self, rom_bytes: bytes, rom_path: str = "ff6.sfc") -> None:
        buf = (ctypes.c_uint8 * len(rom_bytes)).from_buffer_copy(rom_bytes)
        self._rom_buf = buf
        gi = RetroGameInfo(
            path=rom_path.encode("utf-8"),
            data=ctypes.cast(buf, ctypes.c_void_p),
            size=len(rom_bytes),
            meta=None,
        )
        if not self.lib.retro_load_game(ctypes.byref(gi)):
            raise RuntimeError("retro_load_game failed")
        self.rom_loaded = True
        self.frame_count = 0

    def step(self, buttons: Tuple[str, ...] = (), frames: int = 1) -> None:
        if type(frames) is not int or not 0 <= frames <= 0xFFFFFFFF:
            raise ValueError("Invalid frame count")
        mask = 0
        for b in buttons:
            if b.upper() not in BUTTON_BITS:
                raise ValueError(f"Unknown button: {b}")
            mask |= 1 << BUTTON_BITS[b.upper()]
        self.joypad_mask = mask
        for _ in range(frames):
            self.lib.retro_run()
            self.frame_count += 1

    def read_wram(self) -> bytes:
        ptr = self.lib.retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)
        sz = self.lib.retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM)
        if not ptr or sz == 0:
            return b""
        return ctypes.string_at(ptr, sz)

    def read_sram(self) -> bytes:
        ptr = self.lib.retro_get_memory_data(RETRO_MEMORY_SAVE_RAM)
        sz = self.lib.retro_get_memory_size(RETRO_MEMORY_SAVE_RAM)
        if not ptr or sz == 0:
            return b""
        return ctypes.string_at(ptr, sz)

    def write_sram(self, sram: bytes) -> None:
        ptr = self.lib.retro_get_memory_data(RETRO_MEMORY_SAVE_RAM)
        sz = self.lib.retro_get_memory_size(RETRO_MEMORY_SAVE_RAM)
        if not ptr or sz == 0 or len(sram) != sz:
            raise ValueError("SRAM size mismatch or unavailable")
        ctypes.memmove(ptr, sram, sz)

    def save_state(self) -> bytes:
        sz = self.lib.retro_serialize_size()
        buf = (ctypes.c_uint8 * sz)()
        if not self.lib.retro_serialize(ctypes.cast(buf, ctypes.c_void_p), sz):
            raise RuntimeError("retro_serialize failed")
        return bytes(buf)

    def load_state(self, state: bytes) -> None:
        if not self.rom_loaded or len(state) != self.lib.retro_serialize_size():
            raise ValueError("Save state incompatible with loaded core")
        self.last_frame_rgb = None
        self.audio_samples.clear()
        buf = (ctypes.c_uint8 * len(state)).from_buffer_copy(state)
        if not self.lib.retro_unserialize(ctypes.cast(buf, ctypes.c_void_p), len(state)):
            raise RuntimeError("retro_unserialize failed")

    def save_screenshot(self, out_png: Path) -> None:
        if self.last_frame_rgb is None:
            raise RuntimeError("No frame rendered yet")
        out_png.parent.mkdir(parents=True, exist_ok=True)
        Image.fromarray(self.last_frame_rgb).save(out_png)

    def close(self) -> None:
        if self.rom_loaded:
            self.lib.retro_unload_game()
            self.rom_loaded = False
        if not getattr(self,"_closed",False):
            self.lib.retro_deinit()
            self._closed=True
