extends StaticBody3D
## Simple breakable target used to verify weapon and raycast interaction.

var health := 1

func _ready() -> void:
	var collider := CollisionShape3D.new()
	var shape := CapsuleShape3D.new()
	shape.radius = 0.42
	shape.height = 1.8
	collider.shape = shape
	collider.position.y = 0.9
	add_child(collider)
	var torso := MeshInstance3D.new()
	var mesh := CapsuleMesh.new()
	mesh.radius = 0.42
	mesh.height = 1.8
	torso.mesh = mesh
	torso.position.y = 0.9
	var material := StandardMaterial3D.new()
	material.albedo_color = Color("b65345")
	material.roughness = 0.8
	torso.material_override = material
	add_child(torso)

## Applies one hit and reports whether the target was newly eliminated.
func receive_hit(damage: int) -> bool:
	if health <= 0:
		return false
	health -= maxi(1, damage)
	if health <= 0:
		queue_free()
		return true
	return false
