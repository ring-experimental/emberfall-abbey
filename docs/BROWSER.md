# 잿불 수도원: 브라우저판 (보관)

> 더 이상 개발하지 않는 이전 판입니다. 마지막 상태는 태그 [`browser-final`](https://github.com/ring-experimental/emberfall-abbey/tree/browser-final)에 있습니다. 지금 기준이 되는 판은 [언리얼 엔진판](../README.md)입니다.

브라우저(WebGPU)에서 동작하는 다크 판타지 액션 RPG.

**플레이: https://emberfall-abbey.pages.dev/** (최신 데스크톱 Chrome · Edge, WebGPU 필요. 처음에 수백 MB를 받습니다)

## 실행

`play.bat` 더블클릭 → 기본 브라우저에서 http://localhost:5190/ 이 열립니다. 최신 Chrome 또는 Edge가 필요합니다. 검은 창을 닫으면 게임이 꺼지고 소리도 몇 초 안에 멈춥니다. 다른 탭으로 가거나 브라우저 창을 내려도 소리가 멈추고 게임은 일시 정지됩니다.
코드를 고친 뒤에는 `npm run build`로 다시 빌드하거나 `npm run dev`(포트 5188)로 실행합니다.

## 소스와 배포

저장소의 `main`에는 소스만 있습니다. 모델·그림·소리(`public/`, 약 1.3 GB)는 배포본에서 되받습니다.

- `npm install` → `npm run assets` → `npm run dev` : 처음 내려받아 실행하기
- `npm run deploy` : 빌드해서 Cloudflare Pages(프로젝트 `emberfall-abbey`)에 올립니다. 처음 한 번 `npx wrangler login`이 필요합니다. 큰 파일은 gzip으로 묶고, 브라우저가 받으면서 풉니다(`src/engine/net.js`). 파일 하나는 묶은 뒤 25 MiB를 넘을 수 없습니다(지금 가장 큰 것은 `ship.bc7`, 24.9 MB)
- 첫 접속은 시작 전에 약 504 MB, 모두 합쳐 약 643 MB를 받습니다. 시작 지점에서 45 m(적은 55 m) 안의 것과 멀리서도 보이는 절벽·바위산·배만 기다리고, 나머지는 주인공에게 가까운 것부터 플레이 중에 받습니다(`Queue`, `src/engine/stream.js`)
- 배포본의 모델에는 WebP 그림이 없습니다. BC7을 못 쓰는 그래픽카드만 `.webps`를 따로 받습니다(`tools/strip.mjs`, `src/engine/bc.js`)
- 점검: `node tools/tests/late.mjs [주소] [Mbps]`(느린 회선에서 서둘러 시작), `node tools/tests/resume.mjs [주소]`(저장 여섯 곳에서 이어하기)
- `node tools/og.mjs` : 공유 미리보기 그림(`public/og.jpg`)과 아이콘. 제목 화면을 바꾼 뒤, 빌드하고 나서 실행합니다
- 모델 원본(`assets-src`)과 Blender 작업물(`blender/out`), 배 설계 원본은 저장소에 없어서, 에셋을 처음부터 다시 만드는 도구는 그 폴더들이 있어야 돌아갑니다

## 성능 설정

`메뉴 → 설정 → 화면`에서 바꿉니다.

- **화질** : 최상 · 높음 · 성능 우선
- **프레임 상한** : 60(기본) · 120 · 없음. 모니터 주사율을 고르게 나눈 값으로 맞추므로 144 Hz에서 60은 72프레임이 됩니다.
- **해상도** : 자동은 조금 작게 그린 뒤 이전 프레임들을 모아 선명하게 키웁니다. 프레임이 밀리면 스스로 더 낮추고 여유가 생기면 되돌립니다. 원본은 화면 크기 그대로 그립니다.

## 조작

패드를 연결하고 아무 버튼이나 누르면 화면의 모든 안내가 그 패드(Xbox · PlayStation · Switch)의 버튼 그림으로 바뀝니다. 키보드나 마우스를 쓰면 다시 돌아옵니다. 버튼과 키는 `메뉴 → 조작`에서 바꿀 수 있습니다.

| 키보드 / 마우스 | 게임패드 | 동작 |
|---|---|---|
| WASD · 마우스 | 왼쪽 · 오른쪽 스틱 | 이동 · 시점 |
| 왼쪽 클릭 / F | RB / RT | 약공격(암살) / 강공격 |
| 오른쪽 클릭 | LB | 방패. 적의 무기가 번쩍일 때 올리면 완벽 방어 |
| Space | B | 구르기, 멈춰 있으면 백스텝 |
| Shift | B 길게 | 질주 |
| C | 왼쪽 스틱 누르기 | 웅크리기 |
| Alt | 왼쪽 스틱을 조금만 | 천천히 걷기 |
| Q | 오른쪽 스틱 누르기 | 조준 고정 (마우스 · 오른쪽 스틱을 튕기면 대상 바꾸기) |
| R / T | X / Y | 재의 성배 / 푸른 성배 |
| 1 2 3 | 십자 왼쪽 / 위 / 오른쪽 | 기적 |
| V | LT | 도약 (가라앉은 종루에서 작은 종을 울린 뒤, 종루와 불의 요람, 해무리호에서) |
| E | A | 상호작용 |
| Tab / M / Esc | Start / Back / Start | 메뉴 / 지도 / 설정 |

## 익히기

따로 떨어진 튜토리얼은 없습니다. 해안에서 성문까지 가는 첫 길의 적과 지형이 동작을 하나씩 쓰게 만듭니다.

| 만나는 것 | 익히는 동작 |
|---|---|
| 눈을 뜬 자리, 사그라든 성소 불 | 이동, 시점, 상호작용, 성배 |
| 느린 순례자 | 약공격, 이어 베기 |
| 등을 보인 병사 | 웅크리기, 암살 |
| 길을 막은 병사 | 방패, 완벽 방어, 처형 |
| 뛰어드는 적 | 구르기 |
| 방패를 내리지 않는 해골 | 강공격 |
| 잠든 둘 | 천천히 걷기 |
| 성문의 해골 둘 | 앞에서 익힌 것 모두, 기적 |

- 한 줄 안내는 망설이거나 같은 실수를 할 때만 나오고, 이미 해 본 동작은 다시 나오지 않습니다.
- `메뉴 → 수련 기록`에서 해 본 동작과 아직 안 해 본 동작을 볼 수 있습니다.
- `메뉴 → 설정 → 길잡이`로 안내를 끌 수 있습니다.
- 도입부는 E(패드 A)나 Space를 길게 누르면 건너뜁니다.

설계는 [docs/TUTORIAL.md](TUTORIAL.md)에 있습니다.

## 가라앉은 종루 (추가 스테이지)

마지막 보스를 잡고 엔딩을 보면 내진에 우물이 열립니다. 이미 엔딩을 본 저장 파일로 이어서 해도 열려 있습니다.

- 같은 자리에 다섯 층이 겹친 종루입니다. 1층에서 작은 종을 울리면 **도약(V / LT)**을 쓸 수 있습니다.
- 떨어지면 한 층 아래로 이어집니다. 공중에서 공격하면 강하 공격이 나갑니다.
- 지름길 일곱, 매복, 함정, 거짓 벽이 있습니다. 숨은 것마다 먼저 알아챌 수 있는 단서가 있습니다.
- 지도(M)는 가 본 방만 층별로 그려집니다.

기획과 배치는 [docs/BELFRY.md](BELFRY.md)에 있습니다. (층별 설계와 비밀이 모두 적혀 있습니다.)

## 불의 요람 (추가 스테이지)

종지기 오드란을 쓰러뜨리면 종루 맨 아래 「종의 바닥」의 동쪽 벽이 갈라집니다. 이미 쓰러뜨린 저장 파일로 이어서 해도 열려 있습니다.

- 화산 분화구를 따라 다섯 층이 겹쳐 있습니다. 수문 셋을 열 때마다 용암이 내려가고, 잠겨 있던 층과 길이 드러납니다.
- 용암에 닿으면 체력의 30 %를 잃고 튀어 오릅니다. 그사이에 땅으로 방향을 바꾸면 삽니다.
- 흰 증기는 몸을 띄우고, 붉은 숨은 태웁니다. 증기 위로는 높은 곳에서 뛰어내려도 다치지 않습니다.
- 지름길 일곱, 매복 여섯 가지, 적도 함께 맞는 함정, 중간 보스와 마지막 보스가 있습니다. 새 무기 셋과 부적 셋을 얻습니다.
- 지도(M)는 지금 용암이 찬 곳을 붉게 칠합니다.

기획과 배치는 [docs/CRADLE.md](CRADLE.md)에 있습니다. (층별 설계와 비밀이 모두 적혀 있습니다.)

## 해무리호 (추가 스테이지)

불의 요람을 끝내면 해안에 구명정이 떠오릅니다. 타면 바다가 삼켰던 거대한 여객선에 닿습니다. 이미 끝낸 저장 파일로 이어서 해도 열려 있습니다.

- 길이 약 360 m의 배를 고물에서 기관실, 대연회장, 함교를 거쳐 해무리 갑판까지 오릅니다. 배전반 셋을 켤 때마다 불이 들어오고 셔터가 열립니다.
- 젖은 바닥은 전기를 나릅니다. 끊어진 전선이 울면 물에서 나와야 합니다. 적도 함께 맞습니다.
- 중간 보스와 마지막 보스, 지름길, 떨어지는 구명정이 있습니다. 새 무기 하나와 부적 셋을 얻습니다.
- 지도(M)는 가 본 곳만 갑판별로 그려집니다.

기획, 배치, 다시 만드는 법은 [docs/CRUISE.md](CRUISE.md)에 있습니다. (비밀이 모두 적혀 있습니다.)

## 다시 만들기

- `tools/belfry/` : 종루의 지형. 배치는 `src/game/belfry/plan.js`(방·문·구멍)와 `stuff.js`(적·함정·보물)에 있고, `plan.js`를 바꾼 뒤에는 아래를 차례로 실행합니다 (Blender 필요 없음, 합쳐서 1분 안쪽)
  - `node tools/belfry/reach.mjs` : 모든 층이 이어지는지, 기둥이 문을 막거나 물건이 벽에 박히지 않는지 검사
  - `node tools/belfry/build.mjs` : 보이는 돌·충돌·길찾기 만들기
  - `node tools/belfry/gi.mjs` : 간접광 굽기
  - `BASE=http://localhost:5190 node tools/play.mjs tools/tests/belfry/unlock.mjs '?auto' 1600x900` : 자동 점검. `unlock`(해금) `oldsave`(옛 저장) `jumps`(도약) `devices`(문·벽·승강기) `bells`(종) `ambush`(매복·함정) `rites` `fight`(보스) `death` `maps` `load`(4K 부하)
- 불의 요람도 같은 도구를 씁니다. 배치는 `src/game/cradle/plan.js`와 `stuff.js`에 있습니다
  - `node tools/cradle/reach.mjs` → `node tools/belfry/build.mjs place=cradle` → `node tools/belfry/gi.mjs place=cradle lv=0`부터 `lv=3`까지 (간접광은 용암 높이마다 하나씩 네 벌)
  - `PART=a BASE=http://localhost:5190 node tools/play.mjs tools/tests/cradle/ways.mjs '?auto' 1280x720` : 자동 점검. `story` `devices` `traps` `ambush` `ways` `bridge` `hakon` `askara` `maps` `reload` `gear` `load`. 나눠 돌리는 `PART` 값은 각 파일 첫 줄에 있습니다
- `node tools/icons.mjs hammer,odranmaul` : 무기 그림 (개발 서버가 켜져 있어야 합니다)

- `tools/world.sh` : 지형·건축·배치·충돌 (Blender 필요, `ONLY="clois"`처럼 일부만 내보내기 가능)
  - `tools/mend.mjs` : 속이 빈 스캔 폐허·절벽 안에 돌 속을 채우고, 끊긴 밑동을 땅속까지 내리고, 떠 있는 조각을 지웁니다.
  - `tools/floats.mjs` : 땅에서 뜬 돌·통나무·촛불을 찾습니다. `--fix`를 붙이면 땅에 앉힙니다.
  - `tools/holes.mjs blender/out/mended/ 4000 --props` : 걸어 다니는 자리에서 벽이 뚫려 보이는 비율을 잽니다.
- `tools/gi.sh` : 간접광 굽기 (배치나 조명을 바꾼 뒤)
- `tools/credits.mjs` : 크레딧 갱신
- `tools/lods.mjs` : 폐허와 소품에 멀리서 쓸 단순한 모델을 덧붙입니다 (모델을 새로 내보낸 뒤)
- `tools/build-sky.mjs`, `tools/build-bc.mjs` : 하늘과 텍스처를 GPU가 바로 읽는 압축 형식(BC7)으로 변환. `build-bc.mjs`는 바뀐 모델·그림만 다시 만들고, 바닥·벽 텍스처는 `build-bc.mjs sets`로 만듭니다
- `src/game/feet.js` : 계단에서 몸은 경사로처럼 미끄러지고 발은 디딤판을 찾는다(주인공과 26 m 안의 적). 정강이뼈가 따로 달린 적(undead, guard)은 높이만 부드럽게 한다. 측정: `tools/tests/stairs.mjs`, 우현·좌현 계단탑을 키로 오르기: `tools/tests/cruise/towers.mjs`
- `node tools/bones.mjs` : 암살처럼 두 몸이 맞물리는 동작(`src/engine/puppet.js`, `src/game/takedown.js`)이 쓰는 뼈 이름과 몸 치수(입·등·가슴·발목 위치)를 `public/assets/chars/*.json`에 적습니다. `build-chars.mjs`가 끝나면 저절로 실행됩니다
- `node tools/still.mjs` : 시작 화면의 첫 그림 (시작 화면 카메라나 조명을 바꾼 뒤)
- `node tools/test.mjs` : 자동 플레이 점검 전체. 기록과 사진은 `shots/`에 남습니다. `play.bat`이 켜져 있어야 하고, 이름을 붙이면 일부만 실행 (`node tools/test.mjs walk stealth`)
- `tools/tut.sh` : 튜토리얼 봇 여섯(달리는 숙련자, 싸우는 숙련자, 화면 안내만 믿는 초보, 가만히 있는 사람, 패드만, 단위 검사). `tools/tut.sh trust pad`처럼 일부만 실행
- 시험용 브라우저는 책상 위의 실제 패드를 보지 않습니다. 보게 하려면 `PAD=1`을 붙입니다
- `BASE=http://localhost:5190 node tools/play.mjs tools/tests/giant.mjs '?auto&q=perf'` : 묘지의 거인의 모든 공격을 완벽 방어와 네 방향 구르기로 받아 보고, 막기만·구르기만 하는 봇으로 싸워 봅니다. `D=easy|normal|hard`, `ONLY=0…3|swing|fight`로 나눠 실행
- `BASE=http://localhost:5190 node tools/play.mjs tools/tests/takedown.mjs '?auto&q=perf' 640x360` : 배치된 모든 적을 여러 무기로 암살해 보고, 손이 입에 닿는지, 칼이 몸통을 지나는지, 발과 시신이 땅과 벽에 묻히지 않는지 잽니다. `PART=0/2`처럼 나눠 돌리거나 `WP=mace`, `ONLY=3,7`로 좁힐 수 있습니다
- `BASE=http://localhost:5190 node tools/play.mjs tools/tests/charge.mjs '?auto&q=perf' 640x360` : 돌진·도약처럼 다가오는 공격이 실제로 닿는지, 시작 거리와 플레이어의 움직임(서 있기, 다가가기, 좌우, 뒷걸음, 질주, 구르기)별로 잽니다. `TYPES=skeleton,blood`, `CLIP=dash`, `HOW=back,rollE`로 좁힐 수 있습니다
- `B=stelae|overlord node tools/play.mjs tools/tests/reach.mjs '?auto&q=perf'` : 보스의 공격이 보이는 대로 맞는지 거리와 움직임별로 측정 (`TIME=1`을 붙이면 번쩍임과 실제 타격의 시차). `giant.mjs`도 `B=stelae`로 마지막 보스를 잴 수 있습니다
- `node tools/tests/stream.mjs fast|wait|cont` : 시작 시간과 끊김 측정
- `VSYNC=1 BASE=http://localhost:5190 node tools/play.mjs tools/tests/load.mjs '?auto&q=ultra' 3840x2160` : 장소별 프레임 시간·삼각형·그리기 명령 수와, 실제 플레이 때의 GPU 사용률·전력·메모리·CPU 시간. 다른 프로그램을 끄고 하나만 실행
- `tools/tests/gpu.mjs` : 렌더 패스마다 걸린 GPU 시간 · `tools/tests/tris.mjs` : 삼각형과 그리기 명령을 어디에 쓰는지 · `tools/tests/looks.mjs` : 정해진 열두 곳의 사진 (`TAG=이름`, 전후 비교용)

사용한 에셋과 라이선스는 [CREDITS.md](../CREDITS.md)에 있습니다.
