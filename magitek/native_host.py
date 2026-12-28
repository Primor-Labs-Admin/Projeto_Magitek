"""Python ctypes host for Magitek C99 native engine (native/build/libmagitek.so)."""
from __future__ import annotations

import ctypes
from pathlib import Path
from typing import Any, Dict, Tuple

from . import ROOT
BUTTON_BITS = {
    "B": 0, "Y": 1, "SELECT": 2, "START": 3,
    "UP": 4, "DOWN": 5, "LEFT": 6, "RIGHT": 7,
    "A": 8, "X": 9, "L": 10, "R": 11,
}

LIBMAGITEK_PATH = ROOT / "native" / "build" / "libmagitek.so"


class MagitekStateStruct(ctypes.Structure):
    _fields_ = [
        ("wram", ctypes.c_uint8 * (128 * 1024)),
        ("sram", ctypes.c_uint8 * (8 * 1024)),
        ("frame_count", ctypes.c_uint32),
        ("joypad", ctypes.c_uint16),
        ("prev_joypad", ctypes.c_uint16),
        ("mode", ctypes.c_int),
        ("initialized", ctypes.c_uint8),
    ]


class MagitekNativeHost:
    def __init__(self, lib_path: Path = LIBMAGITEK_PATH) -> None:
        if not lib_path.exists():
            raise FileNotFoundError(f"Native library not built: {lib_path}")
        self.lib = ctypes.CDLL(str(lib_path))
        self.lib.magitek_abi_version.argtypes = []
        self.lib.magitek_abi_version.restype = ctypes.c_uint32
        self.lib.magitek_state_size.argtypes = []
        self.lib.magitek_state_size.restype = ctypes.c_size_t
        if self.lib.magitek_abi_version() != 4 or self.lib.magitek_state_size() != ctypes.sizeof(MagitekStateStruct):
            raise RuntimeError("Incompatible Magitek ABI; rebuild native engine")
        self.state = MagitekStateStruct()
        self.lib.magitek_reset.argtypes = [ctypes.POINTER(MagitekStateStruct)]
        self.lib.magitek_load_wram.argtypes = [ctypes.POINTER(MagitekStateStruct), ctypes.c_void_p, ctypes.c_size_t]
        self.lib.magitek_load_sram.argtypes = [ctypes.POINTER(MagitekStateStruct), ctypes.c_void_p, ctypes.c_size_t]
        self.lib.magitek_step.argtypes = [ctypes.POINTER(MagitekStateStruct), ctypes.c_uint16, ctypes.c_uint32]
        self.lib.magitek_field_init.argtypes = [ctypes.POINTER(MagitekStateStruct), ctypes.c_uint16, ctypes.c_uint8, ctypes.c_uint8]
        self.lib.magitek_get_map_id.restype = ctypes.c_uint16
        self.lib.magitek_get_player_x.restype = ctypes.c_uint8
        self.lib.magitek_get_player_y.restype = ctypes.c_uint8
        self.lib.magitek_get_gil.restype = ctypes.c_uint32
        self.lib.magitek_get_rng.restype = ctypes.c_uint8
        for name in ("magitek_reset", "magitek_step", "magitek_field_init"):
            getattr(self.lib, name).restype = None
        for name in ("magitek_get_map_id", "magitek_get_player_x", "magitek_get_player_y", "magitek_get_gil", "magitek_get_rng"):
            getattr(self.lib, name).argtypes = [ctypes.POINTER(MagitekStateStruct)]
        P=ctypes.POINTER(MagitekStateStruct)
        for name in ("magitek_load_wram", "magitek_load_sram"):
            getattr(self.lib,name).restype=ctypes.c_int
        signatures={
            "magitek_step_map":([P,ctypes.c_uint16,ctypes.c_uint16,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_uint8],ctypes.c_int),
            "magitek_step_map_timed":([P,ctypes.c_uint16,ctypes.c_uint16,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_uint,ctypes.c_uint,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_uint8],ctypes.c_int),
            "magitek_set_context":([P,ctypes.c_int,ctypes.c_uint32,ctypes.c_uint16],ctypes.c_int),
            "magitek_get_saved_map_word":([P],ctypes.c_uint16),
            "magitek_party_object_offset":([P],ctypes.c_int),
            "magitek_refresh_party_tile":([P],ctypes.c_int),
            "magitek_move_party_fixed":([P,ctypes.c_int16,ctypes.c_int16],ctypes.c_int),
            "magitek_object_velocity":([ctypes.c_uint8,ctypes.c_uint8,ctypes.POINTER(ctypes.c_int16),ctypes.POINTER(ctypes.c_int16)],ctypes.c_int),
            "magitek_can_enter_tile":([ctypes.c_uint8]*6,ctypes.c_int),
            "magitek_player_cardinal_speed":([ctypes.c_uint8]*2,ctypes.c_uint8),
            "magitek_bg_movement_ready":([ctypes.c_uint8]*3,ctypes.c_int),
            "magitek_inc_steps":([P],None),
            "magitek_field_rand":([P,ctypes.c_void_p,ctypes.c_size_t],ctypes.c_int),
            "magitek_get_character":([P,ctypes.c_uint,ctypes.c_void_p,ctypes.c_size_t],ctypes.c_int),
            "magitek_inventory_count":([P,ctypes.c_uint8],ctypes.c_int),
            "magitek_inventory_add":([P,ctypes.c_uint8,ctypes.c_uint8],ctypes.c_int),
            "magitek_inventory_take":([P,ctypes.c_uint8],ctypes.c_int),
            "magitek_give_gil":([P,ctypes.c_uint16],ctypes.c_int),
            "magitek_take_gil":([P,ctypes.c_uint16],ctypes.c_int),
            "magitek_damage_fraction":([ctypes.c_uint16,ctypes.c_uint8],ctypes.c_uint16),
            "magitek_damage_variance":([ctypes.c_uint16,ctypes.c_uint8],ctypes.c_uint16),
            "magitek_damage_defense":([ctypes.c_uint16,ctypes.c_uint8],ctypes.c_uint16),
            "magitek_damage_cap":([ctypes.c_uint16,ctypes.c_uint16],ctypes.c_uint16),
        }
        for name,(args,result) in signatures.items():
            fn=getattr(self.lib,name);fn.argtypes=args;fn.restype=result
        self.lib.magitek_reset(ctypes.byref(self.state))

    def step_map(self, buttons, map_id, tiles, width, height, properties, z=0, occupancy=None, timed=False):
        if type(map_id) is not int or not 0 <= map_id <= 1023 or type(z) is not int or not 0 <= z <= 3 or not 1 <= width <= 128 or not 1 <= height <= 128:
            raise ValueError("Invalid map context")
        mask=0
        for key in buttons:
            if key.upper() not in BUTTON_BITS: raise ValueError(f"Unknown button: {key}")
            mask |= 1 << BUTTON_BITS[key.upper()]
        tiles,properties=bytes(tiles),bytes(properties)
        occupancy=None if occupancy is None else bytes(occupancy)
        rc=(self.lib.magitek_step_map_timed if timed else self.lib.magitek_step_map)(ctypes.byref(self.state),mask,map_id,tiles,len(tiles),width,height,properties,len(properties),occupancy,0 if occupancy is None else len(occupancy),z)
        if rc: raise ValueError("Map context rejected")

    def load_wram(self, wram: bytes) -> None:
        if len(wram) != len(self.state.wram):
            raise ValueError("WRAM size mismatch")
        buf = (ctypes.c_uint8 * len(wram)).from_buffer_copy(wram)
        if self.lib.magitek_load_wram(ctypes.byref(self.state), ctypes.cast(buf, ctypes.c_void_p), len(wram)) != 0:
            raise RuntimeError("Native WRAM import rejected")

    def load_sram(self, sram: bytes) -> None:
        if len(sram) != len(self.state.sram):
            raise ValueError("SRAM size mismatch")
        buf = (ctypes.c_uint8 * len(sram)).from_buffer_copy(sram)
        if self.lib.magitek_load_sram(ctypes.byref(self.state), ctypes.cast(buf, ctypes.c_void_p), len(sram)) != 0:
            raise RuntimeError("Native SRAM import rejected")

    def step(self, buttons: Tuple[str, ...] = (), frames: int = 1) -> None:
        if type(frames) is not int or not 0 <= frames <= 0xFFFFFFFF:
            raise ValueError("Invalid frame count")
        mask = 0
        for b in buttons:
            if b.upper() not in BUTTON_BITS:
                raise ValueError(f"Unknown button: {b}")
            mask |= 1 << BUTTON_BITS[b.upper()]
        self.lib.magitek_step(ctypes.byref(self.state), mask, frames)

    def set_context(self, mode: int, frame: int, buttons: Tuple[str, ...] = ()) -> None:
        if type(mode) is not int or not 0 <= mode <= 4 or type(frame) is not int or not 0 <= frame <= 0xffffffff:
            raise ValueError("Invalid native context")
        mask=0
        for b in buttons:
            if b.upper() not in BUTTON_BITS: raise ValueError(f"Unknown button: {b}")
            mask |= 1 << BUTTON_BITS[b.upper()]
        if self.lib.magitek_set_context(ctypes.byref(self.state),mode,frame,mask): raise ValueError("Native context rejected")

    def snapshot(self) -> Dict[str, Any]:
        p = ctypes.byref(self.state)
        return {
            "maps": int(self.lib.magitek_get_map_id(p)) if self.state.mode == 2 else None,
            "position": (int(self.lib.magitek_get_player_x(p)), int(self.lib.magitek_get_player_y(p))) if self.state.mode == 2 else None,
            "saved_map_word": int(self.lib.magitek_get_saved_map_word(p)),
            "gil": int(self.lib.magitek_get_gil(p)),
            "frame": int(self.state.frame_count),
            "mode": int(self.state.mode),
        }
