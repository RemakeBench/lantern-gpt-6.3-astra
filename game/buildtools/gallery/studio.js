// Live inspection stage for the GLB contact sheets. The local capture tool
// photographs this Chrome viewport when a turntable move finishes.
import * as T from 'three';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
const renderer = new T.WebGLRenderer({ alpha: true, antialias: true });
renderer.setSize(innerWidth, innerHeight);
renderer.toneMapping = T.AgXToneMapping;
renderer.toneMappingExposure = 1.05;
document.body.append(renderer.domElement);
const scene = new T.Scene();
const camera = new T.OrthographicCamera(-1, 1, 1, -1, 0.01, 32);
camera.position.z = 5;
scene.add(new T.HemisphereLight(0xd8eeff, 0xad8e72, 0.85));
for (const [tint, energy, x, y, z] of [
  [0xfff1d4, 3.4, -4, 5, 4], [0x99deff, 0.78, 4, 1, 3],
  [0xb6eaff, 5.5, 3, 2, -5], [0xffce95, 0.96, -3, -2, -3]
]) {
  const softbox = new T.DirectionalLight(tint, energy);
  softbox.position.set(x,y,z);
  scene.add(softbox);
}
const gimbal = new T.Group();
scene.add(gimbal);
const loader = new GLTFLoader();
const tick = () => new Promise(requestAnimationFrame);
let vertices, current = 0, pitch = 0, zoom = 1, cx = 0, cy = 0;
function draw(yaw,tilt,scale,x,y) {
  gimbal.rotation.set(tilt,yaw,0,'XYZ');
  camera.zoom = scale;
  camera.position.set(x,y,5);
  camera.updateProjectionMatrix();
  renderer.render(scene,camera);
}
function frame(yaw,tilt) {
  const bounds = new T.Box3(), pt = new T.Vector3();
  const matrix = new T.Matrix4().makeRotationFromEuler(new T.Euler(tilt,yaw,0,'XYZ'));
  for(let i=0;i<vertices.length;i+=3) bounds.expandByPoint(pt.fromArray(vertices,i).applyMatrix4(matrix));
  const size=bounds.getSize(pt);
  const scale=1.76 / Math.max(size.x,size.y);
  const {x,y}=bounds.getCenter(pt);
  return {scale,x,y};
}
async function pose(deg,alt,msec=300) {
  const yaw = T.MathUtils.degToRad(deg), tilt = T.MathUtils.degToRad(alt);
  const delta = Math.atan2(Math.sin(yaw-current),Math.cos(yaw-current));
  const { scale,x,y }=frame(yaw,tilt);
  const started=performance.now();
  while(performance.now()-started<msec) {
    const t=T.MathUtils.smoothstep(performance.now()-started,0,msec);
    draw(current+t*delta,pitch+t*(tilt-pitch),zoom+t*(scale-zoom),cx+t*(x-cx),cy+t*(y-cy));
    await tick();
  }
  draw(current=yaw,pitch=tilt,zoom=scale,cx=x,cy=y);
  await tick(); await tick();
}
async function load(file,deg,alt) {
  gimbal.clear();
  gimbal.rotation.set(0,0,0);
  const gltf = await loader.loadAsync('/higgsfield/'+file);
  const subject = gltf.scene, p = new T.Vector3();
  const bounds = new T.Box3().setFromObject(subject,true);
  subject.position.sub(bounds.getCenter(p));
  subject.updateMatrixWorld(true);
  vertices=[];
  subject.traverse(o=>{
    if(!o.isMesh) return;
    const a=o.geometry.attributes.position;
    for(let i=0;i<a.count;i++) {
      o.getVertexPosition(i,p).applyMatrix4(o.matrixWorld);
      vertices.push(p.x,p.y,p.z);
    }
  });
  gimbal.add(subject);
  await pose(deg-24,alt,0);
  await pose(deg,alt,240);
}
async function inspectAudio(file) {
  const context=new AudioContext();
  try {
    const data=await context.decodeAudioData(await (await fetch('/higgsfield/'+file)).arrayBuffer());
    const pcm=data.getChannelData(0);
    const bars=Array.from({length:128},(_,i)=>{
      let peak=0;
      for(let j=Math.floor(i*pcm.length/128);j<(i+1)*pcm.length/128 && j<pcm.length;j++) peak=Math.max(peak,Math.abs(pcm[j]));
      return peak;
    });
    const top=Math.max(...bars,0.00001);
    return { seconds:+data.duration.toFixed(2), bars:bars.map(n=>Math.round(100*n/top)) };
  } finally {await context.close();}
}
async function inspectVideo(file) {
  renderer.domElement.hidden=true;
  renderer.domElement.style.display='none';
  const video=document.createElement('video');
  document.body.append(video);
  video.muted=true;
  video.src='/higgsfield/'+file;
  await video.play();
  await new Promise(resolve=>video.requestVideoFrameCallback(resolve));
  video.pause();
  return {seconds:+video.duration.toFixed(2),width:video.videoWidth,height:video.videoHeight};
}
window.stage={ load,pose,inspectAudio,inspectVideo };
// Optional fifth view shows the actual source binding on both rigged models.
// Use the GLB's native rest pose so the comparison with its input is direct.
window.stage.showRig=async function(deg,alt) {
  const subject=gimbal.children[0], bones=[];
  const inv=gimbal.matrixWorld.clone().invert();
  subject.traverse(o=>{ if(o.isBone) bones.push(o); });
  if(!bones.length) throw Error('Missing skeleton');
  const local=o=>o.getWorldPosition(new T.Vector3()).applyMatrix4(inv);
  const graph=new T.Group();
  const link=new T.MeshBasicMaterial({color:0xffac48,depthTest:false,depthWrite:false,toneMapped:false});
  const joint=new T.MeshBasicMaterial({color:0xe4fdff,depthTest:false,depthWrite:false,toneMapped:false});
  const edge=new T.MeshBasicMaterial({color:0x11212b,depthTest:false,depthWrite:false,toneMapped:false});
  const size=new T.Box3().setFromObject(subject,true).getSize(new T.Vector3()).y;
  const add=(geo,point,material,priority)=>{
    const m=new T.Mesh(geo,material);
    m.position.copy(point);
    m.renderOrder=priority;
    graph.add(m);
    return m;
  };
  for(const bone of bones) {
    const a=local(bone);
    add(new T.SphereGeometry(size*0.012,12,8),a,edge,3);
    add(new T.SphereGeometry(size*0.008,12,8),a,joint,4);
    if(!bone.parent?.isBone) continue;
    const b=local(bone.parent), delta=b.clone().sub(a), length=delta.length(), mid=a.lerp(b,0.5);
    if(length<1e-6) continue;
    for(const [radius,material,priority] of [[0.0057,edge,1],[0.0034,link,2]]) {
      const mesh=add(new T.CylinderGeometry(size*radius,size*radius,length,10),mid,material,priority);
      mesh.quaternion.setFromUnitVectors(new T.Vector3(0,1,0),delta.normalize());
    }
  }
  gimbal.add(graph);
  await pose(deg,alt,360);
};
