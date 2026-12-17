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
	var rng := RandomNumberGenerator.new()
	rng.seed = 280417
	for i in range(14):
		var side := -1.0 if i % 2 == 0 else 1.0
		var z := -18.0 + float(i) * 3.0
		var height := rng.randf_range(5.0, 13.0)
		var width := rng.randf_range(4.0, 7.0)
		var building := _box(Vector3(width, height, 2.4), Color("263b4b" if i % 3 else "3c4650"))
		building.position = Vector3(side * 12.0, height * 0.5, z)
		add_child(building)
		for floor_index in range(int(height / 2.6)):
			var window := MeshInstance3D.new()
			var window_mesh := BoxMesh.new()
			window_mesh.size = Vector3(width * 0.55, 0.65, 0.05)
			window.mesh = window_mesh
			window.material_override = _material(Color("d3a95c") if (i + floor_index) % 3 == 0 else Color("568096"))
			window.position = Vector3(side * 12.0, 1.5 + floor_index * 2.4, z + 1.23)
			add_child(window)
	var road := MeshInstance3D.new()
	var road_mesh := BoxMesh.new()
	road_mesh.size = Vector3(9.5, 0.03, 70)
	road.mesh = road_mesh
	road.position = Vector3(0, 0.015, -5)
	road.material_override = _material(Color("222a30"))
	add_child(road)
	for n in range(19):
		var stripe := MeshInstance3D.new()
		var stripe_mesh := BoxMesh.new()
		stripe_mesh.size = Vector3(0.16, 0.04, 1.4)
		stripe.mesh = stripe_mesh
		stripe.position = Vector3(0, 0.04, -36 + n * 3.4)
		stripe.material_override = _material(Color("d7c9a5"))
		add_child(stripe)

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
