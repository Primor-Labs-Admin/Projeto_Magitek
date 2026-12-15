extends SceneTree
func _initialize() -> void:
    call_deferred("run")
func run() -> void:
    if not ClassDB.class_exists("MagitekBridge"):
        push_error("MagitekBridge not registered")
        quit(1)
        return
    var core = ClassDB.instantiate("MagitekBridge")
    if not core.init_field(19,8,8) or not core.step(128,32) or core.read_memory(0,128).size() != 128 or core.character(0).size() != 37 or core.snapshot().frame != 32:
        push_error("Bridge smoke test failed")
        quit(1)
        return
    var tiles = PackedByteArray()
    tiles.resize(9)
    tiles.fill(0)
    var props = PackedByteArray()
    props.resize(512)
    props.fill(0)
    props[0] = 3
    props[256] = 15
    if not core.init_field(19,1,1):
        quit(1)
        return
    for frame in range(16):
        if not core.step_map(128,19,tiles,3,3,props,PackedByteArray(),3):
            push_error("Map-step smoke test failed")
            quit(1)
            return
    if core.snapshot().x != 2:
        quit(1)
        return
    var packed = load("res://main.tscn")
    if packed == null:
        quit(1)
        return
    root.add_child(packed.instantiate())
    await process_frame
    print("MAGITEK_SMOKE_OK")
    quit(0)
