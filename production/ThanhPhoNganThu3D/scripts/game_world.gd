extends Node3D
## Builds a small procedural 3D city block and hosts the first-person prototype.

const PLAYER_SCENE := preload("res://scenes/player.tscn")

var status_label: Label
var score := 0

func _ready() -> void:
	_build_environment()
	_build_ground()
	_build_city()
	_build_targets()
	_build_ui()
	var player := PLAYER_SCENE.instantiate()
	player.position = Vector3(0, 1.1, 7)
	player.target_hit.connect(_on_target_hit)
	add_child(player)

func _build_environment() -> void:
	var environment := WorldEnvironment.new()
	var resource := Environment.new()
	resource.background_mode = Environment.BG_COLOR
	resource.background_color = Color("1c3447")
	resource.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	resource.ambient_light_color = Color("a5c4d7")
	resource.ambient_light_energy = 0.65
	environment.environment = resource
	add_child(environment)
	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-52, -28, 0)
	sun.light_energy = 1.35
	add_child(sun)

func _build_ground() -> void:
	var ground := StaticBody3D.new()
	ground.name = "Ground"
	var mesh := MeshInstance3D.new()
	var plane := PlaneMesh.new()
	plane.size = Vector2(100, 100)
	mesh.mesh = plane
	mesh.material_override = _material(Color("35474a"))
	ground.add_child(mesh)
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = Vector3(100, 0.2, 100)
	collision.shape = shape
	collision.position.y = -0.1
	ground.add_child(collision)
	add_child(ground)

func _build_city() -> void:
	# Training office: enclosed room, warm ceiling lights, workstations, and reception.
	var wall := _material(Color("87959a"))
	var trim := _material(Color("324451"))
	var wood := _material(Color("704d35"))
	var metal := _material(Color("48545b"))
	for spec in [
		[Vector3(20, 5, 0.35), Vector3(0, 2.4, -12.2)],
		[Vector3(20, 5, 0.35), Vector3(0, 2.4, 12.2)],
		[Vector3(0.35, 5, 24.5), Vector3(-10, 2.4, 0)],
		[Vector3(0.35, 5, 24.5), Vector3(10, 2.4, 0)]
	]:
		var wall_piece := _box(spec[0], wall)
		wall_piece.position = spec[1]
		add_child(wall_piece)
	var ceiling := MeshInstance3D.new()
	var ceiling_mesh := BoxMesh.new()
	ceiling_mesh.size = Vector3(20, 0.25, 25)
	ceiling.mesh = ceiling_mesh
	ceiling.position = Vector3(0, 5.05, 0)
	ceiling.material_override = _material(Color("c6c4b9"))
	add_child(ceiling)
	for z in [-7.0, 0.0, 7.0]:
		for x in [-5.0, 0.0, 5.0]:
			var light := OmniLight3D.new()
			light.position = Vector3(x, 4.0, z)
			light.light_color = Color("ffdda1")
			light.light_energy = 1.4
			light.omni_range = 9.0
			add_child(light)
	for z in [3.0, -1.5, -5.8]:
		for x in [-5.7, 0.0, 5.7]:
			var desk := _box(Vector3(3.5, 0.16, 1.7), wood)
			desk.position = Vector3(x, 1.05, z)
			add_child(desk)
			for dx in [-1.45, 1.45]:
				for dz in [-0.65, 0.65]:
					var leg := _box(Vector3(0.11, 1.0, 0.11), metal)
					leg.position = Vector3(x + dx, 0.52, z + dz)
					add_child(leg)
			var monitor := _box(Vector3(1.1, 0.78, 0.12), metal)
			monitor.position = Vector3(x, 1.58, z - 0.48)
			add_child(monitor)
			var screen := _box(Vector3(0.94, 0.59, 0.025), _material(Color("417181")))
			screen.position = Vector3(x, 1.61, z - 0.405)
			add_child(screen)
			var chair := _box(Vector3(1.0, 1.0, 0.8), _material(Color("394750")))
			chair.position = Vector3(x, 0.85, z + 1.45)
			add_child(chair)
	var counter := _box(Vector3(5.2, 1.15, 1.0), wood)
	counter.position = Vector3(0, 0.58, 9.6)
	add_child(counter)
	for z in [-7.0, 0.0, 7.0]:
		var window := MeshInstance3D.new()
		var window_mesh := BoxMesh.new()
		window_mesh.size = Vector3(0.06, 2.05, 4.8)
		window.mesh = window_mesh
		window.position = Vector3(-9.78, 2.65, z)
		window.material_override = _material(Color("6d9cac"))
		add_child(window)

func _build_targets() -> void:
	for i in range(4):
		var target := StaticBody3D.new()
		target.name = "TrainingTarget_%d" % i
		target.set_script(load("res://scripts/training_target.gd"))
		target.position = Vector3(-4.5 + i * 3.0, 0, -8.0 - (i % 2) * 4.0)
		add_child(target)

func _build_ui() -> void:
	var layer := CanvasLayer.new()
	add_child(layer)
	status_label = Label.new()
	status_label.position = Vector2(22, 18)
	status_label.add_theme_font_size_override("font_size", 18)
	status_label.add_theme_color_override("font_color", Color("f4e8c8"))
	status_label.text = "THÀNH PHỐ NGÂN THỦ  |  Mục tiêu: 0/4\nWASD di chuyển · Chuột ngắm · Click bắn · ESC mở chuột"
	layer.add_child(status_label)
	var crosshair := Label.new()
	crosshair.text = "+"
	crosshair.set_anchors_preset(Control.PRESET_CENTER)
	crosshair.position = Vector2(-8, -16)
	crosshair.add_theme_font_size_override("font_size", 28)
	crosshair.add_theme_color_override("font_color", Color("f6d27a"))
	layer.add_child(crosshair)

func _on_target_hit() -> void:
	score += 1
	status_label.text = "THÀNH PHỐ NGÂN THỦ  |  Mục tiêu: %d/4\nWASD di chuyển · Chuột ngắm · Click bắn · ESC mở chuột" % score

func _box(size: Vector3, color: Color) -> StaticBody3D:
	var body := StaticBody3D.new()
	var mesh_instance := MeshInstance3D.new()
	var mesh := BoxMesh.new()
	mesh.size = size
	mesh_instance.mesh = mesh
	mesh_instance.material_override = _material(color)
	body.add_child(mesh_instance)
	var collision := CollisionShape3D.new()
	var shape := BoxShape3D.new()
	shape.size = size
	collision.shape = shape
	body.add_child(collision)
	return body

func _material(color: Color) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	material.roughness = 0.82
	return material
