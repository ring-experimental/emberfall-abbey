# 잿불 수도원 (Emberfall Abbey) — design record
Browser 3D souls-like RPG. three.js r188 WebGPU/TSL, Vite, plain JS modules. UI language: Korean.
User rules: no Tripo-like 3D AI plugins; free asset sites OK (Poly Haven etc.); generated images only through ego-browser + Gemini web; ask before installing any program.

## A/B results (docs/ab)
1. Theme: abbey ruin / gothic cloister / desert canyon / forest -> gothic abbey + cloister won (scan geometry + armour + candle light). Desert: good rock, empty. Forest: tree assets too weak.
2. Rendering: SSGI+AgX > GTAO+AgX > none; ACES/Neutral crush the shadows. WebGPU chosen (WebGL fallback breaks normals). SSGI abbey 1600x900 = 3.8 ms GPU on the RTX 5080.

## Key techniques
- Photogrammetry scans (1K albedo) = macro colour x triplanar Poly Haven stone detail (src/engine/materials.js scanMaterial).
- Hybrid sun: 2 dynamic cascades near + 1 static map far, static map also drives volumetric fog (src/engine/sun.js).
- Level is authored by Blender python (single source of truth) -> chunk GLBs + layout JSON + Cycles/OptiX baked SH-L1 irradiance volume.

- The belfry (docs/BELFRY.md) is code only: src/game/belfry/plan.js is the single source for stone, collision, nav, map and checks. Ordered distance field -> dual contouring -> 56 parts x 3 LOD, collision BVH, layered nav (several floors over one x, z), SH-L1 light volume path-traced in Node. It stands in the same scene at x + 600 m; world/belfry.js `zone()` swaps sky, sun, fog, GI and physics. Its files load only once the well is open.
- Leap: only when `G.deep.can` (in the belfry once the small bell has rung, always in the cradle), so the abbey keeps its old rules and its own left-trigger shield.
- The cradle of fire (docs/CRADLE.md) stands at x + 1200 m and is made by the same tools from src/game/cradle/plan.js. What belfry and cradle share lives in src/game/deep.js (`Deep`, `travel()`: fires, chests, furniture, going in and out) and src/world/deep.js (stone parts, light volume, `zone()`).
- Lava has four heights (`LV`), one per opened sluice (`c.w1..3`). src/game/cradle/breath.js owns the height, its harm, the vents, the crusts and the raft; src/world/cradle.js holds one baked light volume per height and swaps them while a sluice cinematic runs. A swap marks the render bundles dirty, and the old volume is only freed 1.5 s later: a bundle recorded with it may still be submitted.
- Askara and the whelps (src/game/cradle/drake.js) move by pose tracks over two quiet clips, because the scan has no attack clips. `rings` are the circles one bumps into; they must stay smaller than the reach of a sword.
- Falling is a way to travel there: `SOFT` in breath.js slows whoever comes down near the two great columns of steam.

## Tools
tools/ph-fetch.mjs (Poly Haven), tools/obja-*.py (Objaverse index/search/sheet/download + credits), tools/obja-fix.mjs (spec-gloss->MR), tools/shot.mjs "out|url|WxH|js" (headless Chrome capture on RTX 5080), dev server: launch.json "rpg-dev" port 5188.

## Cast (assets-src/fixed/<id8>.glb, CC-BY, see objaverse/credits.json)
player 9d912e0f Strong Knight | 98a655cb Blood Order | a3f7b442 Skeleton Lord | 4e61da8b Overlord | 4f1c320f Paladin (all bumstrum, same bone names) | b2e39de7 Cursed Undead | bceb1cb4 Troll (8 anims) | 0a795ae6 Stelae Knight (boss) | 82f393a2 European Dragon | fb8de970 Nun | a37a0ea7 Monk
## Scans
6979d7da St Alphage ruin | 680de202 Rievaulx Abbey | 001972f4 Cloister of St Mary | 3a6c7c34 Olavskirken | 26ea562f Ballycarbery | d878d1f6 Hore Abbey | 3debc29c Hrusov castle
