# 잿불 수도원 (Emberfall Abbey)

언리얼 엔진 5.9로 만든 다크 판타지 액션 RPG. 본편과 추가 스테이지 넷(가라앉은 종루, 불의 요람, 해무리호, 걷는 수도원)이 들어 있습니다.

지금 기준이 되는 판은 `unreal/`의 언리얼판입니다. 처음에 만든 브라우저(WebGPU)판은 태그 [`browser-final`](https://github.com/ring-experimental/emberfall-abbey/tree/browser-final)로 보관하며, 설명은 [docs/BROWSER.md](docs/BROWSER.md)에 있습니다.

## 저장소에 있는 것과 없는 것

- **있는 것**: C++ 소스, 에셋과 재질을 만드는 도구(`unreal/tools`), 설정, 게임 데이터(JSON), 지도 그림, 글꼴
- **없는 것**: 언리얼 에셋(`.uasset`, `.umap`)과 배포용 빌드. Fab에서 받은 에셋은 다시 나눠 줄 수 없어서 넣지 않았습니다

그래서 **저장소만 내려받아서는 게임을 실행하거나 빌드할 수 없습니다.** 코드는 컴파일되지만, `unreal/Emberfall/Content`의 에셋이 따로 있어야 합니다.

`src/`, `tools/`, `docs/`는 브라우저판의 것이지만 지우지 않습니다. 언리얼판의 도구가 스테이지 배치와 모양을 `src/`에서 읽습니다.

## 빌드 (에셋을 갖춘 컴퓨터에서)

Windows, 언리얼 엔진 5.9, Visual Studio 2022, Git Bash가 필요합니다. 도구에는 엔진 위치가 `D:/Epic Games/UE_5.9`로 적혀 있습니다.

| 명령 | 하는 일 |
|---|---|
| `sh unreal/tools/build.sh` | C++ 컴파일 |
| `sh unreal/tools/run.sh -EmPlay` | 창 없이 실행하고 기록과 사진을 남김 (시험용) |
| `sh unreal/tools/package.sh Shipping` | 배포용 빌드. `unreal/Dist/Shipping/Windows`에 만들어집니다 |
| `sh unreal/tools/package_android.sh Shipping` | 안드로이드 APK(터치와 게임패드). 엔진의 Android 구성 요소와 NDK 27.2.12479018이 필요합니다. `unreal/Dist/Android_Shipping`에 만들어집니다 |

배포용 빌드는 `Windows` 폴더를 통째로 옮겨야 하며, `Emberfall.exe`로 시작합니다. DirectX 12를 쓰는 그래픽카드가 필요합니다.

## 설정

`설정`은 화면, 그래픽, 소리, 조작, 게임으로 나뉩니다.

- **화면**: 창 방식, 해상도, 수직 동기화, 프레임 제한, 밝기, 시야각, 움직임 흐림, 필름 입자
- **그래픽**: 전체 화질(하, 중, 상), 업스케일링, 레이트레이싱, 텍스처·그림자·간접 조명·반사·효과·풀의 개별 화질

프레임 생성은 없습니다.

## 조작

패드를 쓰면 안내가 Xbox 또는 PlayStation 버튼 그림으로 바뀝니다. 아래는 Xbox 기준입니다.

| 키보드 / 마우스 | 게임패드 | 동작 |
|---|---|---|
| WASD · 마우스 | 왼쪽 · 오른쪽 스틱 | 이동 · 시점 |
| 왼쪽 클릭 / F | RB / RT | 약공격(암살, 처형) / 강공격 |
| 오른쪽 클릭 | LB · LT | 방패, 튕겨 내기 |
| Space | B | 구르기, 뒤로 물러서기 |
| Shift | B 길게 | 질주 |
| C | 왼쪽 스틱 누르기 | 웅크리기 |
| Alt | 왼쪽 스틱을 조금만 | 천천히 걷기 |
| Q | 오른쪽 스틱 누르기 | 조준 고정 |
| E | A | 살피기, 쉬기 |
| R / T | X / Y | 재의 성배 / 푸른 성배 |
| 1 2 3 | 십자 왼쪽 / 위 / 오른쪽 | 기적 |
| X | 십자 아래 | 무기 바꾸기 |
| M | View | 지도 |
| Esc · Tab | Menu | 멈추기 |

## 크레딧

언리얼판에 쓴 에셋과 라이선스는 게임 안의 크레딧과 [credits.json](unreal/Emberfall/Content/Emberfall/Data/credits.json)에, 브라우저판의 것은 [CREDITS.md](CREDITS.md)에 있습니다.
