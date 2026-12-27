import * as THREE from 'three/webgpu';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js'; import { HDRLoader } from 'three/addons/loaders/HDRLoader.js'; import { MeshoptDecoder } from 'three/addons/libs/meshopt_decoder.module.js';
import { texture, uv, vec2, vec3, vec4, mix, smoothstep, positionWorld, normalMap, float, normalWorldGeometry, mx_noise_float, normalize } from 'three/tsl';
import { createRenderer } from '../src/engine/renderer.js'; import { Sun } from '../src/engine/sun.js'; import { Post } from '../src/engine/post.js'; import { pbrSet, scanMaterial, triplanar, toView } from '../src/engine/materials.js';
const P = new URLSearchParams(location.search), S = P.get('s') || 'abbey';
const status = (m) => { window.__status = m; console.log('[lab]', m); };
const gl = new GLTFLoader(); gl.setMeshoptDecoder(MeshoptDecoder); const ph = async (id) => { const g = await gl.loadAsync(`/raw/polyhaven/models/${id}/${id}.gltf`); g.scene.traverse((o) => { if (o.isMesh) { o.castShadow = o.receiveShadow = true; for (const k of ['map', 'normalMap', 'roughnessMap']) if (o.material[k]) o.material[k].anisotropy = 16; if (o.material.transparent || o.material.alphaTest) { o.material.transparent = false; o.material.alphaTest = 0.5; o.material.side = THREE.DoubleSide; } } }); return g.scene; };
const ob = async (id) => { const g = await gl.loadAsync(id.length === 8 ? `/raw/fixed/${id}.glb` : `/raw/objaverse/${id}.glb`); g.scene.traverse((o) => { if (o.isMesh) { o.castShadow = o.receiveShadow = true; o.frustumCulled = false; } }); return g; };
const phTex = (id) => pbrSet(`/raw/polyhaven/textures/${id}/`);
const fit = (o, size, axis = 'y') => { const b = new THREE.Box3().setFromObject(o), s = b.getSize(new THREE.Vector3()); const k = size / (axis === 'max' ? Math.max(s.x, s.y, s.z) : s[axis]); o.scale.multiplyScalar(k); const c = new THREE.Box3().setFromObject(o); const m = c.getCenter(new THREE.Vector3()); o.position.x -= m.x; o.position.z -= m.z; o.position.y -= c.min.y; const w = new THREE.Group(); w.add(o); return w; };
const rng = ((a) => () => { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; })(7);
// instanced scatter of a model
function scatter(scene, src, n, fn) { src.updateMatrixWorld(true); src.traverse((o) => { if (!o.isMesh) return; const im = new THREE.InstancedMesh(o.geometry, o.material, n); im.castShadow = im.receiveShadow = true; im.frustumCulled = false; im.userData.src = o; const r = scatter.m ??= []; r.push(im); scene.add(im); }); const ms = scatter.m; scatter.m = null; const d = new THREE.Object3D(); for (let i = 0; i < n; i++) { fn(d, i); d.updateMatrix(); for (const im of ms) im.setMatrixAt(i, d.matrix.clone().multiply(im.userData.src.matrixWorld)); } return ms; }
function ground(scene, A, B, { size = 260, h = () => 0, sa = 0.35, sb = 0.4, bias = 0.0, tint = [1, 1, 1] }) {
  const g = new THREE.PlaneGeometry(size, size, 400, 400); g.rotateX(-Math.PI / 2); const p = g.attributes.position; for (let i = 0; i < p.count; i++) p.setY(i, h(p.getX(i), p.getZ(i))); g.computeVertexNormals();
  const m = new THREE.MeshStandardNodeMaterial(); const a = triplanar(A, sa), b = triplanar(B, sb); const k = smoothstep(-0.25, 0.3, mx_noise_float(positionWorld.mul(0.16)).add(mx_noise_float(positionWorld.mul(0.9)).mul(0.35)).add(bias).add(a.arm.r.sub(b.arm.r).mul(.8)));
  m.colorNode = vec4(mix(a.diff, b.diff, k).mul(vec3(...tint)), 1); m.normalNode = toView(normalize(mix(a.nor, b.nor, k))); m.roughnessNode = mix(a.arm.g, b.arm.g, k); m.aoNode = mix(a.arm.r, b.arm.r, k);
  const o = new THREE.Mesh(g, m); o.receiveShadow = o.castShadow = true; scene.add(o); return o;
}
const swap = (o, set, opt) => o.traverse((m) => { if (m.isMesh) m.material = scanMaterial(m.material.map, set, opt); });

const cfg = {
  abbey: { hdri: 'belfast_sunset_puresky', sun: [-0.8, 0.3, -0.12], sunC: 0xffb878, sunI: 11, env: 0.75, cam: [6.5, 1.75, 15], look: [0.5, 3.6, 0], fog: { fogDensity: .006, fogFalloff: .12, fogSunI: 5, fogAmbI: .22 }, async build(s) {
    const st = phTex('medieval_blocks_05'), rk = phTex('rock_wall_08'), ms = phTex('mossy_rock');
    const g = fit((await ob('6979d7daf8ad4bd887694ef65c1eeeae')).scene, 17); swap(g, rk, { scale: .5, moss: ms, mossAmt: .7, avg: .32 }); g.position.y = -2.6; s.add(g);
    ground(s, phTex('forrest_ground_01'), phTex('rocks_ground_02'), { h: (x, z) => Math.sin(x * .13) * .25 + Math.cos(z * .11) * .3 + Math.max(0, Math.hypot(x, z) - 40) * .05, bias: -.15 });
    const c = await ph('coastal_cliff_02'); const cg = fit(c, 26); cg.position.set(-38, -4, -30); s.add(cg); const st2 = await ph('gothic_statue'); const sg = fit(st2, 2.6); sg.position.set(-3.4, 0, 6); sg.rotation.y = .5; s.add(sg);
    scatter(s, await ph('rock_moss_set_01'), 26, (d) => { const a = rng() * 6.28, r = 7 + rng() * 22; d.position.set(Math.cos(a) * r, -.1, Math.sin(a) * r); d.rotation.y = rng() * 6; d.scale.setScalar(.22 + rng() * .5); });
    scatter(s, await ph('fern_02'), 160, (d) => { const a = rng() * 6.28, r = 6 + rng() * 20; d.position.set(Math.cos(a) * r, 0, Math.sin(a) * r); d.rotation.y = rng() * 6; d.scale.setScalar(.7 + rng() * .9); });
  }, hero: [2.2, 0, 9.5, 2.7] },
  cloister: { hdri: 'kloppenheim_06_puresky', sun: [0.55, 0.62, 0.55], sunC: 0xffe2b8, sunI: 10, env: .55, cam: [0, 0, 0], look: [0, 0, 0], fog: { fogDensity: .03, fogFalloff: .01, fogSunI: 5, fogAmbI: .12, fogMax: 60 }, async build(s, cam, post) {
    const st = phTex('medieval_wall_02'); const r = (await ob('001972f4bafb4eefb255587c6e225378')).scene; const g = fit(r, 7); swap(g, st, { scale: .55, avg: .32 }); s.add(g); const b = new THREE.Box3().setFromObject(g); const z = b.getSize(new THREE.Vector3()); status('cloister ' + z.toArray().map((x) => x.toFixed(1)));
    const q = P.get('c') ? P.get('c').split(',').map(Number) : [z.x / 2 - 2.6, 1.8, z.z / 2 - 3, z.x / 2 - 2.6, 2, 0]; cam.position.set(...q.slice(0, 3)); cam.userData.look = new THREE.Vector3(...q.slice(3)); cfg.hero = [q[0] + (q[3] - q[0]) * .28, .1, q[2] + (q[5] - q[2]) * .28, 0];
    const c = await ph('brass_candleholders'); const cg = fit(c, .8); cg.position.set(q[0] - 1, .1, q[2] - 4); s.add(cg); const L = new THREE.PointLight(0xff9a45, 30, 12, 2); L.position.set(q[0] - 1, 1.3, q[2] - 4); s.add(L);
  }, hero: [0, 0, 0, 0] },
  desert: { hdri: 'kloofendal_48d_partly_cloudy_puresky', sun: [-.6, .34, .5], sunC: 0xffd2a0, sunI: 7.5, env: 1, cam: [3, 1.8, 14], look: [-1, 3, 0], fog: { fogDensity: .004, fogFalloff: .05, fogSunI: 1.6, fogAmbI: .5 }, async build(s) {
    ground(s, phTex('gravelly_sand'), phTex('dry_ground_rocks'), { h: (x, z) => Math.sin(x * .1) * .4 + Math.cos(z * .08) * .5, bias: -.1 });
    for (const [id, h, x, y, z, r] of [['namaqualand_cliff_01', 13, -16, -1, -14, .4], ['namaqualand_cliff_02', 17, 14, -2, -22, 2.4], ['namaqualand_boulder_02', 3.4, 6, -.4, 0, 1], ['quiver_tree_01', 5.6, -5, -.2, 2, 0], ['quiver_tree_02', 4.6, 8, -.2, -7, 2]]) { const g = fit(await ph(id), h); g.position.set(x, y, z); g.rotation.y = r; s.add(g); }
    scatter(s, await ph('rock_moss_set_02'), 60, (d) => { const a = rng() * 6.28, r = 5 + rng() * 40; d.position.set(Math.cos(a) * r, -.2, Math.sin(a) * r); d.rotation.y = rng() * 6; d.scale.setScalar(.15 + rng() * .4); });
  }, hero: [1, 0, 8.6, 2.9] },
  forest: { hdri: 'kloppenheim_06_puresky', sun: [.5, .5, -.62], sunC: 0xffe0b0, sunI: 7, env: .8, cam: [2.5, 1.7, 10], look: [-.5, 2.2, 0], fog: { fogDensity: .02, fogFalloff: .06, fogSunI: 3.5, fogAmbI: .3 }, async build(s) {
    ground(s, phTex('forest_leaves_02'), phTex('forrest_ground_01'), { h: (x, z) => Math.sin(x * .17) * .35 + Math.cos(z * .14) * .4 });
    for (const [id, h, x, y, z, r] of [['tree_stump_01', 1.1, -2.6, -.1, 4, 0], ['root_cluster_01', 1.6, 3.4, -.1, 1.5, 1], ['dead_tree_trunk_02', 1.3, -4, 0, -1, .7], ['boulder_01', 2.6, 5.5, -.3, -4, 2]]) { const g = fit(await ph(id), h); g.position.set(x, y, z); g.rotation.y = r; s.add(g); }
    const t = await ph('island_tree_02'); scatter(s, t, 14, (d, i) => { const a = i / 14 * 6.28 + rng(), r = 9 + rng() * 22; d.position.set(Math.cos(a) * r, 0, Math.sin(a) * r - 6); d.rotation.y = rng() * 6; d.scale.setScalar(1 + rng() * .5); });
    scatter(s, await ph('fern_02'), 420, (d) => { const a = rng() * 6.28, r = 2.5 + rng() * 20; d.position.set(Math.cos(a) * r, 0, Math.sin(a) * r); d.rotation.y = rng() * 6; d.scale.setScalar(.7 + rng() * 1.1); });
    scatter(s, await ph('rock_moss_set_01'), 26, (d) => { const a = rng() * 6.28, r = 5 + rng() * 18; d.position.set(Math.cos(a) * r, -.1, Math.sin(a) * r); d.rotation.y = rng() * 6; d.scale.setScalar(.25 + rng() * .5); });
  }, hero: [.8, 0, 6, 2.8] },
}[S];

const canvas = document.createElement('canvas'); document.body.append(canvas);
const renderer = await createRenderer({ canvas, forceWebGL: P.has('gl'), tone: P.get('tone') || 'agx' }); renderer.setPixelRatio(1); renderer.setSize(innerWidth, innerHeight); renderer.toneMappingExposure = +(P.get('ex') || 1);
status('backend ' + (renderer.backend.isWebGPUBackend ? 'webgpu' : 'webgl'));
const scene = new THREE.Scene(), camera = new THREE.PerspectiveCamera(+(P.get('fov') || 50), innerWidth / innerHeight, .1, 1500);
const hdr = await new HDRLoader().loadAsync(`/raw/polyhaven/hdris/${cfg.hdri}/${cfg.hdri}_4k.hdr`); hdr.mapping = THREE.EquirectangularReflectionMapping; scene.background = hdr; scene.environment = hdr; scene.environmentIntensity = cfg.env; scene.backgroundIntensity = 1;
const sun = new Sun({ color: cfg.sunC, intensity: cfg.sunI, dir: new THREE.Vector3(...cfg.sun), nearRange: 60, mapSize: 4096, staticExtent: 70, staticMap: 4096 }); scene.add(sun);
camera.position.set(...cfg.cam); camera.userData.look = new THREE.Vector3(...cfg.look);
await cfg.build(scene, camera); status('built');
const kn = await ob('9d912e0f'); const kg = fit(kn.scene, 1.9); kg.position.set(...cfg.hero.slice(0, 3)); kg.rotation.y = cfg.hero[3]; scene.add(kg);
const mixer = new THREE.AnimationMixer(kn.scene); if (kn.animations[0]) mixer.clipAction(kn.animations[0]).play();
camera.lookAt(camera.userData.look); scene.updateMatrixWorld(true);
const env = P.get('gi') || 'ssgi';
renderer.shadowMap.enabled = true; await renderer.compileAsync(scene, camera); renderer.render(scene, camera); sun.staticLight.shadow.needsUpdate = true; renderer.render(scene, camera);
const post = new Post(renderer, scene, camera, sun, { gi: env, fog: !P.has('nofog') }); for (const k in cfg.fog) post.u[k].value = cfg.fog[k]; post.u.fogSun.value.set(cfg.sunC); window.post = post; window.lab = { scene, camera, sun, renderer, THREE };
let f = 0, t0 = performance.now(), last = t0; const ft = [];
renderer.setAnimationLoop(() => { const n = performance.now(); ft.push(n - last); mixer.update((n - last) / 1000); last = n; const T = f % 60 === 30 ? (window.__T ??= new THREE.GPUTimer(renderer)) : null; T?.begin(); post.render(); T?.end().then((r) => { window.__gpu = r && r.delta; }); f++; if (f === 90) { status('ready'); window.__ready = true; } if (f % 60 === 0) { window.__ft = ft.splice(0).reduce((a, b) => a + b, 0) / 60; } });
