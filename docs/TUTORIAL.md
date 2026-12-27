# 첫 걸음 설계: 해안에서 수도원까지 길이 가르치는 조작

대상은 `ui.tutorial()`(조작 10개를 16초 동안 띄우는 목록)을 없애고, 그 자리를 길과 적과 불빛으로 바꾸는 일이다.
좌표는 07:01에 구워진 `nav.f32`, `col.bvh`, `height.f32`로 계산했다. 아래의 적과 새로 놓는 비석 자리는 모두 걷기 격자 위에 있고 소품과 겹치지 않는다(S2는 이미 있는 돌십자가). 게임 안에서 돌려 본 것은 아니다(7장).

**규칙 다섯 가지**

1. 먼저 장소가 보여 준다. 다음은 적의 고리나 성배 칸에 붙는 버튼 그림이다. 글은 마지막이고 한 줄이다.
2. 글이 나오는 자리는 하나다. 상호작용 안내, 지역 이름, 배너, 획득 표시, 알림이 떠 있으면 글은 기다린다.
3. 한 번 해낸 동작은 저장에 남고 다시는 안내하지 않는다. 안내가 뜨기 전에 해내도 똑같이 남는다.
4. 멈춤, 벽, 횟수 채우기가 없다. 모든 적은 지나쳐 달릴 수 있다.
5. 못 해서 죽어도 문이 닫히지 않는다. 처음 적은 약하고, 같은 동작은 뒤에서 조금 어려운 꼴로 다시 온다.

## 1. 배우는 순서

| 순서 | 동작 | 처음 필요한 곳 | 조금 어렵게 다시 오는 곳 |
|---|---|---|---|
| 1 | 이동, 시점 | B0 눈을 뜬 자리 | 내내 |
| 2 | 상호작용 | B1 해안 성소 | 비석, 상자, 성문 성소 |
| 3 | 재의 성배 | B1 (체력 45%로 깨어난다) | 첫 싸움 뒤 |
| 4 | 약공격, 3연타 | B2 첫 적 | 모든 적 |
| 5 | 웅크리기, 암살 | B3 등을 보인 병사 | B7 잠든 둘, B8 해골의 등 |
| 6 | 방패 | B4 길을 막은 병사 (B2에서 맞으면 그때부터) | B6 두 번 이어 치는 해골 |
| 7 | 구르기 | B5 뛰어드는 적 | B8 해골의 돌진 |
| 8 | 질주 | B5와 B6 사이 빈 오르막 | 황야 |
| 9 | 강공격, 처형 | B6 방패를 내리지 않는 해골 | B8 |
| 10 | 조준 고정 | 적을 놓치거나 두 번 헛칠 때 | B8 |
| 11 | 완벽 방어 | 보통 방어를 세 번 한 뒤 | 모든 적 |
| 12 | 천천히 걷기 | B7 잠든 적 | 회랑 |
| 13 | 성화 투척 | B8 통로 너머 멀리 선 해골 | 황야 |
| 14 | 성소에서 쉬기, 레벨 올리기 | B9 성문 성소 | 다음 성소마다 |

상황이 올 때만 알려 주는 것: 푸른 성배(집중력이 14 아래), 대상 바꾸기(고정한 채 적이 둘), 달리며 찌르기, 장비(새 무기나 묵주를 얻은 뒤), 지도(1분 넘게 목표에 가까워지지 못할 때), 잃은 재 되찾기(첫 죽음 뒤). 벼리기는 대장장이의 대화가 맡는다. 백스텝과 달려 뛰어내려치기는 글로 알리지 않고 '수련 기록'에만 적는다.

## 2. 길: 비트별 설계

거리는 눈을 뜬 자리에서 잰 걷는 길이다. 성문 성소까지 163 m, 조깅으로 약 40초이고 싸우며 가면 5–8분을 예상한다.
yaw는 `(sin, cos)` 방향이다. 0은 남쪽(+z), 1.57은 동쪽(+x).

| 비트 | 거리 | 자리 (x, z) | 있는 것 | 배우는 것 |
|---|---|---|---|---|
| B0 | 0 m | (-43, 127.5) | 봉화, 비석 등불, 성소 불이 한 화면에 | 이동, 시점 |
| B1 | 10 m | (-33.5, 124) | 사그라든 성소 | 상호작용, 성배 |
| B2 | 35 m | (-8, 126.5) yaw -1.57 | 재의 순례자, 약함 | 약공격, 3연타 |
| S0 | 43 m | (-0.7, 130.7) yaw 2.96 | 비석 1 | (등 뒤) |
| B3 | 53 m | (9, 128) yaw 2.14 | 녹슨 순례병, 등을 보임 | 웅크리기, 암살 |
| B4 | 67 m | (21, 120.5) yaw -1.01 | 녹슨 순례병, 길을 향함 | 방패 |
| S1 | 72 m | (26.6, 118.2) yaw -2.31 | 비석 2와 등불 | (구르기) |
| B5 | 87 m | (29.6, 104.6) yaw -0.17 | 재의 순례자, 뛰어듦 | 구르기 |
| S2 | 90 m | (27, 100) | 이미 서 있는 돌십자가에 촛불 | (강공격), 질주 |
| B6 | 109 m | (14, 90) yaw .93 | 해골 파수병, 방패를 안 내림 | 강공격, 처형 |
| B7 | 120, 129 m | (5.5, 82.5), (2.5, 75.5) | 잠든 순례자 둘 (지금 그대로) | 천천히 걷기 |
| B8 | 144, 150 m | (-4, 61.4) yaw 2.3, (-1.6, 55.4) yaw 0 | 해골 둘 | 성화, 배운 것 전부 |
| B9 | 163 m | (-10.5, 45.5) | 성문 성소 | 쉬기, 레벨 |
| B10 | 179 m | (-14, 33) yaw 1.2 | 녹슨 순례병 (지금 그대로) | 반복 |

적 사이 거리는 17.1, 14.2, 18.1, 21.4, 11.3, 7.6 m다. 동료를 깨우는 반경 9 m 안에 드는 쌍은 잠든 둘과 성문의 둘(6.5 m)뿐이고, 잠든 적은 4 m 안에서만 깨어난다.

### B0. 눈을 뜬 자리
- **보이는 것.** 카메라를 yaw 2.05, pitch -.13으로 시작하면 왼쪽 위에 성문 탑의 봉화, 가운데 오른쪽에 언덕의 등불(S1), 오른쪽 아래에 성소 불이 함께 들어온다. 봉화는 길의 표본 24곳 중 22곳에서 보인다. 기본 시점에서는 화면 위로 살짝 벗어나므로, 고개를 들면 찾는 보상이 된다.
- **머뭇거리면.** 2.5초 서 있으면 `{move} 걸음을 옮긴다`. 4 m 걸으면 사라진다. 시점을 전혀 안 움직인 채 걸으면 `{look} 주위를 둘러본다`.
- **아는 사람.** 바로 걸으면 아무것도 안 뜬다.
- 뒤쪽 배 옆의 상자(-60.5, 118)는 그대로 둔다. 안내하지 않는 보상이다. 걸어서 닿는 가장 가까운 점이 1.07 m라 열 수 있다.

### B1. 사그라든 불
- **보이는 것.** 성소의 불이 작게 가라앉아 있다. 다가가면 `{use} 성소에 불을 밝히기`. 밝히면 불이 크게 일어난다.
- **성배.** 순례자는 체력 45%로 깨어난다(붉은 화면은 30% 아래라 안 뜬다). 첫 불은 체력을 채우지 않고 창도 열지 않는다. 성배 칸이 은은하게 빛나고, 밝힌 뒤 2.5초쯤 그대로면 `{flask} 재의 성배로 상처를 달랜다`.
- **지나치면.** 성소에서 14 m 벗어난 뒤 한 번 뜬다. 안 마셔도 B2는 이길 수 있다(한 대에 22, 남은 체력 193).

### B2. 첫 적
- **적.** 할퀴기만 한다. 체력은 그대로 165라 약공격 세 번에 쓰러진다. 그래서 3연타가 저절로 나온다.
- **머뭇거리면.** 3.8 m 안에서 0.9초 → `{light} 베어 낸다`.
- **맞으면.** 한 번이라도 벤 뒤부터 적의 고리 아래에 `{guard}` 그림이 붙는다. 두 번 맞으면 `{guard} 방패를 들어 막는다`.
- **아는 사람.** 첫 타를 바로 치면 글이 없고, 막거나 튕겨 내면 그림도 사라진다.

### B3. 등을 보인 병사
- **보이는 것.** 산 위의 불을 올려다보며 서 있다. 귀가 어두워 조깅으로 다가가도 암살 거리까지 눈치채지 못한다(알아챔 최대 .09). 첫 암살은 거의 누구나 성공한다.
- **비석 S0**(선택): "망루지기 에단 — 산 위의 불만 바라보다, 등 뒤의 발소리를 끝내 듣지 못했다."
- **머뭇거리면.** 13 m 안에서 1초 → `{crouch} 웅크리면 발소리가 죽는다`. 닿으면 지금 있는 `{light} 암살`이 뜬다.
- **들키면.** B4의 방패 연습이 먼저 온다. 같은 약한 병사다.

### B4. 길을 막은 병사
- 폭 9 m 길 한가운데서 내려다본다. 조깅이면 6.3 m에서 알아챈다. 내려치기 하나뿐이고 준비 동작이 1.29초다.
- 번쩍인 뒤에 방패를 들면 언제나 완벽 방어, 그 전에 들고 있으면 보통 방어다. 둘 다 성공으로 친다.
- 자세가 무너지면 새 안내 `{light} 처형`이 뜬다. 3.6초 동안 열려 있다.

### B5. 뛰어드는 적
- 7.5 m에서 알아채고 달려오다 2.6–4.4 m에서 뛰어든다. 준비 1.37초. 고리에 `{roll}` 그림이 붙는다. 붙으면 할퀴기도 한다.
- **비석 S1**(선택): "순례자 마르타 — 저들은 높이 뛰어 덮친다. 뒤로 물러서지 말고 옆으로 구를 것을." 읽는 자리에서 적까지 13.4 m, 시야는 12.4 m라 방해받지 않는다.
- **맞으면.** 한 번 → `{roll} 뛰어드는 적은 옆으로 굴러 피한다`.
- 길은 동쪽으로 5–6 m가 평평하고 서쪽은 2–3 m 뒤부터 비탈이다(6장).

### 쉬는 구간: 돌십자가
- 싸움 없이 21 m. 뒤로 해안과 난파선이 내려다보인다. 4.5초 이상 계속 조깅하면 `{sprint} 누른 채 나아가면 달린다`.
- **비문 S2**(선택): "석공 베네딕트 — 방패 든 해골은 잔매에 흔들리지 않는다. 온 힘을 실은 한 번이면 족하다."

### B6. 방패를 내리지 않는 해골
- 때리지 않을 때는 늘 방패를 든다. 약공격은 튕기고(자세 -4.4/34), 강공격 한 번이면 무너진다(-41.6). 그 뒤 처형이 243 피해라 체력 215를 넘는다.
- **막히면.** 방패를 두 번 치면 `{heavy} 온 힘으로 내리쳐 방패를 무너뜨린다`.
- **다른 길.** 튕겨 내도 되고, 해골이 칠 때 빈틈을 베도 된다. 강공격을 강요하지 않는다.
- 두 번 이어 치므로 방패도 한 단계 어려워진다.

### B7. 잠든 둘
- 길 위에 누워 있다. 조깅은 3.1 m에서 깨우고, 걷거나 웅크리면 깨지 않는다.
- 웅크리기를 아는 사람이 뛰어들면 `{walk} 천천히 걸으면 잠든 자는 깨지 않는다`. 깨워도 보통 적 둘이다.

### B8. 무너진 성문
- 바깥 해골은 안쪽을 보고 서 있어 등 뒤가 열려 있다. 통로 안 해골은 보통 세기다. 돌진, 연타, 강타를 다 쓴다. 여기가 시험이다.
- 통로 밖 17 m에서 보인다. 적을 다섯 쓰러뜨렸으면 `{sp1} 성화를 던져 먼저 친다`. 이후 집중력이 바닥나면 `{flaskfp} 푸른 성배가 집중력을 되돌린다`.
- 통로는 x -5.5…-0.3 하나뿐이라 모두 여기를 지난다. 달려서 지나갈 수는 있다.
- 상자(2.2, 63.8)의 에스토크가 `{menu} 새로 얻은 것을 몸에 지닐 수 있다`를 부른다.

### B9. 성문 성소와 그 뒤
- 다 싸웠다면 잿불이 약 580, 첫 레벨은 400이다. '힘을 기른다' 줄에 '지금 오를 수 있다'가 붙는다.
- 황야 42 m는 달리기와 경치다. 병사 하나(B10)가 배운 것을 되묻는다. 봉화는 수녀 아델이 피운 것이다(대사 한 줄, 4.6).

## 3. 안내가 나오는 방식

### 3.1 한 줄 안내 표
위에 있을수록 먼저다. '먼저 알아야'에 있는 동작을 모르면 뜨지 않는다. 횟수는 죽거나 새로 시작하면 다시 센다.

| id | 상황 (유지 시간) | 글 | 끝나는 조건(= 익힘) | 표시 / 쉼 / 횟수 | 먼저 알아야 |
|---|---|---|---|---|---|
| flask | 체력 35% 아래, 또는 싸움 밖 50% 아래로 2.5초 (1초) | `{flask} 재의 성배로 상처를 달랜다` | 한 번 마심 | 7 / 14초 / 4 | move |
| move | 2.5초 가만히 섬 | `{move} 걸음을 옮긴다` | 4 m 걸음 | 8 / 8초 / 계속 | |
| look | 걷는데 시점을 .3 rad도 안 돌림 (2초) | `{look} 주위를 둘러본다` | 모두 1 rad 돌림 | 6 / 20초 / 3 | move |
| light | 깨어 있는 적이 3.8 m 안 (.9초) | `{light} 베어 낸다` | 약공격이 닿음 | 5 / 3초 / 6 | |
| guard | 막지 않고 두 번 맞음 (.5초) | `{guard} 방패를 들어 막는다` | 막거나 튕겨 냄 | 5 / 6초 / 4 | light |
| roll | 뛰어들기나 돌진에 한 번 맞음 (.5초) | `{roll} 뛰어드는 적은 옆으로 굴러 피한다` | 싸움 중에 구름 | 5 / 10초 / 3 | light |
| heavy | 방패를 두 번 침 (.3초) | `{heavy} 온 힘으로 내리쳐 방패를 무너뜨린다` | 강공격이 닿음 | 6 / 8초 / 4 | light |
| lock | 9 m 안 적이 .6초 화면 밖, 또는 두 번 헛침 | `{lock} 적에게서 눈을 떼지 않는다` | 고정함 | 5 / 12초 / 3 | light |
| parry | 보통 방어 세 번 (.5초) | `무기가 <b>번쩍이는 순간</b> {guard} 들어 올리면 튕겨 낸다` | 완벽 방어 | 7 / 40초 / 3 | guard |
| chain | 네 번 맞혔는데 3타가 없음 (.4초) | `{light} 이어서 벤다. 세 번째가 가장 무겁다` | 3타를 냄 | 5 / 30초 / 2 | light, guard |
| swap | 고정한 채 적이 둘 (2초) | `{swap} 다른 적에게 눈길을 돌린다` | 대상을 바꿈 | 5 / 60초 / 2 | lock |
| crouch | 등을 보이거나 잠든 적이 3–13 m (1초) | `{crouch} 웅크리면 발소리가 죽는다`, 둘째부터 `{crouch} 웅크리고 등 뒤로 다가간다. 뛰면 들킨다` | 웅크려 1.5초 이동 | 5 / 12초 / 3 | |
| walk | 잠든 적 11 m 안에서 조깅 (.3초) | `{walk} 천천히 걸으면 잠든 자는 깨지 않는다` | 천천히 2초 걸음 | 5 / 20초 / 2 | crouch |
| sp | 다섯을 쓰러뜨렸거나 성문을 밝힌 뒤, 적이 9–21 m 앞 (.8초) | `{sp1} 성화를 던져 먼저 친다` | 기적을 씀 | 6 / 30초 / 2 | light |
| flaskfp | 집중력 14 아래, 적이 5 m 밖 (1초) | `{flaskfp} 푸른 성배가 집중력을 되돌린다` | 한 번 마심 | 6 / 30초 / 2 | sp |
| drop | 죽고 되살아난 뒤 (1.5초) | `잃어버린 재는 쓰러진 자리에 남아 있다` | 되찾음 | 7 / – / 1 | |
| rest | 성배가 비고 체력 60% 아래 (3초) | `밝혀 둔 성소에서 쉬면 성배가 다시 찬다` | 성소에서 쉼 | 6 / 90초 / 2 | use |
| equip | 무기나 묵주를 새로 얻음 (1초) | `{menu} 새로 얻은 것을 몸에 지닐 수 있다` | 바꿔 낌 | 7 / 90초 / 2 | |
| sprint | 4.5초 이어서 조깅, 등을 보인 적 없음 | `{sprint} 누른 채 나아가면 달린다` | 모두 1초 달림 | 5 / 25초 / 3 | move |
| dash | 달리며 적 4–11 m (.1초) | `{light} 달리던 기세 그대로 찌른다` | 달려 치기가 닿음 | 4 / 60초 / 2 | light, sprint, heavy |
| map | 60초 넘게 목표에 가까워지지 못함 | `{map} 지도를 펼쳐 길을 짚어 본다` | 지도를 봄 | 7 / 120초 / 2 | move |

### 3.2 글이 아닌 안내
| 무엇 | 언제 | 언제 사라지나 |
|---|---|---|
| 고리 아래 `{guard}` 그림 | 한 번 벤 뒤, 적의 공격이 .85초 안에 닿을 때 | 막으면. 그 뒤로는 고리가 밝아진 순간에만 붙고 완벽 방어를 하면 끝 |
| 고리 아래 `{roll}` 그림 | 뛰어들기, 돌진일 때 | 싸움 중에 구르면 |
| 성배 칸의 빛 | 체력 50% 아래인데 마신 적 없음 | 마시면 |
| `{light}` 처형 | 무너진 적이 2.5 m 안 | 늘 있다. 암살 안내와 같은 것이다 |
| 죽음 화면의 한 줄 | 아직 모르는 것 하나 | 방패 → 구르기 → 성배 → 완벽 방어 순. 다 알면 없다 |

그림은 한 목숨에 스무 번까지만 붙는다. 방패를 끝내 안 쓰는 사람을 계속 재촉하지 않기 위해서다.
죽음 화면의 글: `번쩍이는 칼 앞에서는 방패를 든다 {guard}` / `뛰어드는 적은 옆으로 굴러 피한다 {roll}` / `성배는 아직 비지 않았다 {flask}` / `무기가 번쩍이는 그 순간에 방패를 들어 올린다 {guard}`

### 3.3 아는 사람을 비켜 가는 법
- 익힘은 글이 아니라 **행동**으로 판정한다. 안내가 뜨기 전에 해내면 그 안내는 영영 없다.
- 거의 모든 줄은 멈칫하거나 맞았을 때만 조건이 선다. 예외는 `crouch`, `sprint`, `sp`인데, 1–4.5초를 기다린 뒤라 보통 그 전에 해낸다.
- 끝까지 달리기만 하는 사람은 길 전체에서 많아야 두 줄(성배, 웅크리기)을 볼 것으로 예상한다. 시험의 첫 봇이 이를 잰다.
- 새 순례를 다시 시작해도 같은 원리로 조용하다. 완전히 끄려면 설정의 '길잡이'를 끈다. 이때 글, 그림, 칸의 빛, 죽음 화면 줄이 모두 꺼지고 비석은 남는다.
- **수련 기록**(메뉴 탭)은 스물일곱 동작을 버튼 그림과 함께 늘 보여 주고, 해낸 것에 잿불 표시를 켠다. 과제가 아니라 찾아보는 곳이다. 보상도 진행률도 없다.

### 3.4 저장, 난이도, 장치
- `save.know = { 동작: 1 }`. 옛 저장에 `know`가 없으면: 300초를 넘겼거나, 열을 쓰러뜨렸거나, 수녀를 만났으면 모두 아는 것으로 채운다. 아니면 빈 채로 시작한다. 옛 저장의 해안 성소는 이미 밝혀진 그대로다.
- 난이도: 쉬움과 기본은 아래 표 그대로, 어려움은 부드러움의 40%만 쓴다. 준비 동작은 1.5초를 넘지 않고, 완벽 방어 폭은 번쩍임(.42초)보다 길어지지 않는다.
- 키보드와 패드: 글은 같고 `gl()`이 그림만 바꾼다. 바꾼 키 배치도 따라간다. 도중에 장치를 바꾸면 떠 있는 줄의 그림도 바뀐다(`refresh(root)`).

| 기본 난이도 | 준비 동작 | 완벽 방어 폭 | 한 대 피해 (체력 430) | 어려움이면 (준비 / 폭 / 피해) |
|---|---|---|---|---|
| B2 | 1.38초 | .405초 | 22 | .79 / .24 / 50 |
| B3, B4 | 1.29 | .405 | 31 | .77 / .24 / 64 |
| B5 뛰어들기 | 1.37 | .351 | 35 | .85 / .22 / 71 |
| B6 연타, 강타 | 1.15, 1.31 | .351 | 31, 51 | .73, .83 / .22 / 57, 93 |
| B8 연타, 강타 (보통 적) | .92, 1.05 | .27 | 52, 86 | .66, .76 / .20 / 67, 111 |

## 4. 구현

추가는 새 파일 하나(`src/game/guide.js`, 61줄, 부록)와 아래 갈고리들이다. 줄이 아니라 함수 이름으로 찾는다.

### 4.1 `data.js`: 적 배치
`SPAWNS`의 앞 열 줄을 아래 아홉 줄로 바꾼다. 나머지는 그대로다. 잠든 순례자 (-9, 125.5)는 B2와 1.4 m라 없앤다. 순서에 기대는 코드는 찾지 못했다.

```js
['undead', -8, 126.5, -1.57, { still: 1, soft: { moves: [0], tel: 1.5, dmg: .45, cd: 1.6, parry: 1.5, sight: .75, stun: 1.5 } }],
['undeadsw', 9, 128, 2.14, { still: 1, soft: { moves: [0], tel: 1.4, dmg: .5, cd: 1.5, parry: 1.5, sight: .8, dull: .45, stun: 1.5 } }],
['undeadsw', 21, 120.5, -1.01, { still: 1, soft: { moves: [0], tel: 1.4, dmg: .5, cd: 1.3, parry: 1.5, sight: .8, stun: 1.5 } }],
['undead', 29.6, 104.6, -.17, { still: 1, soft: { moves: [2, 0], tel: 1.3, dmg: .5, cd: 1.2, parry: 1.3, sight: .95, stun: 1.3 } }],
['skeleton', 14, 90, .93, { still: 1, soft: { moves: [0, 2], tel: 1.25, dmg: .6, cd: 1.3, parry: 1.3, sight: .75, stun: 1.5, wall: 1 } }],
['undead', 5.5, 82.5, .6, { sleep: 1 }], ['undead', 2.5, 75.5, .8, { sleep: 1 }],
['skeleton', -4, 61.4, 2.3, { still: 1 }], ['skeleton', -1.6, 55.4, 0, { still: 1, soft: { sight: .8 } }],
```

`soft`의 뜻: `moves` 쓰는 공격 번호, `tel` 준비 동작 배수, `dmg` 피해, `cd` 공격 사이 쉼, `parry` 완벽 방어 폭, `sight` 시야, `dull` 귀와 눈치, `stun` 무너진 시간, `wall` 방패를 내리지 않음.

### 4.2 `data.js`: 비석, 촛불, 봉화
새 모델은 없다. 모두 지금 쓰는 `grave`, `cross2`, `candles`, `candlestand`다.

```js
export const WAYSIDE = [
  { n: '망루지기 에단', t: '산 위의 불만 바라보다, 등 뒤의 발소리를 끝내 듣지 못했다.', x: -.7, y: 5.86, z: 130.7, yaw: 2.96, stone: ['grave', 1, .75], c: [[-.1, 5.93, 130.4], [-1.35, 5.81, 130.5]] },
  { n: '순례자 마르타', t: '저들은 높이 뛰어 덮친다. 뒤로 물러서지 말고 옆으로 구를 것을.', x: 26.6, y: 11.49, z: 118.2, yaw: -2.31, stone: ['cross2', 0, .62], c: [[25.95, 11.37, 118.35]], stand: [27.45, 11.57, 118.2] },
  { n: '석공 베네딕트', t: '방패 든 해골은 잔매에 흔들리지 않는다. 온 힘을 실은 한 번이면 족하다.', x: 27, y: 16.55, z: 100, c: [[27.3, 16.64, 99.15]], stand: [27.93, 16.58, 99.24] }, // 돌십자가는 이미 있다
];
export const BEACON = [[-7.25, 38.6, 61.75, 6], [-7.7, 38.55, 61.7, 4.5], [-6.85, 38.6, 61.85, 4.5], [-7.3, 38.6, 61.4, 3.5], [-7.05, 38.6, 62.1, 3.5]]; // 탑 꼭대기 y 38.82
```

`stand`의 불꽃은 크기 4로 키운다. S1의 등불은 해안의 모든 표본에서 보이고, S2는 오르막 아래(60 m 지점부터)에서 보인다.

### 4.3 `world.js`: 배치 데이터에 더하기
`J`를 읽는 한 곳에 `.then(dress)`를 붙인다. 충돌이나 걷기 격자를 다시 굽지 않는다. 흘려 읽기(`w.more`)와 불꽃, 등불이 모두 이 데이터를 쓰므로 따로 할 일이 없다.

```js
const FL = { candles: [[0, .366, -.015], [.052, .267, .021], [-.053, .219, .016]], candlestand: [[0, 1.5, .003], [.277, 1.316, -.002], [-.276, 1.312, .002], [-.002, 1.312, -.276], [-.001, 1.311, .274]] };
const dress = (L) => { const put = (k, p, yaw, s, v) => (L.props[k] ??= []).push({ p, q: [0, Math.sin(yaw / 2), 0, Math.cos(yaw / 2)], s, v }); const lit = (k, p, f) => { put(k, p, 0, 1, 0); for (const o of FL[k]) L.flames.push([p[0] + o[0], p[1] + o[1], p[2] + o[2], f]); }; for (const w of WAYSIDE) { if (w.stone) put(w.stone[0], [w.x, w.y, w.z], w.yaw, w.stone[2], w.stone[1]); w.c.forEach((p) => lit('candles', p, 1)); if (w.stand) lit('candlestand', w.stand, 4); const q = w.stand ?? w.c[0]; L.lights.push([q[0], q[1] + (w.stand ? 1.7 : .6), q[2], 1, .5, .19, 7, 7]); } return L; };
```

### 4.4 `enemy.js`: 부드러운 적
- 생성자: `const D = ENEMIES[type]` 대신 `const rd = soften(G, opt.soft), D = opt.soft ? gentle(ENEMIES[type], rd) : ENEMIES[type]`. `super` 뒤에 `this.rd = rd`.
```js
const ONE = { tel: 1, dmg: 1, cd: 1, parry: 1, sight: 1, dull: 1, stun: 1 };
const soften = (G, s) => { if (!s) return ONE; const k = G.setting.diff === 'hard' ? .4 : 1, r = { ...s }; for (const q in ONE) r[q] = 1 + ((s[q] ?? 1) - 1) * k; return r; };
const gentle = (D, R) => ({ ...D, dmg: D.dmg * R.dmg, sight: D.sight * R.sight, cd: D.cd.map((t) => t * R.cd), moves: R.moves ? D.moves.map((m, i) => (R.moves.includes(i) ? m : { ...m, w: 0 })) : D.moves }); // 번호는 그대로라 chain이 안 깨진다
```
- `_tele`: `k = this.G.dif.tel * this.rd.tel`. 보스가 아닌 쪽의 `want`를 `Math.min(1.5, …)`로 묶는다.
- `sense`: `const n = P.noise * this.rd.dull`, 그리고 `if (r > 0)` 바로 앞에 `r *= this.rd.dull`.
- `s_idle`: 맨 앞에 `if (this.opt.still && this.aware < .1) this.turn(this.home[2], 1.4, dt)`. 의심하다 돌아온 병사가 다시 등을 보인다.
- `stun`: `this.stunT = this.boss ? 3.2 : 2.4 * this.rd.stun`.
- `wall`: `update`에서 `if (this.rd.wall && this.weap.L && !this.guarding && this.st > .25 && (this.state === 'chase' || this.state === 'circle')) { this.guarding = true; this.upperPlay('guard', { fade: .2 }); }`. `hurt`의 방패 가지에서 자세 피해를 `h.poise * (this.rd.wall && !h.heavy ? .2 : .8)`로, 반반 확률로 방패를 내리는 줄 앞에 `!this.rd.wall &&`를 붙이고, `this.G.after(.4, () => this.guarding && this.upperPlay('guard', { fade: .15 }))`로 자세를 되돌린다.

### 4.5 `player.js`
- `hurt(h, p)`를 `_hurt`로 이름을 바꾸고 `hurt(h, p) { const r = this._hurt(h, p); this.G.guide.took(h, r); return r; }`를 둔다.
- 완벽 방어 비교를 `this.guardT < G_parry(G, h.src)`로 바꾼다.
- `_hit`: `e.hurt(...)` 바로 뒤에 `G.guide.gave(e, r)`.
- `drink`: 실제로 채워지는 `after(.62)` 안에서 `this.G.guide.did(blue ? 'flaskfp' : 'flask')`.

### 4.6 `game.js`
- `newSave()`: `shrines: []`, `know: {}`. 생성자 끝에 `this.guide = new Guide(this)`.
- `load()`: 저장이 있고 `know`가 없으면 `know = s.time > 300 || s.kills >= 10 || s.flags?.nun ? Object.fromEntries(IDS.map((i) => [i, 1])) : {}`.
- `spawnAll`의 열쇠 `k`에 `this.setting.diff`를 넣는다. 제목 화면에서 미리 준비한 적은 그때 난이도로 부드러워졌기 때문이다.
- `placeAt(…, fresh)`: yaw 1.35를 2.05로, `cam.pitch = fresh ? -.13 : .1`.
- `begin(fresh)`: `placeAt` 뒤에 `if (fresh) P.hp = Math.round(P.maxHP * .45)`, 그리고 `this.guide.zero(); this.lit()`.
- `intro()`의 `end`에서 `this.ui.tutorial()`을 지운다.
- `hint()`, `flags.h_*`, `update`의 숨기 안내 검사(`hintT`)를 지운다. `onCue(e)`는 `this.guide.cue(e)`.
- `update`의 안내 부분:
```js
const it = this.interact(), sb = this.stabTarget(), ct = !sb && this.critTarget();
if (ct) this.ui.prompt('처형', 'light'); else if (sb && !it) this.ui.prompt(sb.D.elite ? '급습' : '암살', 'light'); else this.ui.prompt(it ? it[1] : null, 'use');
if (it && this.input.pressed('KeyE')) { this.guide.did('use'); it[2](); }
```
  이 `if/else`가 모두 끝난 다음 줄에 `this.guide.update(dt)`. 안내보다 먼저 돌면 두 글이 한 프레임 겹친다.
- `rest(id)`: `if (first)` 안 배너 뒤에 `this.lit()`, 2.2초 뒤에 `if (id === 'beach') { S.shrine = id; this.store(); P.toFree(); this.mode = 'play'; this.input.end(); return; }`. 그 아래 평소 길에는 `this.guide.did('rest')`.
- `interact()`: 비문. 읽는 동안에는 목록에서 빠지므로 안내와 글이 겹치지 않는다.
```js
if (!this.inCombat) for (const w of WAYSIDE) { const d = Math.hypot(w.x - P.x, w.z - P.z); if (this.guide.book?.w !== w && d < 2.1 && Math.abs(w.y - P.y) < 2) c.push([d + .6, '비문을 읽기', () => this.guide.read(w)]); }
```
  잃어버린 재를 되찾는 항목에는 `this.guide.did('drop')`.
- `onDeath()`: `this.ui.death(this.guide.dying())`, 되살아난 뒤 `this.guide.zero()`.
- `_world()`: 성소 불꽃 목록 끝에 `BEACON`을 잇고 그 결과를 `this.fireM`에 둔다. 비석(`w.stone`)마다 NPC와 같은 방식으로 `phys.gates`에 반지름 .45 원을 넣는다. 끝에서 `this.lit()`.
```js
lit() { const A = this.fireM.geometry.attributes.fA, S = this.save.shrines; this.fireK ??= A.array.slice(); this.fires.forEach((f, k) => { const on = S.includes(f.id); for (let i = 0; i < 9; i++) { const j = (k * 9 + i) * 4 + 3; A.array[j] = this.fireK[j] * (on ? 1 : i < 3 ? .5 : 0); } const s = this.src.find((q) => Math.hypot(q.p.x - f.p.x, q.p.z - f.p.z) < .5); if (s) s.I = (s.I0 ??= s.I) * (on ? 1 : .35); }); A.needsUpdate = true; }
```
- 수녀의 첫 대사 끝에 한 줄: `'성문 위의 불을 보고 오셨지요. 누군가 돌아올까 봐, 꺼뜨리지 않고 있었습니다.'`

### 4.7 `ui.js`, `ui.css`
- 지우기: `HINTS`, `hint()`, `tutorial()`, `.tut`, `.hint`.
- 한 줄 안내. 상호작용 안내와 같은 자리(아래에서 17vh)에 둔다. 둘은 동시에 뜨지 않으므로 눈이 갈 곳이 하나다.
```js
strip(t, c = '') { const k = t && t + c; if (k === this._sk) return; this._sk = k; const e = this.stripE; if (t) { e.innerHTML = tx(t); e.className = 'strip on ' + c; } else e.classList.remove('on'); }
busy() { return !!this._p || this.toasts.children.length + this.gots.children.length + this.qn.children.length > 0 || this.areaE.classList.contains('on') || this.banE.classList.contains('on') || this.stillOn || this.menuOn; }
```
```css
.strip{position:absolute;left:50%;bottom:17vh;transform:translate(-50%,6px);opacity:0;transition:.14s;padding:.9vh 2.6vh;background:linear-gradient(90deg,transparent,rgba(9,7,6,.8) 16%,rgba(9,7,6,.8) 84%,transparent);font-size:1.95vh;white-space:nowrap}.strip.on{opacity:1;transform:translate(-50%,0);transition:.3s}.strip b{color:#f3b878;font-weight:400}.strip.ep{white-space:normal;max-width:80vh;text-align:center;line-height:1.7}.strip.ep i{display:block;font-style:normal;color:var(--brass);font-size:1.6vh}
.tele em{position:absolute;left:0;top:3.8vh;transform:translateX(-50%);font-style:normal;font-size:2.4vh}.slot.call{border-color:var(--ember);animation:call 1.6s ease-in-out infinite}@keyframes call{50%{box-shadow:0 0 2.4vh rgba(240,138,60,.75)}}.death p{position:absolute;bottom:26vh;width:100%;text-align:center;font-size:2vh;color:var(--bone)}
```
- `_combat`: `.tele`에 `<em></em>`를 더하고, 고리마다 `const g = G.guide.ring(e) ?? ''; if (q.g !== g) { q.g = g; q.e.querySelector('em').innerHTML = g ? gl(g) : ''; }`. `now`는 `e.hitIn < G_parry(G, e)`.
- `_hud`: 칸을 다시 그리는 열쇠 `k`에 `G.guide.slot()`을 넣고, 같은 이름의 칸에 `call`을 붙인다.
- `death(t)`: `deathE`에 `<p></p>`를 두고 `tx(t ?? '')`를 넣는다.
- `did`를 부를 곳: `_a_eq`(무기나 묵주를 바꿀 때) `'equip'`, `_t_map` `'map'`, 레벨 결정 `'level'`, 벼리기 성공 `'smith'`.
- 성소 창의 '힘을 기른다': `레벨 N` 뒤에 잿불이 충분하면 ` · 지금 오를 수 있다`.
- 설정: `row('길잡이', seg('guide', yn, s.guide !== false), '처음 하는 동작을 필요한 순간에만 짚어 준다')`. `_a_sys`의 켜고 끄는 목록에 `'guide'`.
- 메뉴 탭 `['lrn', '수련 기록']`을 '여정' 뒤에. 줄마다 `gl(id)`, 이름, 설명. `save.know[id]`면 밝게.

| 묶음 | 동작 (id: 이름 — 설명) |
|---|---|
| 몸가짐 | move: 이동 / look: 시점 / use: 상호작용 / sprint: 질주 — 싸움 중에는 스태미나가 빨리 준다 / crouch: 웅크리기 — 발소리가 거의 없다 / walk: 천천히 걷기 / roll: 구르기 — 앞부분은 칼이 지나간다 / back: 백스텝 — 멈춘 채 구르면 뒤로 물러난다 |
| 싸움 | light: 약공격 / chain: 이어 베기 — 세 번째가 가장 무겁다 / heavy: 강공격 — 방패를 무너뜨린다 / dash: 달려 치기 — 약공격은 찌르고 강공격은 뛰어 내리친다 / guard: 방패 / parry: 완벽 방어 — 번쩍이는 순간에 든다 / crit: 처형 — 무너진 적에게 약공격 / lock: 조준 고정 / swap: 대상 바꾸기 / stab: 암살 — 들키지 않고 등 뒤에서 약공격 |
| 성물과 기적 | flask: 재의 성배 / flaskfp: 푸른 성배 / sp: 기적 |
| 순례 | rest: 성소에서 쉬기 / level: 힘을 기르기 / smith: 무기 벼리기 / equip: 장비 바꾸기 / map: 지도 / drop: 잃은 재 되찾기 |

그림이 없는 id는 이렇게 바꿔 쓴다: chain, crit, stab, dash → `light`, parry → `guard`, back → `roll`, sp → `sp1`, rest, level, smith, drop → `use`, equip → `menu`.

## 5. 시험 계획

`tools/tests/tutorial.mjs` 하나에 봇 넷과 단위 검사. 새 게임으로 시작하려면 `G.begin(true)` 뒤에 `G.timers = []; G.cine.t = 99`로 도입부를 넘긴다. 타이머를 비우지 않으면 9.4초에 일어나는 동작이 놀이 중에 다시 나온다.
**주의:** 화면 글은 `setTimeout`(실제 시간)으로 사라진다. `step()`은 실제보다 빨라서 지역 이름이 계속 떠 있고 안내가 안 나온다. 시험 첫머리에서 `window.setTimeout`과 `clearTimeout`을 `G.t` 기준으로 바꿔 끼운다.
모든 봇이 매 프레임 재는 것: 안내 줄과 상호작용 안내가 함께 떠 있는 프레임(합격: 0), 안내가 바꾼 `G.mode`(0), 본 줄의 목록.

| 봇 | 하는 일 | 합격 |
|---|---|---|
| 다 아는 사람, 달리기 | 2장 자리를 이어 질주. 싸우지 않음 | 게임 시간 60초 안에 성문 성소 2.5 m 안. 살아 있음. 본 줄 2개 이하 |
| 다 아는 사람, 싸움 | 다가가 3연타, `hitIn < .2`에 방패, B3 암살, B6 강공격 | 사망 0. 본 줄 3개 이하. `know`에 light, chain, guard, parry, crit, stab, heavy |
| **안내만 믿는 사람** | 이동만 안다. 버튼은 화면의 줄, 고리, 안내에 그 그림이 뜬 지 .6초 뒤에만 누름 | 성문까지 사망 3 이하. `know`에 use, flask, light, guard, roll, heavy, crouch, stab. 이 봇이 설계의 핵심 시험이다 |
| 아무것도 못 하는 사람 | 5초 서 있다가 B2로 걸어가 가만히 맞음 | `move` 줄이 6초 안. 접촉 2초 안에 `light` 줄. 20초 넘게 버팀. 죽음 화면에 `{guard}` 줄. 되살아난 뒤 체력 100%, 같은 안내가 다시 나옴 |
| 패드만 | `pad.mjs`의 가짜 패드로 '안내만 믿는 사람'을 되풀이. 걷기는 스틱 .4, 질주는 B 길게 | 위와 같음. 줄과 고리 안에 `kbd` 0개 |

단위 검사
| 무엇 | 합격 |
|---|---|
| 적 아홉과 비석 셋의 자리 | 바닥 높이 차 .15 m 아래. 2초 뒤 .3 m 넘게 안 밀림 |
| B2–B6 준비 동작 | 3.4 표의 값 ±.08초 |
| B4 방패 | `hitIn` .38에 들면 완벽 방어. 보통 적은 같은 시점에 보통 방어 |
| B3 | 조깅 접근으로 `stabTarget()`이 잡힘. 10초 의심시킨 뒤 돌려보내면 yaw가 2.14로 돌아옴 |
| B5 | 조깅으로 다가가면 첫 공격이 `jumpatk`. 열 번 중 여덟 번 이상 |
| B5 길 | 80, 84, 87 m 지점에서 좌우로 구름. 사망 0, 2 m 넘는 추락 0 |
| B6 | 약공격 다섯 번에 방패 유지. 강공격 한 번에 `stun`. 처형으로 사망 |
| B1 | 밝힌 뒤 체력 그대로, 옆 창 없음. 두 번째에는 창이 열림 |
| 길잡이 끔 | 3분 동안 줄, 그림, 칸의 빛 0 |
| 옛 저장 | `time: 999`, `know` 없음 → 모두 익힘, 해안 성소 밝음 |

`e2e.mjs`, `stealth.mjs`, `tele.mjs`, `pose.mjs`는 `flags.h_*`를 켜 두는데, 지워도 해는 없다. `e2e.mjs`의 성배 검사(4 → 3)는 그대로 통과해야 한다.

## 6. 위험과 선택

| 문제 | 추천 |
|---|---|
| B5에서 서쪽으로 구르면 비탈로 미끄러진다. 길 가운데에서 서쪽으로 2–3 m 뒤부터 경사가 커진다 | 그대로 두고 5장의 'B5 길' 검사로 확인. 추락이 나오면 적을 동쪽으로 .5 m 옮긴다. 바위가 1.4 m 옆이라 그 이상은 안 된다 |
| B5에게 질주로 달려들면 뛰어들기 거리를 지나쳐 할퀴기가 나온다 | 받아들인다. 구르기는 B8의 돌진에서 다시 온다 |
| 상처 입고 깨어나는 것이 벌로 느껴질 수 있다 | 45%를 유지. 난파 직후라는 이야기에 맞고 첫 적은 아홉 대를 때려야 쓰러뜨린다. 불편하다는 반응이 나오면 글만 빼고 성배 칸의 빛은 남긴다 |
| 첫 불이 체력을 안 채워 뒤의 성소와 다르다 | 유지. 채우면 성배를 배울 곳이 없어진다 |
| 준비 동작 1.4초가 굼떠 보일 수 있다 | 약한 적 넷에만 쓰므로 유지. 어색하면 `tel`만 1.25로 |
| 봉화가 기본 시점에서 화면 위로 벗어난다 | 시작 시점만 낮춘다. 길잡이는 S1, S2 등불이 맡는다 |
| 13초 도입부를 넘길 수 없다 | 이번 범위 밖이지만 `{use}` 길게 눌러 넘기기를 권한다 |
| 죽을수록 적을 더 약하게 | 넣지 않는다. 안내가 다시 나오는 것으로 충분하다 |

## 6-1. 만들면서 바꾼 것

설계와 다르게 구현한 곳. 코드가 기준이다.

- **시작 자리** (-43, 121.5) → (-43, 127.5), 방향 2.0. 원래 자리에서는 큰 바위가 첫 성소로 가는 곧은 길을 막았다. 지금은 앞으로 걷기만 하면 불에 닿는다.
- **성소 화덕**에 충돌 원을 더했다. 전에는 불 위에 올라설 수 있었다.
- **B5 길가**에 돌 여덟 개(`KERB`)를 놓았다. 오른쪽으로 구르면 7 m 아래로 떨어지던 곳이다.
- **B6 해골**은 방패로 두 번 막거나 5초가 지나기 전에는 먼저 치지 않는다. 전에는 휘두르는 틈에 약공격만으로 쓰러져 강공격을 쓸 일이 없었다.
- **구르기, 방패, 강공격 줄**은 한 번 보이고 나면 같은 실수를 다시 해야 나온다.
- **웅크리기 줄**은 등을 보인 적이 있으면 더 일찍 나온다(.6초).
- 싸움 숙련자 봇의 기준을 '같은 줄이 두 번 나오지 않고 다섯 줄 이하'로 바꿨다. 맞기 전에 베어 넘기는 봇은 방패를 배울 일이 없어서 guard와 parry를 필수에서 뺐다.

## 7. 확인한 것과 못 한 것
- **계산으로 확인:** 자리, 적 사이 거리, 접근 방식별 알아채는 거리, 봉화와 등불의 가시선, 시작 화면 구도, 길의 폭, 상자 접근.
- **흉내 낸 환경에서 확인:** 부록의 `guide.js`를 가짜 게임 객체로 돌려 줄의 순서, 달리는 사람의 조용함, 비문 닫힘을 봤다. 안내 글과 상호작용 안내는 최대 한 프레임 겹쳤고, 4.6의 호출 순서가 이를 없앤다.
- **못 한 것:** 실제 게임, 4장의 다른 코드 조각, 준비 동작을 1.4초로 늘린 모습. 5–8분이라는 시간과 2장의 "거의 누구나 성공"은 사람으로 재지 않은 예상이다.
- 지도 데이터는 계산한 뒤로 바뀌지 않았다. .42 m 아래 턱을 넘게 된 변경은 갈 수 있는 곳을 넓힐 뿐이라 자리 계산에 영향이 없다고 본다.
- 적의 알아채는 거리는 걷기 격자의 최단 길을 따라 계산했다. 길 가장자리로 돌아가면 달라진다.

## 부록. `src/game/guide.js`

```js
// learning by doing: watches what the pilgrim has already done; only when he hesitates or fails does one short line appear
const LEAP = /jumpatk|dash|ov_spin|pound/; const near = (c, a, b) => c.foe && c.fd >= a && c.fd < b;
// order = priority. need: known before; when(c, a): situation holds; wait: seconds it must hold; show / gap: seconds; max: times until death or a new game; fight: may appear in combat
export const LESSONS = [
  { id: 'flask', need: ['move'], fight: 1, wait: 1, show: 7, gap: 14, max: 4, when: (c, a) => c.S.flasks > 0 && !c.unlit && (c.hp < .35 || (c.hp < .5 && a.low > 2.5)), t: '{flask} 재의 성배로 상처를 달랜다' },
  { id: 'move', wait: 0, show: 8, gap: 8, max: 99, when: (c, a) => a.still > 2.5 && a.move < 1, t: '{move} 걸음을 옮긴다' },
  { id: 'look', need: ['move'], wait: 2, show: 6, gap: 20, max: 3, when: (c, a) => a.look < .3 && c.v > 1, t: '{look} 주위를 둘러본다' },
  { id: 'light', fight: 1, wait: .9, show: 5, gap: 3, max: 6, when: (c) => near(c, 0, 3.8), t: '{light} 베어 낸다' },
  { id: 'guard', need: ['light'], fight: 1, wait: .5, show: 5, gap: 6, max: 4, when: (c, a) => a.raw >= 2 && near(c, 0, 7), t: '{guard} 방패를 들어 막는다' },
  { id: 'roll', need: ['light'], fight: 1, wait: .5, show: 5, gap: 10, max: 3, when: (c, a) => a.leap >= 1 && near(c, 0, 9), t: '{roll} 뛰어드는 적은 옆으로 굴러 피한다' },
  { id: 'heavy', need: ['light'], fight: 1, wait: .3, show: 6, gap: 8, max: 4, when: (c, a) => a.shield >= 2 && near(c, 0, 6), t: '{heavy} 온 힘으로 내리쳐 방패를 무너뜨린다' },
  { id: 'lock', need: ['light'], fight: 1, wait: .2, show: 5, gap: 12, max: 3, when: (c, a) => near(c, 0, 9) && (a.off > .6 || a.whiff >= 2), t: '{lock} 적에게서 눈을 떼지 않는다' },
  { id: 'parry', need: ['guard'], fight: 1, wait: .5, show: 7, gap: 40, max: 3, when: (c, a) => a.block >= 3 && near(c, 0, 7), t: '무기가 <b>번쩍이는 순간</b> {guard} 들어 올리면 튕겨 낸다' },
  { id: 'chain', need: ['light', 'guard'], fight: 1, wait: .4, show: 5, gap: 30, max: 2, when: (c, a) => a.hits >= 4 && near(c, 0, 4), t: '{light} 이어서 벤다. 세 번째가 가장 무겁다' },
  { id: 'swap', need: ['lock'], fight: 1, wait: 2, show: 5, gap: 60, max: 2, when: (c) => c.P.lock && c.n > 1, t: '{swap} 다른 적에게 눈길을 돌린다' },
  { id: 'crouch', wait: 1, show: 5, gap: 12, max: 3, when: (c) => c.back && c.bd > 3 && !c.P.crouch, t: '{crouch} 웅크리면 발소리가 죽는다', more: '{crouch} 웅크리고 등 뒤로 다가간다. 뛰면 들킨다' },
  { id: 'walk', need: ['crouch'], wait: .3, show: 5, gap: 20, max: 2, when: (c) => c.back?.state === 'sleep' && c.bd < 11 && !c.P.crouch && c.v > 2.3, t: '{walk} 천천히 걸으면 잠든 자는 깨지 않는다' },
  { id: 'sp', need: ['light'], fight: 1, wait: .8, show: 6, gap: 30, max: 2, when: (c) => (c.S.kills >= 5 || c.S.shrines.includes('gate')) && c.front && c.P.fp >= 14 && c.fd > 7 && !c.P.sprinting, t: '{sp1} 성화를 던져 먼저 친다' },
  { id: 'flaskfp', need: ['sp'], fight: 1, wait: 1, show: 6, gap: 30, max: 2, when: (c) => c.P.fp < 14 && c.S.fpflasks > 0 && c.fd > 5, t: '{flaskfp} 푸른 성배가 집중력을 되돌린다' },
  { id: 'drop', wait: 1.5, show: 7, gap: 60, max: 1, when: (c) => c.S.drop && c.S.deaths < 4, t: '잃어버린 재는 쓰러진 자리에 남아 있다' },
  { id: 'rest', need: ['use'], wait: 3, show: 6, gap: 90, max: 2, when: (c) => !c.S.flasks && c.hp < .6 && c.calm > 5 && c.S.shrines.length, t: '밝혀 둔 성소에서 쉬면 성배가 다시 찬다' },
  { id: 'equip', wait: 1, show: 7, gap: 90, max: 2, when: (c) => c.S.weapons.length + c.S.talismans.length > 1 && c.calm > 3, t: '{menu} 새로 얻은 것을 몸에 지닐 수 있다' },
  { id: 'sprint', need: ['move'], wait: 0, show: 5, gap: 25, max: 3, when: (c, a) => a.jog > 4.5 && !c.back && c.calm > 4, t: '{sprint} 누른 채 나아가면 달린다' },
  { id: 'dash', need: ['light', 'sprint', 'heavy'], fight: 1, wait: .1, show: 4, gap: 60, max: 2, when: (c) => c.P.sprinting && near(c, 4, 11), t: '{light} 달리던 기세 그대로 찌른다' },
  { id: 'map', need: ['move'], wait: 0, show: 7, gap: 120, max: 2, when: (c, a) => c.calm > 5 && a.lost > 60, t: '{map} 지도를 펼쳐 길을 짚어 본다' },
];
export class Guide {
  constructor(G) { this.G = G; this.zero(); }
  zero() { this.cur = this.book = this.c = this.last = this.l0 = null; this.q = this.tk = 0; this.y0 = undefined; this.s0 = 'free'; this.st0 = 0; this.m = {}; this.a = { move: 0, look: 0, still: 0, jog: 0, sprint: 0, sneak: 0, walk: 0, rolls: 0, raw: 0, leap: 0, block: 0, shield: 0, hits: 0, whiff: 0, off: 0, lost: 0, low: 0, cues: 0, best: 1e9, ob: '' }; this.G.ui?.strip(null); }
  get K() { return (this.G.save.know ??= {}); } get on() { return this.G.setting.guide !== false; }
  did(id) { if (!id || this.K[id]) return; this.K[id] = 1; if (this.cur?.id === id) this.hide(); }
  cue(e) { if (this.ring(e)) this.a.cues++; }
  // ---- results of blows, called from Player.hurt and Player._hit
  took(h, r) { const a = this.a; if (r === 'parry' || r === 'block') { this.did('guard'); a.raw = 0; if (r === 'parry') this.did('parry'); else a.block++; } else if (r === 'dodge') { if (this.G.player.state === 'roll') this.did('roll'); } else if (r === 'hit') { a.raw++; this.last = h.src?.mv?.clip; if (LEAP.test(this.last)) a.leap++; } }
  gave(e, r) { const a = this.a, k = this.G.player.mvId; if (/^h/.test(k)) this.did('heavy'); if (/^l/.test(k)) { this.did('light'); if (r === 'block') a.shield++; else a.hits++; } if (/dash|jump/.test(k)) this.did('dash'); }
  // ---- what the body does, read from its state every frame
  watch(dt) { const G = this.G, P = G.player, a = this.a, v = Math.hypot(P.vel.x, P.vel.z), free = P.state === 'free', c = this.c;
    if (P.wish) { a.still = 0; a.move += v * dt; } else a.still += dt; if (a.move > 4) this.did('move');
    const y = G.cam.yaw, dy = Math.abs(y - (this.y0 ?? y)); this.y0 = y; if (!P.lock && G.cam.recenter === undefined && dy < .5) a.look += dy; if (a.look > 1) this.did('look');
    a.low = c && !G.inCombat && !c.unlit && c.hp < .5 ? a.low + dt : 0; a.jog = free && !P.sprinting && v > 3.3 ? a.jog + dt : 0; if (P.sprinting && (a.sprint += dt) > 1) this.did('sprint'); if (P.crouch && v > .3 && (a.sneak += dt) > 1.5) this.did('crouch'); if (free && !P.crouch && !P.guard && P.wish && v > .3 && v < 2.2 && (a.walk += dt) > 2) this.did('walk');
    if (P.state !== this.s0 || P.st < this.st0) { if (this.s0 === 'attack' && !this.mv0?.stab) a.whiff = this.h0 ? 0 : a.whiff + (c?.fd < 5 ? 1 : 0); if (P.state === 'attack') { if (P.mvId === 'l3') this.did('chain'); if (P.mvId === 'crit') this.did('crit'); if (P.mv.stab) this.did('stab'); } else if (P.state === 'roll') { if (P.cur === 'dback') this.did('back'); else if (G.inCombat || ++a.rolls > 2) this.did('roll'); } else if (P.state === 'cast') this.did('sp'); }
    this.s0 = P.state; this.st0 = P.st; this.mv0 = P.mv; this.h0 = P.hitSet.size; if (P.lock && P.lock !== this.l0 && !G.bossE) { this.did('lock'); if (this.l0?.alive) this.did('swap'); } this.l0 = P.lock;
    a.off = c?.foe && c.fd < 9 && !G.onScreen(c.foe) ? a.off + dt : 0; const o = G.ui.objective?.p; if (o) { const d = Math.hypot(o[0] - P.pos.x, o[1] - P.pos.z); if (a.ob !== '' + o || d < a.best - 4) { a.ob = '' + o; a.best = d; a.lost = 0; } else if (P.wish && !G.inCombat) a.lost += dt; } }
  // ---- the situation, ten times a second
  look() { const G = this.G, P = G.player, S = G.save, c = { P, S, hp: P.hp / P.maxHP, v: Math.hypot(P.vel.x, P.vel.z), calm: G.calm ?? 9, n: 0, foe: null, fd: 99, back: null, bd: 13, front: null, ff: 21, unlit: G.fires.some((f) => !S.shrines.includes(f.id) && f.p.distanceTo(P.pos) < 14) };
    for (const e of G.enemies) { if (!e.alive || e.hidden || e.boss && e.state === 'wait') continue; const d = e.pos.distanceTo(P.pos); if (d > 21) continue; if (!e.unaware) { if (d < 10) c.n++; if (d < c.fd) { c.foe = e; c.fd = d; } } const slp = e.state === 'sleep', av = Math.abs(e.angleTo(P.pos.x, P.pos.z)), b = !(this.K.crouch && this.K.walk) && e.unaware && !e.boss && d < c.bd && (slp || av > 1.7), f = !this.K.sp && d > 9 && d < c.ff && !slp && (!e.unaware || av < 1.3 || d > 12); if ((b || f) && G.visible(e, 21)) { if (b) { c.back = e; c.bd = d; } if (f) { c.front = e; c.ff = d; } } }
    return (this.c = c); }
  show(L, m) { m.n++; m.t = 0; m.cool = L.gap; this.cur = { id: L.id, L, left: L.show, on: 0 }; this.G.ui.strip(m.n > 1 && L.more ? L.more : L.t); }
  hide() { this.cur = null; this.q = this.G.inCombat ? 2 : 4; this.G.ui.strip(null); }
  // an epitaph stays while the reader stands by it
  read(w) { this.cur = null; this.book = { w, left: 9, on: 0 }; this.G.ui.strip(`<i>${w.n}</i>${w.t}`, 'ep'); }
  update(dt) { const G = this.G, P = G.player, ui = G.ui; if (G.mode !== 'play' || !P.alive) { if (this.cur || this.book) { this.book = null; this.hide(); } return; } this.watch(dt); if ((this.tk -= dt) <= 0) { this.tk = .1; this.look(); } const c = this.c, a = this.a; if (this.book) { const w = this.book.w; this.book.on += dt; if ((this.book.left -= dt) < 0 || G.inCombat || (this.book.on > .2 && ui._p) || Math.hypot(w.x - P.pos.x, w.z - P.pos.z) > 3.4) { this.book = null; this.hide(); } return; }
    const busy = ui.busy() || !this.on; if (this.cur) { const k = this.cur; k.on += dt; if ((k.left -= dt) < 0 || busy || (k.on > 1.2 && !k.L.when(c, a)) || (G.inCombat && !k.L.fight)) this.hide(); return; }
    this.q -= dt; const ring = G.enemies.some((e) => e.state === 'attack' && e.hitIn > 0 && e.hitIn < .85 && this.ring(e)); for (const L of LESSONS) { const m = (this.m[L.id] ??= { n: 0, t: 0, cool: 0 }); m.cool -= dt; if (this.K[L.id]) continue; const ok = (!L.need || L.need.every((k) => this.K[k])) && (!G.inCombat || L.fight) && L.when(c, a); m.t = ok ? m.t + dt : 0; if (ok && !this.cur && m.t >= L.wait && m.cool <= 0 && m.n < L.max && this.q <= 0 && !busy && !ring) this.show(L, m); } }
  // ---- button picture on the ring of a coming blow, glowing slot, line on the death screen
  ring(e) { const K = this.K; if (!this.on || !K.light || !e.mv || this.a.cues > 20) return null; if (LEAP.test(e.mv.clip) && !K.roll) return 'roll'; if (!K.guard) return 'guard'; return !K.parry && e.hitIn < G_parry(this.G, e) ? 'guard' : null; }
  slot() { const P = this.G.player, S = this.G.save, K = this.K; if (!this.on || !P) return ''; return !K.flask && S.flasks && P.hp < P.maxHP * .5 ? 'flask' : K.sp && !K.flaskfp && S.fpflasks && P.fp < 14 ? 'flaskfp' : ''; }
  dying() { const K = this.K, S = this.G.save; if (!this.on) return ''; if (!K.guard) return '번쩍이는 칼 앞에서는 방패를 든다 {guard}'; if (!K.roll && LEAP.test(this.last)) return '뛰어드는 적은 옆으로 굴러 피한다 {roll}'; if (!K.flask && S.flasks) return '성배는 아직 비지 않았다 {flask}'; if (!K.parry) return '무기가 번쩍이는 그 순간에 방패를 들어 올린다 {guard}'; return ''; }
}
export const G_parry = (G, e) => Math.max(G.dif.parry, Math.min(.42, G.dif.parry * (e?.rd?.parry ?? 1))); // never earlier than the flash (CUE)
export const IDS = ['move', 'look', 'use', 'light', 'chain', 'heavy', 'dash', 'guard', 'parry', 'crit', 'roll', 'back', 'lock', 'swap', 'crouch', 'walk', 'stab', 'flask', 'flaskfp', 'sp', 'sprint', 'rest', 'level', 'equip', 'map', 'drop', 'smith'];
```
