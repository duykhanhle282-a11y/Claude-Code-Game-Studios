import * as THREE from 'three';

const scene = new THREE.Scene();
scene.background = new THREE.Color(0x111c26);
scene.fog = new THREE.Fog(0x111c26, 22, 52);
const camera = new THREE.PerspectiveCamera(48, innerWidth / innerHeight, .1, 100);
const renderer = new THREE.WebGLRenderer({ antialias: true });
renderer.setPixelRatio(Math.min(devicePixelRatio, 2)); renderer.setSize(innerWidth, innerHeight);
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap;
document.body.appendChild(renderer.domElement);
scene.add(new THREE.HemisphereLight(0xc6dce7, 0x29333a, 2.0));
const key = new THREE.DirectionalLight(0xffe4b1, 2.1); key.position.set(-7, 13, 9); key.castShadow = true; scene.add(key);
const fill = new THREE.PointLight(0x56b9c9, 22, 24); fill.position.set(0, 4, -2); scene.add(fill);

const material = (color, roughness=.7, metalness=0) => new THREE.MeshStandardMaterial({ color, roughness, metalness });
const floorMat=material(0x293a40), wallMat=material(0x3d515b), glassMat=new THREE.MeshPhysicalMaterial({color:0x508192,transparent:true,opacity:.26,roughness:.18,metalness:.25}), wood=material(0x79583e), dark=material(0x18232a), metal=material(0x68777a,.38,.58);
function box(size,pos,mat,parent=scene){const m=new THREE.Mesh(new THREE.BoxGeometry(...size),mat);m.position.set(...pos);m.castShadow=true;m.receiveShadow=true;parent.add(m);return m;}
function cyl(rt,rb,h,pos,mat,parent=scene){const m=new THREE.Mesh(new THREE.CylinderGeometry(rt,rb,h,24),mat);m.position.set(...pos);m.castShadow=true;m.receiveShadow=true;parent.add(m);return m;}

// Open-plan project studio, conference hub, and five individual workstations.
box([24,.3,22],[0,-.2,0],floorMat);
box([24,.24,.35],[0,5,-11],wallMat); box([.35,5,22],[-12,2.3,0],wallMat); box([.35,5,22],[12,2.3,0],wallMat);
box([24,.12,22],[0,5.2,0],material(0x202e34));
for(let x=-8;x<=8;x+=4){box([.06,2.8,.1],[x,2.8,-10.78],material(0x9cb1ae));box([.06,2.8,.1],[x,2.8,10.78],material(0x9cb1ae));}
// Glass meeting-room partition, leaving the front open.
box([.12,3,7],[-7,1.45,-5],glassMat); box([6,.12,7],[-4,3,-5],glassMat); box([.12,3,7],[-1,1.45,-5],glassMat);
for(const [x,z] of [[-8,-7],[0,-7],[8,-7],[-8,7],[0,7],[8,7]]){
  box([2.1,.12,1.1],[x,4.78,z],material(0xe7d5a9,.3));
  const lamp=new THREE.PointLight(0xffd991,13,7);lamp.position.set(x,4.5,z);scene.add(lamp);
}
// Central coordinator's round table and presentation wall.
cyl(2.15,.95,.22,[0,.9,0],wood);cyl(.16,.28,.82,[0,.44,0],metal);
for(let i=0;i<5;i++){const a=i*Math.PI*2/5;cyl(.08,.1,.8,[Math.cos(a)*1.55,.4,Math.sin(a)*1.55],metal);}
box([5.8,2.6,.16],[0,2.4,-10.72],dark);
box([4.8,1.7,.04],[0,2.55,-10.6],material(0x234753));

const agents=[
 {id:'lead',name:'Điều phối viên',role:'Trưởng nhóm · phân rã yêu cầu & tổng hợp',task:'Chia sprint: dựng vertical slice 3D',status:'Điều phối',pos:[0,0,0],color:0xe0b75f,lead:true},
 {id:'godot',name:'Godot Engineer',role:'Agent con · gameplay & tích hợp engine',task:'Dựng controller và scene Godot',status:'Đang làm',pos:[-7.5,0,1.0],color:0x55bfd1},
 {id:'artist',name:'3D Artist',role:'Agent con · không gian & tài sản',task:'Blockout văn phòng và props',status:'Đang làm',pos:[7.5,0,1.0],color:0xd67f62},
 {id:'designer',name:'Game Designer',role:'Agent con · loop chơi & đặc tả',task:'Viết nhiệm vụ và tiêu chí hoàn thành',status:'Chờ giao',pos:[-7.5,0,7.0],color:0x91bd79},
 {id:'qa',name:'QA Tester',role:'Agent con · kiểm thử & báo lỗi',task:'Kiểm tra build và luồng tương tác',status:'Chờ giao',pos:[7.5,0,7.0],color:0xa98cce},
];
const agentMeshes=[];const links=[];const assignableTasks=['Dựng scene văn phòng 3D','Tạo model nhân vật low-poly','Làm bảng giao việc và trạng thái','Kiểm thử điều khiển và va chạm','Tích hợp gameplay prototype'];
function labelSprite(text,color){const c=document.createElement('canvas');c.width=512;c.height=128;const ctx=c.getContext('2d');ctx.fillStyle='#101a22e8';ctx.strokeStyle=`#${color.toString(16).padStart(6,'0')}`;ctx.lineWidth=5;ctx.beginPath();ctx.roundRect(8,8,496,112,20);ctx.fill();ctx.stroke();ctx.font='bold 34px system-ui';ctx.fillStyle='#eef1e8';ctx.textAlign='center';ctx.textBaseline='middle';ctx.fillText(text,256,66);const tex=new THREE.CanvasTexture(c);const sprite=new THREE.Sprite(new THREE.SpriteMaterial({map:tex,transparent:true,depthTest:false}));sprite.scale.set(3.3,.82,1);return sprite;}
function makeAgent(a){
 const g=new THREE.Group();g.position.set(...a.pos);g.userData.agent=a;
 const suit=material(a.color,.42,.12),face=material(0xd8b69a),shoe=material(0x202a30);
 const torso=new THREE.Mesh(new THREE.CapsuleGeometry(.39,.62,4,10),suit);torso.position.y=1.17;torso.castShadow=true;g.add(torso);
 const head=new THREE.Mesh(new THREE.SphereGeometry(.27,20,16),face);head.position.y=1.93;head.castShadow=true;g.add(head);
 const visor=new THREE.Mesh(new THREE.BoxGeometry(.35,.10,.07),material(0x183741,.25,.45));visor.position.set(0,1.95,.235);g.add(visor);
 for(const s of [-1,1]){const arm=new THREE.Mesh(new THREE.CapsuleGeometry(.11,.43,4,8),suit);arm.position.set(s*.48,1.2,0);arm.rotation.z=s*.15;g.add(arm);const leg=new THREE.Mesh(new THREE.CapsuleGeometry(.13,.42,4,8),shoe);leg.position.set(s*.17,.48,0);g.add(leg);}
 const ring=new THREE.Mesh(new THREE.TorusGeometry(.62,.035,8,40),new THREE.MeshBasicMaterial({color:a.color}));ring.rotation.x=Math.PI/2;ring.position.y=.06;g.add(ring);
 const statusColor=a.status==='Đang làm'?0x64d99b:a.status==='Điều phối'?0xf4cc70:0x9ca9aa;
 const orb=new THREE.Mesh(new THREE.SphereGeometry(.09,12,10),new THREE.MeshBasicMaterial({color:statusColor}));orb.position.set(.45,2.1,.1);g.add(orb);
 const label=labelSprite(a.name,a.color);label.position.set(0,2.65,0);g.add(label);
 const deskX=a.pos[0],deskZ=a.pos[2]+1.9;
 box([3.0,.15,1.25],[deskX,.92,deskZ],wood);
 for(const dx of [-1.25,1.25])for(const dz of [-.48,.48])cyl(.045,.055,.9,[deskX+dx,.45,deskZ+dz],metal);
 box([1.05,.72,.09],[deskX,1.36,deskZ-.40],dark);
 box([.9,.55,.025],[deskX,1.37,deskZ-.345],material(0x2b6470,.25));
 box([.82,.035,.22],[deskX,1.04,deskZ+.12],metal);
 cyl(.48,.48,.18,[deskX,.52,deskZ+1.12],dark);cyl(.06,.08,.48,[deskX,.27,deskZ+1.12],metal);
 scene.add(g);agentMeshes.push(g);
}
for(const a of agents)makeAgent(a);
for(let i=1;i<agents.length;i++){
 const points=[new THREE.Vector3(...agents[0].pos).add(new THREE.Vector3(0,2.15,0)),new THREE.Vector3(...agents[i].pos).add(new THREE.Vector3(0,2.05,0))];
 const geo=new THREE.BufferGeometry().setFromPoints(points);const line=new THREE.Line(geo,new THREE.LineDashedMaterial({color:agents[i].color,dashSize:.22,gapSize:.15,transparent:true,opacity:.82}));line.computeLineDistances();scene.add(line);links.push(line);
}
// Interaction: inspect an agent and allocate one of the queued tasks.
const raycaster=new THREE.Raycaster(),pointer=new THREE.Vector2();let selected=null;const panel=document.querySelector('#detail'),select=document.querySelector('#task-select');
for(const t of assignableTasks){const o=document.createElement('option');o.value=t;o.textContent=t;select.appendChild(o);}
function selectAgent(agent){selected=agent;document.querySelector('#agent-name').textContent=agent.name;document.querySelector('#agent-role').textContent=agent.role;document.querySelector('#agent-task').textContent=`Trạng thái: ${agent.status}\nViệc hiện tại: ${agent.task}`;panel.style.display='block';}
renderer.domElement.addEventListener('pointerdown',e=>{if(e.button!==0)return;pointer.set(e.clientX/innerWidth*2-1,-(e.clientY/innerHeight)*2+1);raycaster.setFromCamera(pointer,camera);const hits=raycaster.intersectObjects(agentMeshes,true);if(hits.length)selectAgent(hits[0].object.parent?.userData.agent||hits[0].object.parent?.parent?.userData.agent||hits[0].object.parent?.parent?.parent?.userData.agent);});
document.querySelector('#assign').addEventListener('click',()=>{if(!selected)return;selected.task=select.value;selected.status='Đang làm';document.querySelector('#agent-task').textContent=`Trạng thái: ${selected.status}\nViệc hiện tại: ${selected.task}`;document.querySelector('#task-count').textContent=`${agents.filter(a=>a.status==='Đang làm').length} nhiệm vụ đang chạy`;});
document.querySelector('#agent-count').textContent=`${agents.length} agent · 1 trưởng nhóm · ${agents.length-1} agent con`;
document.querySelector('#task-count').textContent=`${agents.filter(a=>a.status==='Đang làm').length} nhiệm vụ đang chạy`;
// Orbit camera with drag and wheel; no external controls dependency.
let azimuth=0.55,elevation=.77,radius=19,dragging=false,lastX=0,lastY=0;
function updateCamera(){camera.position.set(Math.sin(azimuth)*radius,Math.sin(elevation)*radius,Math.cos(azimuth)*radius);camera.lookAt(0,1,0);}updateCamera();
renderer.domElement.addEventListener('pointerdown',e=>{if(e.button===2){dragging=true;lastX=e.clientX;lastY=e.clientY;renderer.domElement.setPointerCapture(e.pointerId);}});
renderer.domElement.addEventListener('pointermove',e=>{if(!dragging)return;azimuth-=(e.clientX-lastX)*.006;elevation=Math.max(.25,Math.min(1.35,elevation+(e.clientY-lastY)*.004));lastX=e.clientX;lastY=e.clientY;updateCamera();});
renderer.domElement.addEventListener('pointerup',()=>dragging=false);renderer.domElement.addEventListener('contextmenu',e=>e.preventDefault());
renderer.domElement.addEventListener('wheel',e=>{radius=THREE.MathUtils.clamp(radius+e.deltaY*.012,10,32);updateCamera();},{passive:true});
const clock=new THREE.Clock();function animate(){requestAnimationFrame(animate);const t=clock.getElapsedTime();agentMeshes.forEach((g,i)=>{if(i>0)g.position.y=.015*Math.sin(t*1.8+i);});links.forEach((l,i)=>{l.material.dashOffset=-t*.38;});renderer.render(scene,camera);}animate();
addEventListener('resize',()=>{camera.aspect=innerWidth/innerHeight;camera.updateProjectionMatrix();renderer.setSize(innerWidth,innerHeight);});
