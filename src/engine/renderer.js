import * as THREE from 'three/webgpu'; import { bc } from './bc.js';
export async function createRenderer({ canvas, forceWebGL = false, tone = 'agx', adapter = null } = {}) {
  let limits = {};
  if (!forceWebGL && navigator.gpu) { const a = adapter ?? (await navigator.gpu.requestAdapter({ powerPreference: 'high-performance' })); if (a) { const l = a.limits; limits = { maxColorAttachmentBytesPerSample: Math.min(128, l.maxColorAttachmentBytesPerSample), maxStorageBufferBindingSize: l.maxStorageBufferBindingSize, maxBufferSize: l.maxBufferSize, maxSampledTexturesPerShaderStage: Math.min(48, l.maxSampledTexturesPerShaderStage), maxSamplersPerShaderStage: Math.min(16, l.maxSamplersPerShaderStage), maxTextureDimension2D: Math.min(16384, l.maxTextureDimension2D) }; } }
  const r = new THREE.WebGPURenderer({ canvas, antialias: false, powerPreference: 'high-performance', forceWebGL, requiredLimits: limits });
  r.toneMapping = { agx: THREE.AgXToneMapping, aces: THREE.ACESFilmicToneMapping, neutral: THREE.NeutralToneMapping }[tone];
  r.shadowMap.enabled = true; r.shadowMap.type = THREE.PCFShadowMap;
  await r.init(); bc.on = !!r.backend.device?.features.has('texture-compression-bc') && !new URLSearchParams(location.search).has('nobc'); return r;
}
