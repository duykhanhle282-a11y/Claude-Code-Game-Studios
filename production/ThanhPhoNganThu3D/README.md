# Thành Phố Ngân Thủ 3D — prototype

A small Godot 4 first-person 3D vertical slice using procedural meshes (no external assets): a Vietnamese city street, primitive-built pistol, movement, raycast shooting, four breakable training targets, and a minimal HUD.

## Run

Open this folder (`production/ThanhPhoNganThu3D`) as a Godot 4 project and press **F6/F5** (or run `project.godot`). Controls: **WASD** move, **mouse** aim, **left click** fire, **Esc** release the mouse; click to capture it again.

A matching interactive browser preview lives in `web-preview/`. Use `npm install` and `npm run dev` from that folder, then click **VÀO VĂN PHÒNG**; it uses Three.js as a standalone preview, not as a Godot export.

The supplied `reference/ThanhPhoNganThu_Code4_V17_4_SHA256_ED25519.cpp` is preserved as a large standalone console/server-oriented C++ foundation. This prototype captures its Vietnamese city/game identity and begins the separately marked 3D integration phase; it does **not** yet call into that C++ runtime. Authentication, online services, persistence, economy, vehicles and multiplayer are not wired into this Godot slice. Keep the C++ runtime authoritative until a deliberate bridge/API is designed.

## Current scope and next steps

This is an initial playable prototype, not a production-ready game. Next: connect authoritative player/world data, create real modular character and weapon assets, replace training targets with the intended NPC/combat loop, and add automated Godot validation. The current 3D shapes are generated in GDScript at runtime.
