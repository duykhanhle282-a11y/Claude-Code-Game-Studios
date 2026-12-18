import * as THREE from 'three';

const scene = new THREE.Scene();
scene.background = new THREE.Color(0x182935);
scene.fog = new THREE.Fog(0x182935, 20, 48);
const camera = new THREE.PerspectiveCamera(72, innerWidth / innerHeight, 0.1, 100);
camera.position.set(0, 1.65, 7.2);
const renderer = new THREE.WebGLRenderer({ antialias: true });
renderer.setPixelRatio(Math.min(devicePixelRatio, 2));
renderer.setSize(innerWidth, innerHeight);
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;
document.body.appendChild(renderer.domElement);
scene.add(new THREE.HemisphereLight(0xc5dbea, 0x292a2b, 2.0));
const sun = new THREE.DirectionalLight(0xffe4b0, 2.2);
sun.position.set(-5, 11, 7); sun.castShadow = true; scene.add(sun);

const mat = (color, roughness = 0.78, metalness = 0) => new THREE.MeshStandardMaterial({ color, roughness, metalness });
const floorMat = mat(0x414b4c); const wallMat = mat(0x87959a); const trimMat = mat(0x324451);
const woodMat = mat(0x704d35); const metalMat = mat(0x48545b, 0.45, 0.6); const glassMat = new THREE.MeshStandardMaterial({ color: 0x6d9cac, roughness: 0.18, metalness: 0.35 });
function box(name, size, position, material, parent = scene) {
  const mesh = new THREE.Mesh(new THREE.BoxGeometry(...size), material);
  mesh.name = name; mesh.position.set(...position); mesh.castShadow = true; mesh.receiveShadow = true; parent.add(mesh); return mesh;
}
function cylinder(name, radiusTop, radiusBottom, height, position, material, parent = scene) {
  const mesh = new THREE.Mesh(new THREE.CylinderGeometry(radiusTop, radiusBottom, height, 12), material);
  mesh.name = name; mesh.position.set(...position); mesh.castShadow = true; mesh.receiveShadow = true; parent.add(mesh); return mesh;
}

// Compact office interior and large windows.
box('office floor', [20, .2, 25], [0, -.12, 0], floorMat);
box('back wall', [20, 5, .35], [0, 2.4, -12.2], wallMat);
box('front wall', [20, 5, .35], [0, 2.4, 12.2], wallMat);
box('left wall', [.35, 5, 24.5], [-10, 2.4, 0], wallMat);
box('right wall', [.35, 5, 24.5], [10, 2.4, 0], wallMat);
box('back baseboard', [20, .28, .42], [0, .18, -11.92], trimMat);
box('left baseboard', [.42, .28, 24], [-9.78, .18, 0], trimMat);
// Frosted glass window panels on the left wall.
for (let z = -7; z <= 7; z += 7) {
  box('office window', [.06, 2.05, 4.8], [-9.78, 2.65, z], glassMat);
  box('window sill', [.48, .12, 4.95], [-9.73, 1.55, z], metalMat);
}
// Warm ceiling panels and hanging lights.
box('ceiling', [20, .25, 25], [0, 5.05, 0], mat(0xd0d0c4));
for (const z of [-7, 0, 7]) for (const x of [-5, 0, 5]) {
  cylinder('light stem', .025, .025, .42, [x, 4.65, z], metalMat);
  const lamp = box('ceiling light', [2.2, .13, 1.05], [x, 4.39, z], mat(0xffe9b8, .3));
  const light = new THREE.PointLight(0xffdda1, 38, 9); light.position.set(x, 4.15, z); scene.add(light);
}
// Workstations: wooden desks, drawers, monitors, keyboard slabs and office chairs.
for (const z of [3, -1.5, -5.8]) for (const x of [-5.7, 0, 5.7]) {
  box('desk top', [3.5, .16, 1.7], [x, 1.05, z], woodMat);
  for (const dx of [-1.45, 1.45]) for (const dz of [-.65, .65]) cylinder('desk leg', .055, .075, 1.0, [x + dx, .52, z + dz], metalMat);
  box('monitor', [1.1, .78, .12], [x, 1.58, z - .48], metalMat);
  box('monitor screen', [.94, .59, .025], [x, 1.61, z - .405], mat(0x417181, .32));
  box('keyboard', [.9, .045, .28], [x, 1.16, z + .2], mat(0x242a2e));
  cylinder('chair post', .06, .08, .52, [x, .48, z + 1.45], metalMat);
  box('chair seat', [1.05, .18, .95], [x, .68, z + 1.45], mat(0x394750));
  box('chair back', [1.05, 1.05, .16], [x, 1.22, z + 1.88], mat(0x394750));
}
// Reception counter and wall sign.
box('reception counter', [5.2, 1.15, 1.0], [0, .58, 9.6], woodMat);
box('reception face', [5.0, .75, .08], [0, .43, 9.08], mat(0x293b48));
box('sign backing', [5.4, 1.1, .16], [0, 3.45, -11.92], trimMat);

const targets = [];
const red = mat(0xb65345, .62);
for (let i = 0; i < 4; i++) {
  const x = -4.5 + i * 3;
  const group = new THREE.Group(); group.position.set(x, 0, -8.1 - (i % 2) * 1.2); group.userData.health = 1;
  const body = new THREE.Mesh(new THREE.CapsuleGeometry(.4, .95, 4, 10), red); body.position.y = 1.05; body.castShadow = true; body.userData.target = group; group.add(body);
  const head = new THREE.Mesh(new THREE.SphereGeometry(.24, 16, 12), mat(0xd1a888)); head.position.y = 1.83; head.castShadow = true; head.userData.target = group; group.add(head);
  scene.add(group); targets.push(group);
}
// Low-detail pistol model fixed to the camera for the FPS view.
const gun = new THREE.Group(); gun.position.set(.32, -.29, -.62); camera.add(gun); scene.add(camera);
const gunBody = new THREE.Mesh(new THREE.BoxGeometry(.15, .17, .48), metalMat); gun.add(gunBody);
const grip = new THREE.Mesh(new THREE.BoxGeometry(.11, .23, .14), woodMat); grip.position.set(0, -.17, .1); gun.add(grip);
const barrel = new THREE.Mesh(new THREE.CylinderGeometry(.035, .045, .29, 12), mat(0xa4a69b, .4, .7)); barrel.rotation.x = Math.PI / 2; barrel.position.z = -.35; gun.add(barrel);

const keys = new Set(); let yaw = 0, pitch = 0, ammo = 12, score = 0;
const scoreEl = document.querySelector('#score'), ammoEl = document.querySelector('#ammo'), startOverlay = document.querySelector('#start');
const raycaster = new THREE.Raycaster(); raycaster.far = 60;
document.querySelector('#enter').addEventListener('click', () => renderer.domElement.requestPointerLock());
document.addEventListener('pointerlockchange', () => { startOverlay.style.display = document.pointerLockElement ? 'none' : 'grid'; });
document.addEventListener('mousemove', e => {
  if (document.pointerLockElement !== renderer.domElement) return;
  yaw -= e.movementX * .0022; pitch = Math.max(-1.25, Math.min(1.25, pitch - e.movementY * .0022));
  camera.rotation.order = 'YXZ'; camera.rotation.set(pitch, yaw, 0);
});
document.addEventListener('keydown', e => keys.add(e.code));
document.addEventListener('keyup', e => keys.delete(e.code));
document.addEventListener('mousedown', e => {
  if (e.button !== 0 || document.pointerLockElement !== renderer.domElement) return;
  if (ammo <= 0) ammo = 12; else ammo--;
  raycaster.setFromCamera(new THREE.Vector2(0, 0), camera);
  const hit = raycaster.intersectObjects(targets.flatMap(t => t.children), false)[0];
  if (hit) {
    const target = hit.object.userData.target;
    if (target && target.parent) { scene.remove(target); score++; scoreEl.textContent = `Mục tiêu: ${score}/4`; }
  }
  ammoEl.textContent = ammo;
});
const clock = new THREE.Clock();
function animate() {
  requestAnimationFrame(animate); const dt = Math.min(clock.getDelta(), .05);
  const forward = new THREE.Vector3(-Math.sin(yaw), 0, -Math.cos(yaw));
  const right = new THREE.Vector3(Math.cos(yaw), 0, -Math.sin(yaw));
  const move = new THREE.Vector3();
  if (keys.has('KeyW')) move.add(forward); if (keys.has('KeyS')) move.sub(forward);
  if (keys.has('KeyD')) move.add(right); if (keys.has('KeyA')) move.sub(right);
  if (move.lengthSq()) { move.normalize().multiplyScalar(5.2 * dt); camera.position.add(move); }
  camera.position.x = THREE.MathUtils.clamp(camera.position.x, -9.2, 9.2);
  camera.position.z = THREE.MathUtils.clamp(camera.position.z, -11.2, 11.1);
  renderer.render(scene, camera);
}
animate();
addEventListener('resize', () => { camera.aspect = innerWidth / innerHeight; camera.updateProjectionMatrix(); renderer.setSize(innerWidth, innerHeight); });
