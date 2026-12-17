extends CharacterBody3D
## Basic first-person movement and raycast weapon for the playable prototype.

signal target_hit

@export var walk_speed: float = 6.0
@export var mouse_sensitivity: float = 0.0022
@export var weapon_damage: int = 1

var camera: Camera3D
var pitch := 0.0
var ammunition := 12
var cooldown := 0.0

func _ready() -> void:
	_build_collision()
	camera = Camera3D.new()
	camera.position = Vector3(0, 0.62, 0)
	camera.current = true
	add_child(camera)
	_build_weapon()
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func _physics_process(delta: float) -> void:
	cooldown = maxf(0.0, cooldown - delta)
	var input := Input.get_vector("move_left", "move_right", "move_forward", "move_back")
	var direction := (transform.basis * Vector3(input.x, 0, input.y)).normalized()
	velocity.x = direction.x * walk_speed
	velocity.z = direction.z * walk_speed
	if not is_on_floor():
		velocity.y -= 9.8 * delta
	else:
		velocity.y = 0.0
	move_and_slide()
	if Input.is_action_just_pressed("fire"):
		_fire()

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		rotate_y(-event.relative.x * mouse_sensitivity)
		pitch = clampf(pitch - event.relative.y * mouse_sensitivity, -1.35, 1.35)
		camera.rotation.x = pitch
	elif event.is_action_pressed("ui_cancel"):
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	elif event is InputEventMouseButton and event.pressed and Input.mouse_mode == Input.MOUSE_MODE_VISIBLE:
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED

func _fire() -> void:
	if cooldown > 0.0 or ammunition <= 0:
		return
	cooldown = 0.22
	ammunition -= 1
	var query := PhysicsRayQueryParameters3D.create(camera.global_position, camera.global_position - camera.global_basis.z * 60.0)
	query.collide_with_areas = true
	var result := get_world_3d().direct_space_state.intersect_ray(query)
	if result.has("collider"):
		var collider: Object = result.collider
		if collider.has_method("receive_hit") and collider.receive_hit(weapon_damage):
			target_hit.emit()
	if ammunition == 0:
		ammunition = 12

func _build_collision() -> void:
	var collision := CollisionShape3D.new()
	var capsule := CapsuleShape3D.new()
	capsule.radius = 0.34
	capsule.height = 1.8
	collision.shape = capsule
	add_child(collision)

func _build_weapon() -> void:
	var weapon := Node3D.new()
	weapon.position = Vector3(0.28, -0.28, -0.55)
	camera.add_child(weapon)
	var body := MeshInstance3D.new()
	var body_mesh := BoxMesh.new()
	body_mesh.size = Vector3(0.14, 0.16, 0.52)
	body.mesh = body_mesh
	body.material_override = _weapon_material(Color("303a40"))
	weapon.add_child(body)
	var grip := MeshInstance3D.new()
	var grip_mesh := BoxMesh.new()
	grip_mesh.size = Vector3(0.11, 0.22, 0.13)
	grip.mesh = grip_mesh
	grip.position = Vector3(0, -0.17, 0.1)
	grip.material_override = _weapon_material(Color("6a4932"))
	weapon.add_child(grip)
	var barrel := MeshInstance3D.new()
	var barrel_mesh := CylinderMesh.new()
	barrel_mesh.top_radius = 0.035
	barrel_mesh.bottom_radius = 0.045
	barrel_mesh.height = 0.3
	barrel.mesh = barrel_mesh
	barrel.rotation.x = PI / 2
	barrel.position.z = -0.36
	barrel.material_override = _weapon_material(Color("a4a69b"))
	weapon.add_child(barrel)

func _weapon_material(color: Color) -> StandardMaterial3D:
	var material := StandardMaterial3D.new()
	material.albedo_color = color
	metallic_if_possible(material)
	return material

func metallic_if_possible(material: StandardMaterial3D) -> void:
	material.metallic = 0.45
	material.roughness = 0.55
