# additions from "Ruined Crypt" (Fab) on the way from the beach to the gate; read by build_level.py. rc(name, x, z, yaw, scale, dz cm, (pitch, roll)), x and z in browser metres
hm = lambda x, z: height(x * 100, z * 100) / 100
def fire(x, y, z, s=.4, cd=5): # y: height in metres
    a = AS.spawn_actor_from_class(unreal.NiagaraActor, V(x * 100, z * 100, y * 100)); a.niagara_component.set_asset(load(RC + 'Effects/Fire_01/ns_Fire_01_03_Small')); a.set_actor_scale3d(V(s, s, s)); light(x, y + .35, z, (1, .5, .19), cd, 8)
def torch(x, z, yaw=0): # a torch stuck into the stump of a pillar
    y = hm(x, z) - .1; rc('CryptColumn_02/sm_CryptColumn_02_01', x, z, yaw, .8, -10); t = rc('Torch_01/sm_Torch_01_01', x, z, yaw, 1.0, 0, col=False); t.set_actor_location(V(x * 100, z * 100, (y + 1.2 + .38) * 100), False, False); fire(x, y + 1.2 + .85, z)
def portal(x, z, dx, dz, top=3.87): # two pillars and the remains of an arch over the path; (dx, dz) is the way of the path
    n = math.hypot(dx, dz); px, pz = -dz / n, dx / n; yaw = math.degrees(math.atan2(pz, px)); w = 3.3; A, B = (x - px * w, z - pz * w), (x + px * w, z + pz * w); lv = max(hm(*A), hm(*B))
    for i, f in enumerate((-1, -.33, .33, 1)): # the arcade stands on four feet; the path leads through the middle, 2.2 m wide
        a, b = x + px * w * f, z + pz * w * f
        for k in range(1 + (lv - hm(a, b) > .5)): c = rc(f'ChapelColumn_02/sm_ChapelColumn_02_0{(1, 2, 3, 2)[i]}', a, b, yaw + 90 * i, 1.0); c.set_actor_location(V(a * 100, b * 100, (lv - .1 - k * 3.2) * 100), False, False)
    c = rc('ChapelArch_01/sm_ChapelArch_01_01', A[0], A[1], yaw, 2 * w / 6.88, col=False); c.set_actor_location(V(A[0] * 100, A[1] * 100, (lv - .42 + top) * 100), False, False)
# --- the beach: what the wreck has thrown ashore
for i, (x, z, w) in enumerate(((-37.5, 128.5, 20), (-31, 129.6, 75), (-25.5, 124.8, 140), (-40.5, 124.2, 100), (-20.5, 128.4, 10))): rc(f'WoodPlank_02/sm_WoodPlank_02_0{i % 4 + 1}', x, z, w, 1, 4, (random.uniform(-7, 7), random.uniform(-12, 12)), col=False)
rc('HumanRemains_01/sm_HumanRemains_01_01', -35.6, 126.6, 40, col=False); rc('SkullDeer_01/sm_SkullDeer_01_01', -30.6, 122.4, 200, col=False); rc('FallenTree_01/sm_FallenTree_01_01', -17.5, 122.6, 25, 1.2, 14); rc('TreeStump_01/sm_TreeStump_01_01', -13.2, 121.8, 70)
# --- the climb: graves of those who came before
for x, z, w, n in ((3.6, 131.2, 185, 'Grave_01/sm_Grave_01_01'), (6.4, 132.0, 170, 'GraveSculpture_02/sm_GraveSculpture_02_01'), (12.5, 131.6, 200, 'Grave_01/sm_Grave_01_01'), (24.6, 122.8, 230, 'GraveSculpture_01/sm_GraveSculpture_01_01'), (30.8, 113.2, 260, 'Grave_01/sm_Grave_01_01'), (33.2, 108.6, 250, 'GraveSculpture_02/sm_GraveSculpture_02_01')): rc(n, x, z, w, .85, -8, (random.uniform(-5, 5), random.uniform(-7, 7)))
rc('HumanRemains_01/sm_HumanRemains_01_02', 24.2, 121.2, 130, col=False); rc('Rubble_01/sm_Rubble_01_02', 32.4, 104.4, 80, .9, -8)
# --- the first arch on the cliff path, with fire at its foot
portal(20.6, 96.3, -15.6, -14.6); torch(23.6, 95.4, 20)
rc('../Foliage/Tree_03/sm_Tree_03_01', 24.8, 91.5, 40, .72, -25); rc('BrokenTree_01/sm_BrokenTree_01_01', 9.6, 91.6, 60, 1.1, -8); rc('Roots_01/sm_Roots_01_01', 11.4, 86.2, 10, 1, -6, col=False)
rc('../Foliage/TreeSmall_01/sm_TreeSmall_01_04', 13.4, 80.4, 130, .8, -12); rc('../Foliage/Bush_01/sm_Bush_01_02', 1.2, 84.6, 20, .8, -8, col=False); rc('TreeStump_03/sm_TreeStump_03_01', 9.2, 79.4, 0, 1, -8)
# --- before the gate
torch(-6.9, 66.2); torch(2.2, 67.6, 40)
rc('../Foliage/Tree_01/sm_Tree_01_01', -13.5, 74.5, 200, .75, -20); rc('Rubble_01/sm_Rubble_01_01', 3.4, 65.2, 30, 1, -10); rc('HumanRemains_01/sm_HumanRemains_01_01', 1.4, 69.4, 300, col=False)
# --- the ring in which the gatekeeper stands
for k, n in enumerate(('ChapelColumn_01/sm_ChapelColumn_01_04', 'ChapelColumn_02/sm_ChapelColumn_02_02', 'ChapelColumn_01/sm_ChapelColumnPedestal_01_01', 'ChapelColumn_01/sm_ChapelColumn_01_04', 'ChapelColumn_01/sm_ChapelColumnPedestal_01_02', 'ChapelColumn_02/sm_ChapelColumn_02_01', 'ChapelColumn_01/sm_ChapelColumnPedestal_01_01')):
    g = math.radians(-70 + k * 40); rc(n, 15.5 + math.cos(g) * 7.4, 63 + math.sin(g) * 6.4, k * 47, 1, -22, (random.uniform(-4, 4), random.uniform(-4, 4)))
rc('Rubble_01/sm_Rubble_01_01', 20.4, 66.4, 100, 1.1, -12); rc('Column_01/sm_Column_01_01', 10.6, 57.2, 15, 1, 28, (80, 0))

# --- the pier of the gate tower is a scan without an end: masonry behind the patched face, so that nobody looks past its edge into the shell
a = put(load('/Engine/BasicShapes/Cube'), V(280, 7130, 2750), RO(0, 0, 0), V(1.68, .56, 11), m=mat('mend'), label='pier_core'); a.set_actor_rotation(unreal.MathLibrary.make_rot_from_zx(V(.009, 0, 1), V(1, 0, 0)), False)
