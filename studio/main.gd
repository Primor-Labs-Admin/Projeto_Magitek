extends Control
var core: Object
var status: Label
var canvas: Control
var data: Dictionary = {}
var catalog: Dictionary = {}
var tabs: TabContainer
var local_dir = "res://local_assets/"
var blocked: Dictionary = {}
var auto_step = false
var tick = 0.0
func _ready() -> void:
    var layout = VBoxContainer.new()
    add_child(layout)
    layout.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT, Control.PRESET_MODE_MINSIZE, 20)
    var title = Label.new()
    title.text = "MAGITEK STUDIO / GD35 — experimental"
    title.add_theme_font_size_override("font_size", 24)
    layout.add_child(title)
    status = Label.new()
    layout.add_child(status)
    tabs = TabContainer.new()
    tabs.size_flags_vertical = Control.SIZE_EXPAND_FILL
    layout.add_child(tabs)
    if ClassDB.class_exists("MagitekBridge"):
        core = ClassDB.instantiate("MagitekBridge")
        core.init_field(19, 8, 8)
    load_catalog()
    make_field()
    make_memory()
    make_catalog("Personagens", "actors")
    make_catalog("Mapas", "maps")
    make_catalog("Eventos", "events")
    make_field_resources()
    make_battle()
    make_saves()
    make_display()
    refresh()
func panel(name_text: String) -> VBoxContainer:
    var v = VBoxContainer.new()
    v.name = name_text
    tabs.add_child(v)
    return v
func note(parent: Control, message: String) -> void:
    var l = Label.new()
    l.text = message
    l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
    parent.add_child(l)
func button(parent: Control, caption: String, callback: Callable) -> Button:
    var b = Button.new()
    b.text = caption
    b.pressed.connect(callback)
    parent.add_child(b)
    return b
func load_catalog() -> void:
    if FileAccess.file_exists(local_dir + "catalog.json"):
        var value = JSON.parse_string(FileAccess.get_file_as_string(local_dir + "catalog.json"))
        if value is Dictionary:
            catalog = value
func make_field() -> void:
    var v = panel("Campo / colisões")
    note(v, "Grade sintética. Clique para marcar obstáculos de projeto; não altera colisões do motor.")
    var row = HBoxContainer.new()
    v.add_child(row)
    for pair in [["Reset",-1],["Campo",-2],["←",64],["→",128],["↑",16],["↓",32],["Menu",512],["Voltar",1],["Frame",0]]:
        button(row,pair[0],action.bind(pair[1]))
    var toggle = CheckButton.new()
    toggle.text = "Avanço automático experimental (60 Hz)"
    toggle.toggled.connect(func(on): auto_step = on)
    v.add_child(toggle)
    canvas = Control.new()
    canvas.custom_minimum_size = Vector2(360,340)
    canvas.size_flags_vertical = Control.SIZE_EXPAND_FILL
    canvas.draw.connect(draw_grid)
    canvas.gui_input.connect(grid_input)
    v.add_child(canvas)
    button(v,"Exportar obstáculos sintéticos",export_grid)
func grid_input(event: InputEvent) -> void:
    if event is InputEventMouseButton and event.pressed and event.button_index == MOUSE_BUTTON_LEFT:
        var p = Vector2i(floor((event.position.x-12)/20),floor((event.position.y-12)/20))
        if p.x >= 0 and p.x < 16 and p.y >= 0 and p.y < 16:
            var key = "%s,%s" % [p.x,p.y]
            if blocked.has(key): blocked.erase(key)
            else: blocked[key] = true
            canvas.queue_redraw()
func export_grid() -> void:
    var f = FileAccess.open("user://collision_draft.json",FileAccess.WRITE)
    if f: f.store_string(JSON.stringify({"synthetic":true,"blocked":blocked}))
func action(mask: int) -> void:
    if core == null: return
    if mask == -1: core.reset()
    elif mask == -2: core.init_field(19,8,8)
    else:
        core.step(mask,1 if mask in [0,1,512] else 32)
        if mask != 0: core.step(0,1)
    refresh()
func _process(delta: float) -> void:
    if not auto_step or core == null: return
    tick += delta
    var frames = mini(int(tick*60),6)
    if frames > 0:
        tick = fmod(tick,1.0/60.0)
        var mask = 0
        if Input.is_action_pressed("ui_left"): mask |= 64
        if Input.is_action_pressed("ui_right"): mask |= 128
        if Input.is_action_pressed("ui_up"): mask |= 16
        if Input.is_action_pressed("ui_down"): mask |= 32
        core.step(mask,frames)
        refresh()
func refresh() -> void:
    if core == null: status.text = "Extensão ausente. Catálogos locais disponíveis sem motor."
    else:
        data = core.snapshot()
        status.text = "Frame %s | modo %s | mapa %s | tile (%s, %s) | Gil %s" % [data.frame,data.mode,data.map,data.x,data.y,data.gil]
    if canvas: canvas.queue_redraw()
func draw_grid() -> void:
    var origin = Vector2(12,12)
    for i in range(17):
        canvas.draw_line(origin+Vector2(i*20,0),origin+Vector2(i*20,320),Color(0.25,0.35,0.4))
        canvas.draw_line(origin+Vector2(0,i*20),origin+Vector2(320,i*20),Color(0.25,0.35,0.4))
    for key in blocked:
        var xy = key.split(",")
        canvas.draw_rect(Rect2(origin+Vector2(int(xy[0]),int(xy[1]))*20,Vector2(20,20)),Color(0.7,0.2,0.2,0.5))
    if not data.is_empty() and data.mode in [2,3] and data.x < 16 and data.y < 16:
        canvas.draw_rect(Rect2(origin+Vector2(data.x,data.y)*20+Vector2(2,2),Vector2(16,16)),Color(0.9,0.7,0.2))
func make_memory() -> void:
    var v = panel("Memória")
    note(v,"WRAM: endereço hexadecimal relativo a 7E:0000, leitura de 128 bytes.")
    var address = LineEdit.new()
    address.text = "1600"
    v.add_child(address)
    var output = TextEdit.new()
    output.editable = false
    output.size_flags_vertical = Control.SIZE_EXPAND_FILL
    button(v,"Ler memória",func():
        if core == null or not address.text.is_valid_hex_number(): return
        var start = address.text.hex_to_int()
        var bytes: PackedByteArray = core.read_memory(start,128)
        output.text = bytes.hex_encode())
    v.add_child(output)
    var slot = SpinBox.new()
    slot.max_value = 15
    v.add_child(slot)
    button(v,"Ler registro de ator (37 bytes)",func():
        if core != null:
            var raw: PackedByteArray = core.character(int(slot.value))
            output.text = raw.hex_encode())
func make_catalog(title: String, key: String) -> void:
    var v = panel(title)
    note(v,"Dados locais da ROM. Mapas: visualização de IDs de tiles, não gráficos originais. Eventos: ponteiros, não execução.")
    var rows: Array = catalog.get(key,[])
    var select = OptionButton.new()
    v.add_child(select)
    var output = RichTextLabel.new()
    output.fit_content = true
    v.add_child(output)
    var tex = TextureRect.new()
    tex.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
    tex.custom_minimum_size = Vector2(384,240)
    tex.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
    tex.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
    v.add_child(tex)
    for r in rows: select.add_item(str(r.get("name",r.get("id",r.get("map","?")))))
    var show_row = func(i):
        var r: Dictionary = rows[i]
        output.text = JSON.stringify(r,"  ")
        if r.has("image"):
            var im = Image.load_from_file(local_dir+str(r.image))
            if im != null and not im.is_empty(): tex.texture = ImageTexture.create_from_image(im)
    if key == "events":
        var draft = TextEdit.new()
        draft.placeholder_text = "Anotações de evento (não executáveis)"
        draft.custom_minimum_size = Vector2(300,100)
        v.add_child(draft)
        button(v,"Salvar anotação local",func():
            if rows.is_empty(): return
            var f = FileAccess.open("user://event_%03d.txt" % int(rows[select.selected].map),FileAccess.WRITE)
            if f: f.store_string(draft.text))
    select.item_selected.connect(show_row)
    if not rows.is_empty(): show_row.call(0)
    else: note(v,"Execute tools/studio_import.py com sua ROM para gerar o catálogo.")
func make_battle() -> void:
    var v = panel("Combate")
    note(v,"Funções isoladas de variação e defesa. Não é um combate completo.")
    var fields: Array[SpinBox] = []
    for pair in [["Dano base",65535,200],["Aleatório",255,128],["Defesa",255,100]]:
        note(v,pair[0])
        var s = SpinBox.new()
        s.max_value = pair[1]
        s.value = pair[2]
        v.add_child(s)
        fields.append(s)
    var result = Label.new()
    button(v,"Calcular",func():
        if core != null: result.text = str(core.damage_preview(int(fields[0].value),int(fields[1].value),int(fields[2].value))))
    v.add_child(result)
func make_saves() -> void:
    var v = panel("Salvamentos")
    note(v,"Importação de WRAM bruta de 131072 bytes; não é um save state de emulador. Modo escolhido manualmente.")
    var mode = OptionButton.new()
    for m in ["Boot","Título","Campo","Menu","Batalha"]: mode.add_item(m)
    mode.select(2)
    v.add_child(mode)
    var dialog = FileDialog.new()
    dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
    dialog.access = FileDialog.ACCESS_FILESYSTEM
    add_child(dialog)
    dialog.file_selected.connect(func(path):
        if core != null and FileAccess.get_file_as_bytes(path).size() == 131072:
            core.load_wram(FileAccess.get_file_as_bytes(path),mode.selected,0,0)
            refresh())
    button(v,"Abrir WRAM",func(): dialog.popup_centered_ratio(0.8))

func make_display() -> void:
    var v = panel("Vídeo / áudio")
    note(v,"Redimensionamento da interface, não widescreen do jogo. Áudio local opcional, sem emulação SPC.")
    button(v,"Janela 4:3",func(): get_window().size = Vector2i(960,720))
    button(v,"Janela 16:9",func(): get_window().size = Vector2i(1152,648))
    var player = AudioStreamPlayer.new()
    v.add_child(player)
    var dialog = FileDialog.new()
    dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILE
    dialog.access = FileDialog.ACCESS_FILESYSTEM
    dialog.add_filter("*.ogg", "Ogg Vorbis")
    add_child(dialog)
    dialog.file_selected.connect(func(path):
        var stream = AudioStreamOggVorbis.load_from_file(path)
        if stream != null:
            player.stream = stream
            player.play())
    button(v,"Reproduzir OGG local",func(): dialog.popup_centered_ratio(0.8))
    button(v,"Parar áudio",func(): player.stop())

func make_field_resources() -> void:
    var v = panel("Recursos de campo")
    note(v, "Camadas BG1/BG2/BG3, composição e poses experimentais. Movimento opcional com terrenos reais. Não é uma cena jogável.")
    if not FileAccess.file_exists(local_dir + "field_catalog.json"):
        note(v, "Gere o catálogo com tools/studio_field.py e a ROM privada.")
        return
    var imported = JSON.parse_string(FileAccess.get_file_as_string(local_dir + "field_catalog.json"))
    if not imported is Dictionary:
        return
    var category = OptionButton.new()
    for name_text in ["BG1", "BG2", "BG3", "Composição", "Poses"]: category.add_item(name_text)
    v.add_child(category)
    var selector = OptionButton.new()
    v.add_child(selector)
    var info = Label.new()
    v.add_child(info)
    var controls = HBoxContainer.new()
    v.add_child(controls)
    var values: Array[SpinBox] = []
    for spec in [["X",127],["Y",127],["Altura",3]]:
        var caption = Label.new()
        caption.text = spec[0]
        controls.add_child(caption)
        var field = SpinBox.new()
        field.max_value = spec[1]
        controls.add_child(field)
        values.append(field)
    var direction = OptionButton.new()
    for d in ["Norte","Leste","Sul","Oeste"]: direction.add_item(d)
    controls.add_child(direction)
    var occupied = CheckButton.new()
    occupied.text = "Ocupado"
    controls.add_child(occupied)
    var probe_result = Label.new()
    v.add_child(probe_result)
    button(controls,"Testar passagem",func():
        if core == null or category.selected == 4 or selector.selected < 0:
            probe_result.text = "Selecione mapa e carregue a extensão."
            return
        var row: Dictionary = imported.maps[selector.selected]
        if not row.has("tiles") or not row.has("terrain"):
            probe_result.text = "Mapa sem camada BG1 interpretável."
            return
        var tile_bytes = str(row.tiles).hex_decode()
        var prop_bytes = str(row.terrain).hex_decode()
        var answer: int = core.probe_map_move(tile_bytes,int(row.width),int(row.height),prop_bytes,int(values[0].value),int(values[1].value),int(values[2].value),occupied.button_pressed,direction.selected+1)
        probe_result.text = ["Bloqueado", "Permitido"][answer] if answer in [0,1] else "Entrada inválida"
    )
    button(v,"Inicializar posição no mapa (teste)",func():
        if core == null or category.selected == 4 or selector.selected < 0: return
        var row: Dictionary = imported.maps[selector.selected]
        if not row.has("tiles") or not row.has("terrain"): return
        if int(values[0].value) >= int(row.width) or int(values[1].value) >= int(row.height):
            probe_result.text = "Posição fora do mapa."
            return
        auto_step = false
        core.init_field(int(row.id),int(values[0].value),int(values[1].value))
        refresh())
    button(v,"Mover um tile com colisão",func():
        if core == null or category.selected == 4 or selector.selected < 0: return
        var row: Dictionary = imported.maps[selector.selected]
        if not row.has("tiles") or not row.has("terrain"): return
        var snap: Dictionary = core.snapshot()
        if int(snap.map) != int(row.id) or int(snap.mode) != 2:
            probe_result.text = "Inicialize o mapa primeiro."
            return
        var occ = PackedByteArray()
        var masks = [16,128,32,64]
        var dx = [0,1,0,-1][direction.selected]
        var dy = [-1,0,1,0][direction.selected]
        var nx = int(snap.x)+dx
        var ny = int(snap.y)+dy
        if occupied.button_pressed and nx >= 0 and ny >= 0 and nx < int(row.width) and ny < int(row.height):
            occ.resize(int(row.width)*int(row.height))
            occ.fill(0)
            occ[ny*int(row.width)+nx] = 1
        var tile_bytes = str(row.tiles).hex_decode()
        var prop_bytes = str(row.terrain).hex_decode()
        for frame in range(16):
            if not core.step_map(masks[direction.selected] if frame==0 else 0,int(row.id),tile_bytes,int(row.width),int(row.height),prop_bytes,occ,int(values[2].value)):
                probe_result.text = "Contexto de mapa rejeitado."
                refresh()
                return
        refresh()
        probe_result.text = "Posição após teste: (%s, %s)" % [data.x,data.y]
    )
    button(v,"Consultar NPCs e destinos",func():
        if category.selected == 4 or selector.selected < 0: return
        var row: Dictionary = imported.maps[selector.selected]
        var dest: Array = []
        for e in row.short + row.long:
            if not dest.has(int(e.target)): dest.append(int(e.target))
        dest.sort()
        var visible = 0
        var has_context = core != null and int(core.snapshot().map) == int(row.id) and int(core.snapshot().mode) == 2
        if has_context:
            var flags: PackedByteArray = core.read_memory(0x1ee0,32)
            if flags.size() == 32:
                for npc in row.npcs:
                    if npc.has("switch") and (flags[int(npc.switch)>>3] & (1<<(int(npc.switch)&7))): visible += 1
        probe_result.text = "Destinos brutos: %s | NPCs: %s | flags iniciais: %s" % [str(dest),row.npcs.size(),str(visible) if has_context else "sem contexto"]
    )
    var image_view = TextureRect.new()
    image_view.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
    image_view.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
    image_view.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
    image_view.size_flags_vertical = Control.SIZE_EXPAND_FILL
    v.add_child(image_view)
    var show_item = func(i):
        var rows: Array = imported.actors if category.selected == 4 else imported.maps
        if i < 0 or i >= rows.size(): return
        var r: Dictionary = rows[i]
        var key = ["bg1", "bg2", "bg3", "composite", "image"][category.selected]
        var filename: String = str(r.get(key,""))
        if category.selected in [2,3]:
            filename = "%s_%03x.png" % [key,int(r.id)]
        image_view.texture = null
        if filename != "" and FileAccess.file_exists(local_dir + filename):
            var im = Image.load_from_file(local_dir + filename)
            if im != null and not im.is_empty(): image_view.texture = ImageTexture.create_from_image(im)
        if category.selected == 4:
            info.text = "%s | paleta %s | %s poses" % [r.name, r.palette, r.positions.size()]
        else:
            info.text = "Mapa %s | NPCs %s | baús %s | saídas %s | gatilhos %s" % [r.id,r.npcs.size(),r.chests.size(),r.short.size()+r.long.size(),r.events.size()]
    var rebuild = func(_i):
        selector.clear()
        var rows: Array = imported.actors if category.selected == 4 else imported.maps
        for r in rows: selector.add_item(str(r.get("name", r.id)))
        if not rows.is_empty():
            selector.select(0)
            show_item.call(0)
    category.item_selected.connect(rebuild)
    selector.item_selected.connect(show_item)
    rebuild.call(0)
