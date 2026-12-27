import { NodeIO } from '@gltf-transform/core'; import { ALL_EXTENSIONS } from '@gltf-transform/extensions'; import { MeshoptDecoder, MeshoptEncoder } from 'meshoptimizer';
import * as THREE from 'three';
await MeshoptDecoder.ready; await MeshoptEncoder.ready;
export const io = new NodeIO().registerExtensions(ALL_EXTENSIONS).registerDependencies({ 'meshopt.decoder': MeshoptDecoder, 'meshopt.encoder': MeshoptEncoder });
const M = () => new THREE.Matrix4(), V = () => new THREE.Vector3(), Q = () => new THREE.Quaternion();
const F = (s) => ['thumb', 'point', 'middle', 'ring', 'pink'].flatMap((f) => [1, 2, 3].map((i) => `${f}${i}.${s}`));
export const CANON = ['hips', 'spine', 'chest', 'neck', 'head', ...['L', 'R'].flatMap((s) => [`shoulder.${s}`, `arm.${s}`, `elbow.${s}`, `hand.${s}`, `leg.${s}`, `knee.${s}`, `foot.${s}`, `toe.${s}`, ...F(s)])];
const MAPS = {
  bum: (n) => { n = n.replace(/_0\d*$/, '').replace(/_\d\d+$/, ''); n = n.replace(/_2$/, (m) => /_\d_2$|(hips|leg|knee|ankle|foot|toes|spine|chest|shoulder|arm|elbow|wrist|neck|head|thumb\d|pink\d|ring\d|middle\d|point\d)_2$/.test(n) && !/^(L|R)_(thumb|pink|ring|middle|point)_2$/.test(n) ? '' : m); let m;
    if ((m = n.match(/^(hips|spine|chest|neck|head)$/))) return m[1]; if ((m = n.match(/^(L|R)_(leg|knee|anke|ankle|foot|shoulder|arm|elbow|wrist)$/))) return { leg: 'leg', knee: 'knee', anke: 'foot', ankle: 'foot', foot: 'toe', shoulder: 'shoulder', arm: 'arm', elbow: 'elbow', wrist: 'hand' }[m[2]] + '.' + m[1];
    if ((m = n.match(/^(L|R)_(thumb|point|middle|ring|pink)_?(\d)?(_\d+)?$/))) { const i = +(m[3] || 1); return i <= 3 ? `${m[2]}${i}.${m[1]}` : null; } return null; },
  def: (n) => { let m; const S = { 'DEF-hips': 'hips', 'DEF-spine.001': 'spine', 'DEF-spine.003': 'chest', 'DEF-neck': 'neck', 'DEF-head': 'head' }; n = n.replace(/^DEF-?/, 'DEF-'); if (S[n]) return S[n]; n = n.replace(/([a-z0-9])(L|R)$/, '$1.$2');
    if ((m = n.match(/^DEF-(shoulder|upper_?arm|forearm|hand|thigh|shin|foot|toe)\.?(L|R)$/))) return { shoulder: 'shoulder', upper_arm: 'arm', upperarm: 'arm', forearm: 'elbow', hand: 'hand', thigh: 'leg', shin: 'knee', foot: 'foot', toe: 'toe' }[m[1]] + '.' + m[2];
    if ((m = n.match(/^DEF-(?:f_)?(thumb|index|middle|ring|pinky)\.?0?(\d)\.?(L|R)$/))) return `${{ thumb: 'thumb', index: 'point', middle: 'middle', ring: 'ring', pinky: 'pink' }[m[1]]}${m[2]}.${m[3]}`; return null; },
  sk: (n) => { n = n.replace(/_\d+$/, ''); let m; const S = { Pelvis: 'hips', Spine: 'spine', Torso: 'chest', Neck: 'neck', Head: 'head' }; if (S[n]) return S[n];
    if ((m = n.match(/^(Shoulder|Upper ?arm|Elbow|Forearm|Hand|Thigh|Knee|Shin|Calf|LowerLeg|Foot|Foot Plate|Toes?)\.(L|R)$/i))) return { shoulder: 'shoulder', 'upper arm': 'arm', upperarm: 'arm', elbow: 'elbow', forearm: 'elbow', hand: 'hand', thigh: 'leg', knee: 'knee', shin: 'knee', calf: 'knee', lowerleg: 'knee', 'foot plate': 'toe', foot: 'foot', toe: 'toe', toes: 'toe' }[m[1].toLowerCase()] + '.' + m[2];
    if ((m = n.match(/^(Thumb|Index|Middle|Mid|Ring|SubPinky|Pinky)(?: ?Finger)?(\d)\.(L|R)$/i))) return `${{ thumb: 'thumb', index: 'point', mid: 'middle', middle: 'middle', ring: 'ring', subpinky: 'ring', pinky: 'pink' }[m[1].toLowerCase()]}${m[2]}.${m[3]}`; return null; },
  ue: (n) => { let m; const S = { pelvis: 'hips', spine_01: 'spine', spine_03: 'chest', neck_01: 'neck', head: 'head', Head: 'head' }; if (S[n]) return S[n]; if ((m = n.match(/^(clavicle|upperarm|lowerarm|hand|thigh|calf|foot|ball)_(l|r)$/))) return { clavicle: 'shoulder', upperarm: 'arm', lowerarm: 'elbow', hand: 'hand', thigh: 'leg', calf: 'knee', foot: 'foot', ball: 'toe' }[m[1]] + '.' + m[2].toUpperCase();
    if ((m = n.match(/^(thumb|index|middle|ring|pinky)_0(\d)_(l|r)$/))) return `${{ thumb: 'thumb', index: 'point', middle: 'middle', ring: 'ring', pinky: 'pink' }[m[1]]}${m[2]}.${m[3].toUpperCase()}`; return null; },
  mix: (n) => { n = n.replace(/_\d+$/, '').replace(/^(mixamorig:|QuickRigCharacter_)/, ''); let m; const S = { Hips: 'hips', Spine: 'spine', Spine2: 'chest', Neck: 'neck', Head: 'head' }; if (S[n]) return S[n]; if ((m = n.match(/^(Left|Right)(Shoulder|Arm|ForeArm|Hand|UpLeg|Leg|Foot|ToeBase)$/))) return { Shoulder: 'shoulder', Arm: 'arm', ForeArm: 'elbow', Hand: 'hand', UpLeg: 'leg', Leg: 'knee', Foot: 'foot', ToeBase: 'toe' }[m[2]] + '.' + m[1][0];
    if ((m = n.match(/^(Left|Right)Hand(Thumb|Index|Middle|Ring|Pinky)(\d)$/))) return +m[3] <= 3 ? `${{ Thumb: 'thumb', Index: 'point', Middle: 'middle', Ring: 'ring', Pinky: 'pink' }[m[2]]}${m[3]}.${m[1][0]}` : null; return null; },
};
const CHILD = { hips: 'spine', spine: 'chest', chest: 'neck', neck: 'head' }; for (const s of ['L', 'R']) Object.assign(CHILD, { [`shoulder.${s}`]: `arm.${s}`, [`arm.${s}`]: `elbow.${s}`, [`elbow.${s}`]: `hand.${s}`, [`hand.${s}`]: `middle1.${s}`, [`leg.${s}`]: `knee.${s}`, [`knee.${s}`]: `foot.${s}`, [`foot.${s}`]: `toe.${s}` }, ...['thumb', 'point', 'middle', 'ring', 'pink'].map((f) => ({ [`${f}1.${s}`]: `${f}2.${s}`, [`${f}2.${s}`]: `${f}3.${s}` })));
export class Rig {
  constructor(doc, kind) {
    this.doc = doc; const r = doc.getRoot(); this.scene = r.listScenes()[0]; this.nodes = []; this.parent = new Map();
    const walk = (n, p) => { this.nodes.push(n); this.parent.set(n, p); for (const c of n.listChildren()) walk(c, n); }; for (const n of this.scene.listChildren()) walk(n, null);
    this.bone = {}; this.bindM = {}; this.restWorld = this.worlds();
    for (const skin of r.listSkins()) { const J = skin.listJoints(); const hasElbow = J.some((j) => /^Elbow\./.test(j.getName())), ib = skin.getInverseBindMatrices(); J.forEach((j, i) => { const c = MAPS[kind](j.getName()); if (!c || this.bone[c] || (hasElbow && /^Forearm/.test(j.getName()))) return; this.bone[c] = j; const a = ib ? ib.getElement(i, []) : null; this.bindM[c] = a ? M().fromArray(a).invert() : this.restWorld.get(j).clone(); }); }
    // anatomical frame of the bind pose
    const P = (c) => V().setFromMatrixPosition(this.bindM[c]); const up = P('head').sub(P('foot.L').add(P('foot.R')).multiplyScalar(.5)).normalize(); const x = P('leg.L').sub(P('leg.R')); x.addScaledVector(up, -x.dot(up)).normalize(); const z = V().crossVectors(x, up);
    this.Fb = Q().setFromRotationMatrix(M().makeBasis(x, up, z)); this.Fbi = this.Fb.clone().invert(); this.bpos = {}; this.brot = {};
    for (const c in this.bindM) { const q = Q(); this.bindM[c].decompose(V(), q, V()); this.brot[c] = this.Fbi.clone().multiply(q); this.bpos[c] = P(c).applyQuaternion(this.Fbi); }
    this.legLen = this.bpos['leg.L'].distanceTo(this.bpos['knee.L']) + this.bpos['knee.L'].distanceTo(this.bpos['foot.L']); this.sole = Math.min(this.bpos['foot.L'].y, this.bpos['foot.R'].y);
  }
  local(n) { return M().compose(V().fromArray(n.getTranslation()), Q().fromArray(n.getRotation()), V().fromArray(n.getScale())); }
  worlds(ov) { const W = new Map(); for (const n of this.nodes) { const p = this.parent.get(n); const L = ov?.get(n) ?? this.local(n); W.set(n, p ? M().multiplyMatrices(W.get(p), L) : L); } return W; }
  // animation sampler: returns fn(t)-> override map
  sampler(anim) {
    const ch = anim.listChannels().map((c) => { const s = c.getSampler(), T = s.getInput().getArray(), O = s.getOutput(); return { n: c.getTargetNode(), p: c.getTargetPath(), T, O, step: s.getInterpolation() === 'STEP', cub: s.getInterpolation() === 'CUBICSPLINE' }; }).filter((c) => c.n);
    const dur = Math.max(...ch.map((c) => c.T[c.T.length - 1])); const t0 = Math.min(...ch.map((c) => c.T[0]));
    const at = (t) => { const B = new Map(); for (const c of ch) { let i = 0, h = c.T.length - 1; if (t >= c.T[h]) i = h; else { let l = 0; while (l < h - 1) { const m = (l + h) >> 1; if (c.T[m] <= t) l = m; else h = m; } i = l; } const j = Math.min(i + 1, c.T.length - 1); const k = i === j || c.step ? 0 : Math.min(1, Math.max(0, (t - c.T[i]) / (c.T[j] - c.T[i]))); const g = (x) => c.O.getElement(c.cub ? x * 3 + 1 : x, []); const a = g(i), b = g(j); let e = B.get(c.n); if (!e) B.set(c.n, e = { t: V().fromArray(c.n.getTranslation()), r: Q().fromArray(c.n.getRotation()), s: V().fromArray(c.n.getScale()) });
      if (c.p === 'rotation') e.r.copy(Q().fromArray(a).slerp(Q().fromArray(b), k)); else if (c.p === 'translation') e.t.fromArray(a).lerp(V().fromArray(b), k); else if (c.p === 'scale') e.s.fromArray(a).lerp(V().fromArray(b), k); }
      const o = new Map(); for (const [n, e] of B) o.set(n, M().compose(e.t, e.r, e.s)); return o; };
    return { at, dur, t0 };
  }
}
const smooth = (a, r) => a.map((_, i) => { let s = 0, w = 0; for (let k = -r * 2; k <= r * 2; k++) { const j = Math.min(a.length - 1, Math.max(0, i + k)); const g = Math.exp(-.5 * (k / r) ** 2); s += a[j] * g; w += g; } return s / w; });
// options: { t0, t1, speed, inplace: 'keep'|'curve'|'none', loop }
export function retarget(src, anim, tgt, o = {}) {
  const S = src.sampler(anim), fps = 30, a = o.t0 ?? S.t0, b = o.t1 ?? S.dur, sp = o.speed ?? 1, n = Math.max(2, Math.round((b - a) / sp * fps) + 1); const k = tgt.legLen / src.legLen;
  const cs = CANON.filter((c) => src.bone[c] && tgt.bone[c]); const al = {};
  for (const c of cs) { const ch = CHILD[c]; const q = Q(); if (ch && src.bpos[ch] && tgt.bpos[ch] && !/^(foot|toe|hips|spine|chest|neck|head)/.test(c)) { const ds = src.bpos[ch].clone().sub(src.bpos[c]).normalize(), dt = tgt.bpos[ch].clone().sub(tgt.bpos[c]).normalize(); q.setFromUnitVectors(dt, ds); } al[c] = q; }
  for (const s of ['L', 'R']) for (const f of ['thumb', 'point', 'middle', 'ring', 'pink']) if (al[`${f}3.${s}`]) al[`${f}3.${s}`].copy(al[`${f}2.${s}`]);
  const order = tgt.nodes; const inv = new Map(cs.map((c) => [tgt.bone[c], c])); const R = {}; for (const c of cs) R[c] = []; const T = [], X = [], Z = []; const detached = {};
  for (const s of ['L', 'R']) for (const [c, p] of [[`hand.${s}`, `elbow.${s}`], [`foot.${s}`, `knee.${s}`]]) { let q = tgt.parent.get(tgt.bone[c]), ok = false; while (q) { if (q === tgt.bone[p]) ok = true; q = tgt.parent.get(q); } if (!ok) detached[c] = p; }
  const DT = {}; for (const c in detached) DT[c] = [];
  const W0 = src.worlds(S.at(a)); // facing: hips yaw is kept, sources face +Z
  for (let i = 0; i < n; i++) {
    const W = src.worlds(S.at(a + (b - a) * i / (n - 1))); const wq = {};
    for (const c of cs) { const q = Q(); W.get(src.bone[c]).decompose(V(), q, V()); wq[c] = q.multiply(src.brot[c].clone().invert()).multiply(al[c]).multiply(tgt.brot[c]); }
    const hp = V().setFromMatrixPosition(W.get(src.bone.hips)); const unit = src.unit ??= (() => { const w = src.restWorld; const l = (x, y) => V().setFromMatrixPosition(w.get(src.bone[x])).distanceTo(V().setFromMatrixPosition(w.get(src.bone[y]))); return src.legLen / (l('leg.L', 'knee.L') + l('knee.L', 'foot.L')); })();
    hp.multiplyScalar(unit); X.push(hp.x * k); Z.push(hp.z * k); T.push((hp.y - src.sole) * k + tgt.sole);
    for (const c of cs) R[c].push(wq[c]);
  }
  let rx = X.map(() => 0), rz = rx; if (o.inplace !== 'keep') { rx = o.inplace === 'none' ? X.map(() => X[0]) : smooth(X, o.sm ?? 5); rz = o.inplace === 'none' ? Z.map(() => Z[0]) : smooth(Z, o.sm ?? 5); }
  // loop closing: spread the end/start mismatch
  if (o.loop) { for (const c of cs) { const A = R[c]; const d = A[n - 1].clone().invert().multiply(A[0]); const w = Math.min(n - 1, o.loopBlend ?? 8); for (let i = 0; i <= w; i++) A[n - 1 - w + i].multiply(Q().slerp(d, i / w)); } const dy = T[0] - T[n - 1]; for (let i = 0; i < n; i++) T[i] += dy * i / (n - 1); }
  // write locals
  const tu = tgt.tunit ??= (() => { const w = tgt.restWorld; const l = (x, y) => V().setFromMatrixPosition(w.get(tgt.bone[x])).distanceTo(V().setFromMatrixPosition(w.get(tgt.bone[y]))); return (l('leg.L', 'knee.L') + l('knee.L', 'foot.L')) / tgt.legLen; })();
  const out = {}, times = new Float32Array(n), tr = new Float32Array(n * 3); for (const c of cs) out[c] = new Float32Array(n * 4);
  for (const c in detached) DT[c] = new Float32Array(n * 3); const restL = new Map(order.map((x) => [x, tgt.local(x)]));
  for (let i = 0; i < n; i++) { times[i] = i / fps; const W = new Map();
    const post = []; const calc = (nd) => { const p = tgt.parent.get(nd); const PW = p ? W.get(p) : M(); let L = restL.get(nd); const c = inv.get(nd);
      if (c) { const pq = Q(), ps = V(), pp = V(); PW.decompose(pp, pq, ps); const lq = pq.clone().invert().multiply(R[c][i]).normalize(); const t = V(), s = V(); L.decompose(t, Q(), s);
        if (c === 'hips') { const w = V().set((X[i] - rx[i]) * tu, T[i] * tu, (Z[i] - rz[i]) * tu); t.copy(w).applyMatrix4(PW.clone().invert()); t.toArray(tr, i * 3); }
        if (detached[c]) { const e = tgt.bone[detached[c]]; const eb = tgt.bindM[detached[c]], off = V().setFromMatrixPosition(tgt.bindM[c]).applyMatrix4(eb.clone().invert()); t.copy(off).applyMatrix4(W.get(e)).applyMatrix4(PW.clone().invert()); t.toArray(DT[c], i * 3); }
        lq.toArray(out[c], i * 4); L = M().compose(t, lq, s); }
      W.set(nd, M().multiplyMatrices(PW, L)); };
    for (const nd of order) { const c = inv.get(nd); if (c && detached[c] && !W.has(tgt.bone[detached[c]])) { post.push(nd); continue; } if (tgt.parent.get(nd) && !W.has(tgt.parent.get(nd))) { post.push(nd); continue; } calc(nd); }
    let g = 0; while (post.length && g++ < 9999) { const nd = post.shift(); const c = inv.get(nd); if ((c && detached[c] && !W.has(tgt.bone[detached[c]])) || !W.has(tgt.parent.get(nd))) { post.push(nd); continue; } calc(nd); } }
  for (const c of cs) { const A = out[c]; for (let i = 4; i < A.length; i += 4) if (A[i] * A[i - 4] + A[i + 1] * A[i - 3] + A[i + 2] * A[i - 2] + A[i + 3] * A[i - 1] < 0) for (let j = 0; j < 4; j++) A[i + j] *= -1; }
  return { times, tr, out, det: DT, root: { x: rx.map((v) => (v - rx[0]) * tu), z: rz.map((v) => (v - rz[0]) * tu) }, fps, dur: (n - 1) / fps };
}
export function writeClip(doc, tgt, name, c, buf) {
  const an = doc.createAnimation(name); const ti = doc.createAccessor().setType('SCALAR').setArray(c.times).setBuffer(buf);
  const add = (node, path, arr, type) => { const s = doc.createAnimationSampler().setInput(ti).setOutput(doc.createAccessor().setType(type).setArray(arr).setBuffer(buf)).setInterpolation('LINEAR'); an.addSampler(s).addChannel(doc.createAnimationChannel().setTargetNode(node).setTargetPath(path).setSampler(s)); };
  add(tgt.bone.hips, 'translation', c.tr, 'VEC3'); for (const k in c.out) add(tgt.bone[k], 'rotation', c.out[k], 'VEC4'); for (const k in c.det) add(tgt.bone[k], 'translation', c.det[k], 'VEC3'); return an;
}
