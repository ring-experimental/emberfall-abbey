# 해무리호 (불의 요람 다음 스테이지)

2026-12-27 완성, dist에 포함. 배 설계: `D:/fable-effect/cruise-liner/export/` (3D Builds).

## 가는 길과 이야기
불의 요람을 끝내면(`c.ember`) 해안에 구명정이 떠오르고, 타면 바다가 삼켰던 여객선에 닿는다. 여정은 「돌아온 배」(`main6`). 세 배전반으로 배를 깨우고, 새벽을 멈춘 선장을 쓰러뜨리고, 수녀 아델에게 알린다. 배의 원점은 x 2400, 저장 접두어는 `s.`.

| 순서 | 곳 | 열리는 것 |
|---|---|---|
| 1 | 고물 테라스(성소) → 원형극장 → 기관실 배전반 `s.w1` | 아트리움, 만찬장, 대연회장(성소) |
| 2 | 대연회장 중간 보스 악장 로웬 → 무대 뒤 배전반 `s.w2` | 이물 라운지와 선실, 함교(성소) |
| 3 | 함교 배전반 `s.w3` | 해무리 갑판 |
| 4 | 해무리 고리 아래 선장 이안 해로(3단계) | 새벽, 마지막 성소 `halo` |

- 규칙: 젖은 바닥은 전기를 나른다. 3.8초 주기, 0.95초 예고, 0.5초 방전. 적도 맞는다. 로웬과 선장의 방전 때는 마른 원 안이 안전하다.
- 빗장문 셋(`s.k1`~`s.k3`)은 지름길, 삭은 밧줄의 구명정 둘은 떨어진다. 난간이 끊긴 곳에서는 바다로 떨어져 죽는다.
- 적은 기존 캐릭터의 색과 동작을 바꾼 것이다(언리얼 판은 어인, 잠수부, 자동인형, 마네킹, 증기 로봇으로 바꿨다: `unreal/tools/foes.py`, `arms.py`, `data.py`의 `FOLK`). 얻는 것: 부적 셋(`rubber`, `halo`, `baton`), 무기 `saber`(기존 `estoc` 모형).

## 파일
- `src/game/cruise/`: `plan.js`(방, 문, 셔터, 몸만 느끼는 경사와 반단), `stuff.js`(등, 성소, 적, 보물, 글, 웅덩이), `traps.js`, `foes.js`(보스 기술), `stage.js`
- `src/world/cruise.js`(재질, 바다, 하늘), `src/ui/cruisemap.js`(지도 아홉 장)
- 연결하며 고친 기존 파일: `game.js` `deep.js` `enemy.js` `physics.js` `fx.js` `data.js` `belfry/nav.js` `world/deep.js` `main.js` `ui.js` `ui.css`

## 다시 만들기 (plan.js나 stuff.js를 바꾼 뒤, 차례로)
1. `node --max-old-space-size=12000 tools/cruise/build.mjs`: 보이는 배, 충돌, 바닥 (약 15초)
2. `node tools/cruise/links.mjs`: 몸이 못 넘는 연결을 길찾기에서 끊는다 (약 7초). **build 뒤에 빠뜨리면 적이 턱에 걸린다**
3. `node tools/cruise/ways.mjs`: 단계마다 갈 수 있는 곳 검사. `unreachable 0`이어야 한다
4. 등을 바꿨으면 `node tools/cruise/gi.mjs k` (k 0~4, 하나에 약 35초)

검사(`tools/tests/cruise/`, 빌드를 `tools/serve.mjs`로 띄우고 `BASE=...`): `devices` `traps` `bosses`(WHO=rowen|captain) `story` `maps` `walk`(LEG=a|b, 키 입력으로 걷기) `allwalk`(PART=0/2, 몸이 모든 물건까지 왕복) `load`(LV=1|4, VSYNC=1, 단독 실행)

## 측정 (4K ultra, RTX 5080, 72 Hz, 다른 부하 없음)
| 곳 | fps | GPU | 전력 |
|---|---|---|---|
| 고물 테라스 | 71.9 | 30 % | 138 W |
| 해무리 갑판 | 71.9 | 29 % | 132 W |
| 선장 3단계 전투 | 71.8 (p99 14.6 ms, 최악 23.4 ms) | 40 % | 176 W |

그래픽 메모리 약 3.6~3.7 GB(다른 프로그램 약 0.9 GB 포함). 삼각형 LOD0/1/2 약 71만/46만/43만.

## 알아 둘 것
- 어두운 방의 밝기는 `src/world/cruise.js`의 `eyes` 값으로 맞춘다. 실내에서는 등 밑이라도 최소 0.3만큼 적용한다(`stage.js`의 `least`). 원리는 docs/CRADLE.md의 "어둠에 익는 눈"
- 빛나는 투명 효과는 `fx.scene`에 `fx.hard/soft`로 넣는다. 본 장면에 넣으면 고정 묶음이 덮어 그린다
- 적 기술의 사거리 `r[0]`은 1 이상으로 둔다. 0이면 멀리서 쓰는 기술이 "닿는 거리"가 되어 다가오지 않는다
- 원형극장 한 단은 0.45 m로, 걷는 몸이 한 끗 차이로 밀린다. 그래서 `TIERS`(반단)와 `RAMPS`(무대 끝)가 있다
- `build.mjs`는 공기가 닿지 않는 면을 25 cm 격자로 버린다. 낮은 계단의 면은 `seen`이 조금 위도 살펴서 남는다
- 계단탑의 막음판(`plan.js`의 `stairSeal`)은 바닥에서 0.55 m 띄운다. 바닥까지 내리면 아래층 참에서 도는 몸의 머리가 걸려 위로 못 올라간다. 배를 다시 만들면 `node tools/cruise/stairs.mjs`가 실패 0이어야 한다
- LOD1과 LOD2의 삼각형은 많이 줄지 않는다. 지금 성능으로는 문제가 없어 두었다

## 사람이 확인하지 않은 것
처음부터 끝까지 손으로 하는 플레이, 난이도와 보상의 균형, 소리, 실제 게임패드.

## 언리얼판의 선장 (2027-01-02)

언리얼판의 이안 해로는 익사한 늙은 선장이다. 흰 제모, 긴 프록코트, 사관용 예도. 코드는 `EmberHaro.cpp`(기술, 등장, 죽음)와 `EmberCoat.cpp`(외투 자락), 수치는 `unreal/tools/haro_data.py`.

| 단계 | 더해지는 것 |
|---|---|
| 1 | 세 번 베기, 긴 찌르기, 내려치며 바닥으로 흐르는 전류, 물러났다 되찌르기, 멀어지면 벼락 세 번 |
| 2 (66 %) | 멈춘 베기(벤 자리가 공중에 남았다가 1초 뒤 날아온다), 벼락을 타고 순간이동(돌아올 자리에 고리), 낙뢰, 방전 |
| 3 (33 %) | 멈춘 벼락(기둥으로 서 있다가 차례로 터진다), 회전 전류. 하늘에 새벽빛이 비친다 |

- 다시 만들기: `haro_sabre.py`, `haro.py`(Blender) → `tools/build-chars.mjs haro` → `export.mjs chars` → `chars.py haro` → `ue.sh haro_ue.py mesh mat` → `data.py`. 소리는 `haro_snd.py` 뒤에 `import_assets.py audio:thunder audio:shiphorn`.
- 시험 스크립트에서 `foe <이름>`으로 기술을 부른다: `l1 dash arc swing dback bolt hang blink storm surge wheel halt`.
- GPU(1280x720, 다른 작업이 함께 도는 상태, 각 2회 가운데 기록된 값): 옛 선장 5.7~7.3 ms, 새 선장 7.4~8.3 ms.
