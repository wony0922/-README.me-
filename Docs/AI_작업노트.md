# AI 작업노트 — Ore Deal (TeamProject)

> 새 대화에서 Claude에게: "Docs/AI_작업노트.md 읽고 이어서 하자" 라고 하면 됩니다.
> 마지막 갱신: 2026-11-29 (14장 검수, 15장 채팅·술병·AI 안경·3슬롯 마차)

---

## 1. 지금 상태 한눈에
- 2~4인 LAN 멀티 보드/카드게임(Listen Server). 메인메뉴 → 방 만들기/참가 → `Lvl_Table`(살롱 맵)에서 플레이.
- 턴은 4단계: **1/4 매립 → 2/4 경매 거래 → 3/4 가져온 자원 배치 → 4/4 보급(드로우)**. 경매 거래는 C++(`OreDealAuctionBroker`)로 구현됨.
- 상점(F 키, C++): 판매 탭(마차 통째로 판매)·구매 탭(나무 구매) 동작 확인.
- 살롱 바깥에 서부 마을(앞길 건물·도로, 살롱 뒤 광산·뒷마당·텐트촌·묘지, 먼 메사)이 있음. 두 레벨(`Lvl_Table`, `Lvl_MainMenu`) 모두 같은 배치, 저사양용으로 구역별 5개 메시로 합쳐 둠.
- 게임 실행 시 메인메뉴 전에 6.5초 인트로(시네마틱 카메라가 마을 상공에서 휘어 내려와 살롱 정면, 해가 지며 노을). 끝나면 메뉴 버튼 표시.
- UI 전체가 크림색 픽셀아트(Everyday Life Dialogue UI) + Mona 픽셀 폰트로 통일됨(메인메뉴, HUD, 대화창, 경매 안내, 상점, 결과 화면).
- 버그 수정 담당 구분: 팀원 C++ 규칙 코드의 버그(자원 5종/8종 불일치, 덱 소진 시 2단계 정지, 1장 판매 조건 등)는 **팀원 담당**, 손대지 않음.

## 2. 용어 (2026-11-14 사용자 정의, 설명할 때 이 이름만 사용)
| 용어 | 뜻 | 코드상 저장 위치 |
|---|---|---|
| **손패** | 플레이어가 들고 있는 카드 | 폰 `BP_SeatedPlayer.HandCards` |
| **가져온 카드** | 거래 단계에서 가져와 마차에 반드시 배치해야 하는 카드(가져온 순서대로) | `AOreDealAuctionBroker` 좌석의 `PendingCards` |
| **덱 위 카드** | 덱 위에 펼쳐진 카드 전부(처음 펼친 2장 중 안 가져간 카드 + 턴 플레이어가 손패에서 올린 카드) | `BP_CardDeck.RevealedCards` 배열 하나(빈 칸 -1 무시) |
| **거래 카드** | 덱 위 카드 중 턴 플레이어가 이번에 거래하려고 고른 카드(강조 표시) | `AOreDealAuctionBroker.LotIndices` |
| **제안 카드** | 다른 플레이어가 거래 단계에서 손패에서 골라 낸 카드 | 좌석의 `OfferCards` / `OfferHandIndices` |
| **마차 1 카드 / 마차 2 카드** | 마차에 배치된 카드. 플레이어 기준 왼쪽 = 마차 1 | `BP_CardBoard.WagonTypes/WagonCounts` 인덱스 0 / 1 |

## 3. 환경
- UE **5.8**, 블루프린트 + C++ 모듈 `Source/TeamProject`(팀원 작성 + 내가 추가한 파일). Visual Studio 빌드 필요.
- 작업 폴더: **`C:\Project\-README.me-`** (TeamProject.uproject). 예전 경로 `C:\프로젝트\게임가상현실\...`는 더 이상 안 씀.
- Blender 원본: `GameVR.blend`, 내보내기 폴더 `...\Export\` (캐릭터·손·살롱).
- 기준 규칙 문서: 루트 `README.md`(Ore Deal 규칙). 기존 Furnace/연료 명칭은 Wagon/보급품으로 읽는다.
- 언리얼 MCP 자동 시작: 에디터 설정 `ModelContextProtocolSettings.bAutoStartServer = true`.

## 4. 빌드 방법과 주의
- **cpp만 바뀜** → 에디터 Cmd에 `LiveCoding.Compile`(약 40초). 성공/실패는 출력 로그 `LogLiveCoding`.
  - 실패해도 오류 문장은 Live Coding 콘솔 창에만 나옴 → 아래 전체 빌드로 로그를 받아 확인.
  - 익명 네임스페이스의 상수 배열 같은 변경은 Live Coding으로 반영 안 된 적 있음(11/15 `OreDealPreGameComponent`) → 전체 빌드.
- **헤더 변경 / 확실히 반영해야 할 때** → 에디터 종료 후 전체 빌드:
  `"C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" TeamProjectEditor Win64 Development -Project="C:\Project\-README.me-\TeamProject.uproject" -WaitMutex` (약 10~80초) → 에디터 재실행.
  - Blender MCP의 Python `subprocess`로 실행 가능. 로그는 `Saved/Logs/DialogueUIBuild.log` 등에 저장해서 확인.
  - 에디터 종료/재실행도 Blender Python에서: 엔진 `Engine/Plugins/Experimental/PythonScriptPlugin/Content/Python/remote_execution.py` import → 미저장 확인(`EditorLoadingAndSavingUtils.get_dirty_*_packages()`) → `unreal.SystemLibrary.quit_editor()` → 빌드 → `UnrealEditor.exe TeamProject.uproject`. 재실행 후 언리얼 MCP는 자동으로 다시 붙음.
- **unity 빌드 이름 충돌 주의**: cpp를 고치면 Adaptive Build가 그 파일을 unity 묶음에서 빼면서 다른 파일끼리 새로 묶임 → 익명 네임스페이스에 **같은 이름**이 있으면 C2374/C2084로 깨짐.
  - 그래서 `OreDealTablePlayerController.cpp`의 `ResourceNames` → `ControllerResourceNames`로 변경함.
  - 새 헬퍼 함수/상수는 파일마다 다른 이름으로(예: `InteractionPixelFont` / `AuctionPixelFont` / `StorePixelFont`, `MakeDuiBrush` / `MakeAuctionDuiBrush`).
- **파일 올리기 주의(device_commit_files)**: 같은 stagedPath로 다시 올리면 이전 내용이 들어갈 수 있음 → 수정본은 새 파일 이름으로 올리고 디스크 md5로 확인.

## 5. 작업 주의사항 (시행착오)
- **PIE 실행 중 블루프린트 컴파일 금지** → 에디터 크래시로 미저장 작업 손실된 적 있음. 툴 작업 전 `IsPIERunning` 확인. 순서: PIE 정지 → 컴파일 → 저장 → PIE.
- **Git LFS `lockable`** 때문에 .uasset/.umap이 읽기 전용 → 저장 실패, 지운 액터가 레벨 재로드 시 부활. 해결: `attrib -r "C:\Project\-README.me-\Content\*" /s` (폴더 속성창의 "읽기 전용" 체크가 다시 보이는 건 정상).
- 레벨에 **이미 배치된 액터는 BP 템플릿 컴포넌트 변경이 반영 안 됨** → 액터 제거 후 같은 트랜스폼/라벨/SeatIndex/폴더로 재배치.
- **RPC(서버/클라 실행) 설정·커스텀 이벤트 파라미터 타입은 툴로 불가** → 에디터 UI(디테일 패널 "리플리케이트")로만. 사용자가 직접 클릭하는 게 가장 저렴.
- 툴 `set_actor_transform`에 location만 넘기면 **회전이 0으로 리셋** → 항상 location/rotation/scale 전부 넘길 것.
- 리플리케이트된 Rotator는 0~360으로 올 수 있음 → `Delta(Rotator)`로 정규화 후 사용.
- 리슨 서버 호스트는 서버 RPC가 **즉시 실행**됨 → 응답 대기 플래그는 RPC **호출 전**에 세팅.
- 툴 `import_file`은 기존 메시 에셋을 덮어쓰지 못함 → 새 이름으로 임포트 후 참조 교체. 슬롯 머티리얼은 import 후 set_material.
- bpy: `mesh.materials.clear()`는 폴리곤 material_index를 0으로 리셋함.
- 컴포넌트 스케일을 툴로 바꾸면 컨스트럭션 재실행으로 되돌아갈 수 있음 → 액터 스케일로 처리.

## 6. 테스트(PIE) 방법
- 에디터 PIE 설정: 넷 모드 **Standalone**, 플레이어 2(또는 3). 어느 레벨에서 Play해도 메인메뉴부터 시작.
- **가장 확실한 방법 — 원격 Python으로 세션 묶기**(Blender MCP Python → `remote_execution`):
  `unreal.EditorLevelLibrary.get_pie_worlds(False)` → 0번 월드에 콘솔 `open /Game/MaterialTraders/Maps/Lvl_Table?listen`, 나머지에 `open 127.0.0.1:7777` → 서버 월드(게임모드 있는 쪽)에 `ke * StartGame`.
  - 골드는 PlayerState `AddGold` 호출, 마차 카드는 보드 `AddCard(종류, 마차, PS)` 호출로 채움(BP 변수는 `set_editor_property` 불가).
  - 위젯 상태 확인: `unreal.ObjectIterator(unreal.Widget)`로 경로에 `GameInstance` 들어간 위젯을 찾아 `get_visibility()` 등 확인.
- 메뉴 버튼으로 하는 방법: 작은 PIE 창의 "방 만들기"(SlateInspector `Click`이 먹힘) → 에디터 Cmd에 `open 127.0.0.1:7777`(Cmd 명령은 뷰포트 쪽 월드에 실행됨). `open ?listen`으로 연 방은 방 목록에 안 뜸(IP 접속은 됨).
- 키 입력: SlateInspector `Click`(조준점 "•" 텍스트 ref) 후 `PressKey`. 키가 안 먹히면 원격 Python으로 대체.
- 콘솔 팁: `ke * 함수명`(서버 월드 실행), `getall 클래스 프로퍼티`(예: `getall OreDealAuctionBroker Stage`, `Seats`), `slomo 0.15`, `ke * ServerStartDraw`(손패 채우기).
- PIE 창끼리 액터 이름이 다를 수 있음(서버 C_0 ≠ 클라 C_0). HandCount 등으로 대응 확인.
- 멀티 창에서는 마우스 캡처한 창이 키를 가져감(Shift+F1로 풀기).

## 7. MCP(언리얼) 툴 사용 팁 — 한글 에디터
- write_graph_dsl은 실행(exec) 핀을 인식 못함 → 노드는 `create_node`, 연결은 `connect_pins`로 직접.
- 노드 type_id 예시: `유틸리티|연산자|추가/빼기/곱하기/같음(==)/작음(<)/크거나같음(>=)`, `수학|부울|ANDBoolean`, `Variables|디폴트|GetX/SetX`(bool은 b 접두사 빠짐), `함수호출|FuncName`, `Class|BPPSTable|AddGold`, `Utilities|FlowControl|Branch`(ForEach 입력핀 'Exec', ForLoop 'execute'), `폰|GetControlRotation`(declaring_class=/Script/Engine.Pawn), `수학|로테이터|Delta(Rotator)`, `위젯|SetText(Text)`, `유저인터페이스|위젯생성`, `사용자인터페이스|뷰포트|AddtoViewport`.
- UMG 위젯 수정: `UMGToolSet`(GetWidgetDescription → WrapWidgets/RenameWidget …) + `ObjectTools.get/set_properties`(브러시·폰트는 get으로 받은 JSON을 고쳐서 set) → `CompileWidgetBlueprint` → `save_assets`. 여러 단계는 `ProgrammaticToolset.execute_tool_script`로 한 번에.
- 텍스처 가져오기: `TextureTools.import_file`. 폰트(.ttf) 가져오기·Font 에셋 구성은 원격 Python(`AssetImportTask`, `CompositeFont.import_text`).
- 엔진 헤더 확인이 필요하면 Blender Python으로 `C:\Program Files\Epic Games\UE_5.8\Engine\Source\...` 를 읽으면 됨.

## 8. 게임 흐름 / 조작 (현재)
### 8-1. 시작 흐름
- 메인메뉴(`Lvl_MainMenu`) → 방 만들기 / 방 참가(LAN 방 목록) → `Lvl_Table`.
- 대기 중: `BP_CardDeck.bGameStarted=false`. 하단 시작 패널(방장 "▶ 게임 시작 [SPACE]", 나머지 "방장이 게임을 시작하기를 기다리는 중...", "접속 인원 n / 4 (최소 2명)").
  - 대기 중 숨김(`OreDealPreGameComponent`): 덱·마차판·상인, 자원바(ResBar), 단계 글자, 키 가이드(TurnFrame), **상점 버튼**. 왼손은 테이블 위에 쉬는 자세.
- 방장 Space → GM.StartGame(2명 이상) → 모두 카드 5장(5장 묶음 드로우 애니). 턴은 `BP_CardDeck.TurnPS`, 방장부터 PlayerArray 순.

### 8-2. 턴 4단계 (`BP_CardDeck.TurnPhaseIndex`, `OreDealTurnBridge`)
1. **1/4 매립**: 손패 맨 앞 1장 필수 배치, 이후 추가 자유. A/D 마차 · Space 배치 · E 확정.
2. **2/4 경매 거래**(아래 8-3).
3. **3/4 가져온 자원 배치**: 전원이 가져온 카드를 마차에 배치하면 자동 진행. 전원 완료 전 E → "(이름)의 자원 배치가 끝나지 않았습니다".
4. **4/4 보급**: W 또는 덱 클릭으로 3장 드로우 · E 턴 종료.
- 마차 정산: 같은 종류 놓으면 +1, 다른 종류면 기존 청산(조건·가격은 팀원 C++ 정산표).

### 8-3. 경매 거래 규칙 (사용자 확정, C++ `OreDealAuctionBroker`)
1. 덱에서 2장 펼침 → 턴 플레이어가 C로 1장/2장 골라 Space로 가져감 → **가져온 카드**(덱 순서대로), 나머지는 **덱 위 카드**. 2장 다 가져가도 2번은 반드시 거침.
2. 턴 플레이어가 손패에서 원하는 카드를 덱 위에 올림(0장 가능).
3. 턴 플레이어가 덱 위 카드 중 **거래 카드** 여러 장 선택(강조).
4. 다른 플레이어는 손패에서 **제안 카드** 선택(머리 위 표시). 아무것도 안 고르고 Space = 거래 안 함.
5. 3인 이상: 턴 플레이어가 A/D로 상대 지목(카메라 회전) 후 Space. 2인은 지목 없음.
6. 성립 시 상대는 거래 카드 전부, 턴 플레이어는 제안 카드 전부 → 둘 다 **가져온 카드**로. 아무도 제안 안 하면 거래 카드는 턴 플레이어 몫.
7. 덱 위 카드가 없어질 때까지 3~6 반복 → 3/4 배치 단계(Consume)에서만 가져온 카드 배치 가능.
- Stage: Idle → PickReveal → ActiveOffer → SelectLot → Bidding → (ChoosePartner) → Consume.
- 덱 위 카드 배치 형태(`DeckSlotLocal`): 1장 중앙, 2장 Y ±9, 3장 이상 한 줄 3장·간격 15·넘치면 위로(+14z).

### 8-4. 조작키
| 키 | 기능 |
|---|---|
| 마우스 | 시야(좌우 ±35°) |
| 마우스 가운데(누르기) | 이모트 휠: 위 가리키기 / 오른쪽 비하하기 / 아래 엄지척 (왼쪽 비어 있음) |
| 마우스 왼쪽 | 조준점 대상 상호작용(덱 → 4단계 드로우) |
| A / D | 포커스 이동(마차 1/2, 덱 위 카드, 지목할 상대) |
| C | 여러 장 선택 토글 |
| Space | 게임 시작(방장) / 결정·배치 |
| Z / X | 내 화면 카드 이동(손패 선택 창, 손패 보기) |
| Q | 내 손패 보기 열기/닫기 |
| E | 단계 진행 / 4단계 턴 종료 |
| W | 드로우(4단계) |
| F | 상점 열기/닫기 |
| Enter | 채팅 |
| F9 | 디버그 즉시 종료(나중에 제거) |

### 8-5. 상점 (F, C++)
- 게임 시작 후에만 열림, 열려 있는 동안 키보드 독점(모달), 채팅 입력 중 F 무시, 닫힐 때 구매 확인 취소.
- 탭: 판매 / 구매 / 빈 칸(미정). 4x2 칸, 하단 골드판(증감 시 초록/빨강 강조). 마우스·방향키·Space/Enter 모두 지원. 화면이 좁으면 패널 자동 축소(최대 1배).
- 판매: 마차 통째로 판매(서버 `ServerSellWagon`, 내 턴 1~3단계). 구매: 확인 상자 → `ServerBuyItem`.
- 아이템 추가: `Private/OreDealStoreCatalog.cpp`의 `GetItems()`에 한 줄 = 한 칸 `MakePlayerStateItem(고유이름, 표시이름, 골드가격, 세트 개수, PlayerState 변수이름, 아이콘 경로)`. 현재 나무 2개 = 1골드(임시). 다른 지급 방식은 `EOreDealStoreGrant` + `UOreDealStoreComponent::GrantItem`.

## 9. 코드 / 에셋 현황
### 9-1. C++ (`Source/TeamProject`)
| 파일 | 역할 |
|---|---|
| `OreDealTablePlayerController` | 입력 총괄(`InputKey`에서 상점 → 경매 순으로 우선 처리), 경매·상점 컴포넌트 생성, 지목 카메라, 브로커 스폰 |
| `OreDealAuctionBroker` | 서버 권한 경매 상태(레벨에 자동 스폰, Replicated). 덱/마차판 찾기 월드별 캐시 |
| `OreDealAuctionComponent` | PC에 붙음. 경매 서버 RPC·키 처리·HUD 갱신 |
| `OreDealAuctionHudWidget` | 경매 상단 안내, 경고, 손패 선택 창, 가져온 카드 표시 |
| `OreDealAuctionDisplay` | 덱 위 카드·제안 카드·가져온 카드를 3D 평면으로 표시(로컬 전용) |
| `OreDealStoreCatalog / Component / Widget` | 상점 아이템 목록 / F 입력·구매 RPC / 화면 |
| `OreDealInteractionWidget` | 좌상단 대화창·채팅, 상점 버튼(`StoreButton`), 판매 토스트, 조준점 |
| `OreDealHandViewWidget` | Q 손패 보기(좌하단, Z/X 이동) |
| `OreDealPreGameComponent` | 게임 시작 전 숨김 처리(액터·HUD·손 자세) |
| `OreDealTurnBridge` | 턴 단계 진행·배치 허용 판정·단계 문구(키 가이드 2줄 요약) |
| `OreDealMarketBroker`, `OreDealTradeManager` | 예전 거래창(더 이상 스폰 안 함) / 팀원 규칙 코드 |

### 9-2. 블루프린트 (`/Game/MaterialTraders/...`)
- `BP_GM_Table`(게임모드: 시작·턴·종료·재시작, Standalone이면 메인메뉴로), `BP_PS_Table`(Gold, Wood, bReadyRematch), `BP_PC_Table`(C++ 컨트롤러 상속, HUD 생성), `BP_SeatedPlayer`(폰: 머리 회전, 손패, 드로우 애니, 이모트), `BP_CardBoard`(마차 2칸·정산), `BP_CardDeck`(펼친 카드, bGameStarted, TurnPS, TurnPhaseIndex), `BP_RoundTable`, `BP_Chair`, `BP_GM_Menu`/`BP_PC_Menu`.
- UI: `WBP_MainMenu`, `WBP_RoomEntry`, `WBP_HUD`(ResBar 나무/골드, StartPanel, TurnFrame>TxtTurn 키 가이드, TxtPhase는 숨김), `WBP_Result`, `WBP_EmoteWheel`.
- 레벨 `Lvl_Table`: 원형 테이블(반경 92.2), 의자 4, 마차판 `CardBoard_0~3`(SeatIndex 0~3, 폴더 Table/Boards, ±54.816), 덱 1개(폴더 Table). 살롱 메시 6개(폴더 Saloon, 위치 (40,-60,0)), 조명 11개(Saloon/Lights). 상인 액터는 삭제됨.

### 9-3. 동작 메모
- 머리 회전: 로컬 LookRot → `ServerSetLook` → 복제. 이모트는 별도 RPC 없이 **LookRot.Roll**에 실어 보냄(가리키기 90, 비하하기 160, 엄지척 -160).
- 드로우 애니: 서버가 `DrawSeq`만 복제, 각 컴퓨터가 같은 애니 재생(StartDrawAnim/TickDrawAnim/EvalTrack). 여러 장은 `DrawTypes` 배열.
- 손·손패는 2배 크기. `CardFan`, `RightHandRoot`, `FlyCard`는 애니가 트랜스폼을 덮어쓰므로 **자식**(`LeftHand`, `CardSlots`, `RightHand`, `FlyCardScale`)만 스케일.
- 카드 텍스처 순서: Stone, Coal, Gold, Iron, Diamond (`BP_CardBoard.FloatMats`와 같음). 부유 카드 회전 (P0,Y-90,R90).

## 10. UI 스타일 가이드
- 에셋 팩: Everyday Life Pixel Dialogue UI, **Cream** 테마, 720p(2배) PNG. 원본 `SourceArt/UI/Dialogue/T_DUI_*.png`(+README, ASSET_CATALOG.csv) → `/Game/MaterialTraders/UI/Dialogue/T_DUI_*`. 팩에 LICENSE.txt가 없었음 → 사용 조건은 구매처에서 확인 필요.
  - 텍스처: MenuPanel, Notification, Modal, Tooltip, Nameplate, Button/SmallButton Idle·Hover·Pressed, ScrollThumb/Track, SliderThumb/Track. 설정: Nearest, 밉맵 없음, UI 그룹, TC_EditorIcon, NeverStream.
- 브러시 규칙: Box, `Margin = 카탈로그 inset / 원본 크기`, `ImageSize = 원본 크기 x 2`(작은 버튼·스크롤바·입력창은 x1).
  - 패널 inset 12/8/16/8 (원본 MenuPanel 288x220, Notification 224x32, Modal 320x144, Tooltip 160x32), 버튼 20/14/16/10 (Button 144x32, SmallButton 64x32), 스크롤 Thumb 12x32(4/8/4/8), Track 8x64(0/4/0/4).
- 쓰임: 큰 패널 = MenuPanel(대화창, 방 목록, 결과), 한 줄 알림 = Notification(자원바, 키 가이드, 경매 안내, 토스트), 확인/경고 = Modal(시작 패널, 경매 경고), 작은 힌트 = Tooltip(손패 선택 힌트, 채팅 입력).
- 글자색(크림 위): 진갈색 **#613D3B**, 강조 **#B56C4C**, 경고 **#A83228**. 외곽선·그림자 끔.
- 폰트: **Mona12 KR**(Monad ABXY, SIL OFL 1.1). 원본 `SourceArt/Fonts/Mona/`(라이선스 포함) → `/Game/MaterialTraders/UI/Fonts/F_Mona12KR`(Regular/Bold, FontFace 힌팅 Monochrome·로딩 Inline). 12px 격자라 크기는 **9pt 배수**(9/18/27/36/45), 27 이상 Bold.
- C++에서는 각 위젯 cpp의 `MakeLabel`/`AddText`/`MakeButton`이 폰트·브러시를 적용. 상점 창(`OreDealStoreWidget`)은 자체 그림(STORE 시안) 그대로, 폰트만 Mona.

## 11. 아트 / 모델 / 최적화
- 캐릭터(현재): `/Game/Asset/Char2/SM_Char2_{Head,Body}_{Base,Cowboy,Ranger}`. `BP_SeatedPlayer`의 `CharacterMeshes`/`HeadMeshes` = [Cowboy, Ranger, Base]. 머리 원점 = 목, 머리 위치 z39. Blender 컬렉션 `MT_Character2`. (예전 `Player1/2`의 `SM_Char_*_R`은 미사용)
- 손(현재): `SK_Hand2b_L/R` + 애니 `SK_Hand2b_*_Anim_Open/Grip/Relax/Fist/ThumbsUp/Point`. 가리키기 손가락 문제(쿼터니언 키 vs 오일러 본) · 엄지척 손날 문제(웨이트) 해결됨. (예전 `Hands/`, `Hand2/`는 미사용)
- 살롱: Blender `MT_Saloon` → `/Game/Asset/Saloon/SM_Saloon_*`. `Lvl_Table`에선 (40,-60,0), `Lvl_MainMenu`에선 (0,0,0). 기존 `Floor`는 숨김+충돌 끔.
- 입력: `IMC_Default`에서 IA_Move/IA_Jump 삭제(이동 없음).

### 11-1. 마을 레벨 (11/23)
- 원본: Blender `SourceArt/Town/Town.blend`(스크립트로 만든 로우폴리, 컬렉션 기본 = 앞길·소품, `Back` = 살롱 뒤) → FBX `SourceArt/Town/FBX/` → `/Game/Asset/Town/SM_TW_*`(머티리얼 `TW_*`, Nanite 끔). 건물 앞면 = 메시 +Y.
- 배치(`Lvl_Table` 좌표, cm): 바닥 높이 z -46. 사막 바닥 z -55(반경 1800m). 큰길 = 살롱 앞 y 1100~2300(X 방향), 옆길 x ≈ -1400(Y 방향). 살롱 쪽 건물 줄 yaw 0·앞벽 y 600, 맞은편 yaw 180·앞벽 y 2700.
  - 간판 건물: GENERAL STORE, BANK, HOTEL, SHERIFF, BARBER, BLACKSMITH, POST OFFICE, ASSAY OFFICE + 집·헛간. 소품: 말뚝(물통), 가로등(발광 머티리얼만, 실제 라이트 없음), 포장마차, 통·상자, 선인장, 멀리 메사 20개.
  - 살롱 뒤: 뒷마당(장작더미·변소 2·우물·빨랫줄·건초·말 우리·풍차·물탱크), 광산(언덕 (1200,-7000) 입구 +Y, "ORE MINE" 간판, 레일 x 1200·y -7000~-3800, 광석 수레 4·광석 더미 6(석탄/금/철/다이아 색)·하역대·광산길), 텐트촌(텐트 4·모닥불), 묘지(중심 (-3600,-4300)), 바위·마른 나무.
- `Lvl_MainMenu`에도 같은 마을이 있음(메뉴 레벨은 살롱이 (0,0)이라 (-40,+60) 옮겨 배치). **마을을 고치면 두 레벨 모두 반영해야 함.**
- **지금은 구역별로 합친 메시 5개**(폴더 `Town/Merged`): `Town_TWM_Street / Back / Ground / Mesas / Cacti`, 에셋 `/Game/Asset/Town/Merged/SM_TWM_<레벨>_<구역>`. 충돌 없음, Ground·Mesas 그림자 안 드리움.
  - 원래 개별 배치 백업: `Saved/town_layout_Lvl_Table.json`, `Saved/town_layout_Lvl_MainMenu.json`(라벨·폴더·메시·트랜스폼). 건물 하나를 옮기려면 json으로 `SM_TW_*`를 다시 깔고 → 수정 → 다시 합치기.

### 11-2. 메인메뉴 화면 / 인트로 연출 (11/23)
- `MenuCamera`(자동 활성) = (-2.5,1512,179), pitch 3 / yaw -90.35, FOV 90 → 길 한가운데서 살롱 정면.
- 시퀀스 `/Game/MaterialTraders/Cinematics/LS_MenuIntro`(30fps, 6.5초). `Lvl_MainMenu` 폴더 `Cinematics`: `IntroCineCamera`(시네 카메라, 초점 끔, 화면비 고정 끔, 초점거리 11.88 = FOV 90), `IntroSequence`(LevelSequenceActor, Auto Play).
  - 카메라: 트랜스폼 키 4개(Auto 보간) 상공 (-1304,1964,2203) → 왼쪽 위로 휘어 → MenuCamera 위치. 끝나면 카메라 컷이 풀리며 MenuCamera(같은 구도)로 이어짐.
  - 해: 메뉴 레벨 DirectionalLight 피치 -42 → -28 → -11.55. 끝 = `Lvl_Table`의 해(피치 -11.55, 요 -1.89, 6500K)와 동일.
  - 노을 하늘(메뉴 레벨만, `Lvl_Table` 하늘은 그대로): HeightFog 위치 z -46, 밀도 0.018(연출 중 0.002 → 0.018), 시작거리 35m, 인스캐터링 (1.4,0.55,0.22), 방향성 (4,1.5,0.4) 지수 5. SkyAtmosphere 스카이 휘도 계수 (1,0.88,0.75)(연출 중 흰색 → 이 값), 미 산란 0.009, 이방성 0.85.
- `BP_PC_Menu` BeginPlay: Branch(IsLocal) → **Delay 6.5** → 메뉴 위젯 생성. 시퀀스 길이를 바꾸면 Delay도 같이 바꿀 것. 게임 끝나고 메뉴로 돌아와도 연출이 다시 나옴, 건너뛰기 없음.

### 11-3. 저사양 최적화
- 1차(11/14): Lumen GI 끔, 반사 화면 공간, 일반 섀도 맵, 레이트레이싱·메시 거리 필드 끔. 캐릭터/살롱 LOD 추가, `chair1`·`bar_table` Nanite 끔. (월드 파티션이라 라이트 베이크 불가 → 조명 실시간)
- 2차(11/23, 두 레벨 모두): 마을 메시 합치기(액터 227 → 5, 섹션 679 → 46). 포인트 라이트 그림자는 `Light_Chandelier`만(벽등·Bar·TableFill 끔). 해 그림자 캐스케이드 4→3, 거리 200m→80m. 스카이라이트 실시간 캡처 끔(시작 시 1회). 볼류메트릭 구름 샘플 0.5(반사 0.25). 포스트프로세스 모션블러·렌즈플레어 0.
- 프로젝트(`DefaultEngine.ini`, 백업 `DefaultEngine.ini.bak_optimize`): 안티에일리어싱 TSR → TAA, 모션블러 기본 끔, 리플렉션 → 없음. Substrate는 켜진 채 둠(끄면 더 가볍지만 셰이더 전체 재컴파일·외형 변화 가능).
- **파이썬으로 액터 수정 시 주의**: `set_actor_location`/`set_cast_shadows`처럼 Modify를 안 부르는 함수로 바꾸면 저장이 안 됨(메뉴 카메라가 되돌아간 적 있음). `actor.modify()` 후 `set_editor_property`로 바꾸고, 레벨을 다시 열어 확인.

## 12. 남은 일 / 확인 필요
> 2026-11-23: 아래 남은 일·나중에 할 것은 **팀원이 맡기로 함**(사용자 결정). Claude는 요청이 없으면 손대지 않음.

**결정 필요**
- 1장 마차 판매 조건: 서버 코드는 "마차 2대 모두 1장"일 때만 허용, README 문구대로면 한쪽이 비고 한쪽이 1장일 때도 가능해야 함 → 팀원 규칙 코드라 그대로 둠.
- 상대 턴 문구("다른 플레이어의 턴 · 시야 회전 / 이모트(휠 클릭)만 가능")는 BP 그래프 글자 → 짧게 바꿀지.
- 메인메뉴에 게임 제목 간판 넣을지.

**실기 확인 안 한 것**
- 상점: 마우스 조작(탭·칸·버튼 클릭, 호버, 확인 상자), 게임 종료/재시작 시 상점 닫힘, 채팅 중 F 무시, 경매 중 상점 열고 닫은 뒤 경매 입력 복귀.
- 경매: 가져온 카드 배치가 덱 위 카드 소진 후에만 되는지(2인 이상), 호스트 연속 배치.
- UI: 결과 화면, 판매 토스트, 경매 경고 문구, 채팅 입력창, 방 목록 한 줄(`WBP_RoomEntry`)을 화면으로 확인.
- 클라 뷰포트에 대화창·상점 버튼이 2벌 겹쳐 생성되는 현상(`OreDealInteractionWidget` 2개) — 원인 미확인.
- 마을·연출: 실제 저사양 PC에서 프레임 측정 안 함.

**나중에**
- 나무(Wood) 획득 규칙, 세 번째 마차 구매, 덱 소진 종료, 동점 처리, 플레이어 이름 표시, F9 디버그 키 제거.
- 상점 세 번째 탭 용도(`UOreDealStoreWidget`의 `Tab == 2`).
- 덱 Y축 방향 자리에서 덱 위 카드 3장 이상일 때 비스듬히 보일 수 있음.
- 팀원용 작업노트(`Docs/팀원용_작업노트.md`, 10/16 기준) 갱신: 조작키 표(M → F, 상점), 용어 표, 깨진 표 정리. 팀원에게 컨트롤러·InteractionWidget·PreGame·TurnBridge 수정 사실 공유.
- 커밋/푸쉬는 사용자가 직접(요청 시 단계별 안내). 올릴 것:
  - 11/15분: `Content/MaterialTraders/UI/Dialogue/`, `Content/MaterialTraders/UI/Fonts/`, `SourceArt/UI/Dialogue/`, `SourceArt/Fonts/Mona/`, `SourceArt/UI/Store/`, `Content/MaterialTraders/UI/Store/`, 새 cpp/h `OreDealStore*`, 삭제된 `__ExternalActors__`(상인 8개).
  - 11/23분: `Content/Asset/Town/`(+`Merged/`), `Content/MaterialTraders/Cinematics/`, `SourceArt/Town/`, `BP_PC_Menu`, 두 레벨의 `__ExternalActors__`(마을 추가·삭제, 조명·카메라 변경), `Config/DefaultEngine.ini`, `Docs/`. (`Saved/`는 보통 Git 제외 → 배치 백업 json은 필요하면 따로 보관)

### 12-1. 픽셀 폰트 (Mona12 KR)
- 폰트: Mona (Monad ABXY, SIL OFL 1.1). `Mona12TextKR.ttf` / `-Bold.ttf` → `SourceArt/Fonts/Mona/`(라이선스 `LICENSE_mona_OFL.txt` 포함) → `/Game/MaterialTraders/UI/Fonts/FF_Mona12KR(_Bold)`(FontFace, 힌팅 Monochrome, 로딩 Inline) + Font 에셋 `F_Mona12KR`(Regular/Bold, 런타임 캐시).
- 크기 규칙: 12px 격자라 **9pt 배수**(9/18/27/36/45)로 맞춤, 27 이상은 Bold. C++ 각 파일에 `InteractionPixelFont` / `AuctionPixelFont` / `StorePixelFont`(이름이 같으면 unity 빌드 충돌하므로 파일마다 다르게)로 `MakeLabel`/`AddText`에 적용. BP는 `WBP_HUD`, `WBP_Result` 글자 12개 Font를 툴로 교체.
- 같은 이유로 경매 HUD의 브러시 함수는 `MakeAuctionDuiBrush`로 이름 변경(대화창 쪽 `MakeDuiBrush`와 겹치지 않게).
- 주의: device_commit_files는 같은 stagedPath로 다시 올리면 이전 내용이 들어갈 수 있음 → 수정본은 새 파일 이름으로 올리고 디스크 md5로 확인.
- 확인: PIE에서 대화창·설정·상점 버튼, 시작 패널, 턴 문구, 상점 창 글자 모두 Mona로 표시.

### 12-2. 메인메뉴 (같은 날)
- `WBP_MainMenu`: 버튼 5개(방 만들기/방 참가/종료/새로고침/뒤로) = Button Idle/Hover/Pressed(2배), 방 목록 패널 `RoomPanel` = MenuPanel, `RoomList` 스크롤바 = ScrollThumb/Track. 글자 전부 Mona(9pt 배수), 진갈색(상태 문구는 강조색), 외곽선 끔.
- `WBP_RoomEntry`(방 목록 한 줄): 버튼 = Button 스타일, 글자 Mona 27.
- 확인: PIE 첫 화면 버튼 3개, 방 목록 패널(빈 목록) 확인. 방이 있을 때의 목록 한 줄(`WBP_RoomEntry`)은 화면으로는 아직 못 봄.

### 12-3. HUD 겹침 정리 / 상점 버튼 대기 중 숨김 (같은 날)
- 상점 버튼: `OreDealInteractionWidget`에서 버튼 이름을 `StoreButton`으로 지정 → `OreDealPreGameComponent`의 대기 중 숨김 목록(`WaitingHiddenHudWidgets`)에 `StoreButton`, `TurnFrame` 추가, 대상 위젯에 `OreDealInteractionWidget` 클래스도 포함. 방에 들어와 게임 시작 전에는 상점 버튼·키 가이드가 안 보임.
- 단계 글자 `WBP_HUD.TxtPhase`: BP 그래프가 참조할 수 있어 위젯은 남기고 Visibility Collapsed + RenderOpacity 0으로 화면에서 제거.
- 키 가이드 `WBP_HUD.TxtTurn`: Border `TurnFrame`(Notification 프레임)으로 감싸 재화 UI 바로 아래(우상단 앵커, (-24,100))로 이동. Mona 18, 진갈색, 오른쪽 정렬, 380px에서 줄바꿈.
- 내 턴 문구(`OreDealTurnBridge::GetTurnStageLabel`)를 2줄 요약으로 줄임: "▶ 내 턴 (1/4 매립) / A/D 마차 · Space 배치 · E 확정" 등. 다른 플레이어 턴 문구("다른 플레이어의 턴 · 시야 회전 / 이모트(휠 클릭)만 가능")는 BP 그래프 안의 글자라 그대로(줄바꿈으로 2줄 표시).
- **Live Coding 주의**: 이번에 `OreDealPreGameComponent` 변경(익명 네임스페이스 배열)이 Live Coding으로는 반영되지 않았음 → 전체 빌드 후 반영 확인. 상수 배열/새 이름 같은 변경은 전체 빌드로.
- 확인: PIE 대기 중 상점 버튼·TurnFrame Collapsed, 시작 후 표시. 내 턴/상대 턴 화면 모두 대화창과 겹침 없음.

## 13. C++ 역할 및 Blueprint 전환 현황

파일별 역할, 대응 Blueprint, 전환 상태는 별도 문서 [C++_Blueprint_역할과_전환_현황.md](./C++_Blueprint_역할과_전환_현황.md)에서 관리한다. 이 작업노트의 앞부분은 구현·실험별 상세 이력이다.

## 14. 2026-11-29 거래단계·상점·귀한 자원·엔딩 검수 및 수정

### 14-0. 작업 방법 (다음 AI 참고)
- 언리얼 MCP(`http://127.0.0.1:8000/mcp`)는 세션에 툴이 자동 등록되지 않아 JSON-RPC(`call_tool`)로 직접 호출했다. 에디터 Python은 원격 실행(UDP, `remote_execution.py`)으로 사용.
- **Python/에디터 스크립트에서 Server RPC를 호출하면 `GAllowActorScriptExecutionInEditor` 때문에 클라에서 로컬 실행된다**(서버로 안 감). 게임 버그로 오인하지 말 것.
- 개발용 콘솔 명령(Shipping 제외, `OreDealTablePlayerController.cpp` 끝): `OreDeal.TestInput <키...>`(로컬 컨트롤러 InputKey로 키/마우스 입력), `OreDeal.TestClickButton <버튼 글자>`(실제 Slate 히트 테스트로 버튼 클릭), `OreDeal.TestEndGame`(즉시 게임 종료·엔딩). 다음 틱에 실행되어 RPC가 정상 전송된다.
- PIE 2인 검증: 리슨 서버 + 클라 1, "한 프로세스에서 실행"을 켜야 Python으로 두 월드를 조회할 수 있다(검증 후 원래 설정으로 되돌림).

### 14-1. 확인·수정 내용 (PIE 2인에서 직접 확인)
1. **술병**: 구매·지급 코드는 연결돼 있었으나 병이 물리 시뮬레이션으로 생성되고 테이블에 물리 충돌이 없어 **바닥 아래로 떨어져 사라졌다**. 스폰 위치도 마차판에서 88cm 옆이라 테이블 밖이었다. → 마차 슬롯 왼쪽(왼손 바깥쪽) 테이블 위에 3개를 세워 두고(정지 상태), 던질 때만 물리 시작, 3초 후 정리. 병 크기 축소(약 9×17cm). 들고 있는 병은 화면 오른쪽 아래(이전엔 테이블 아래 z=55). 거래단계에서도 Space(던지기)/우클릭(마시기)이 먼저 처리되게 입력 순서 변경. 던진 병은 던진 사람과 부딪히지 않고, 다른 캐릭터에 맞으면 깨진다. 확인: 구매→3개 생성, 클릭 집기, 우클릭 마시기(소모), Space 던지기.
2. **조작 안내**: 상대 화면은 WBP_HUD가 고정 문구("다른 플레이어의 턴…")를 띄우고 그 아래 C++ TurnInfo·PendingText가 같은 y=230에 겹쳐 있었다. → WBP_HUD `RefreshHUD`의 SelectText B 핀도 `GetTurnStageLabel`에 연결(저장됨), C++ TurnInfo 패널은 숨김, 안내는 `UOreDealAuctionComponent::BuildControlGuide()`가 모드 제목(【 중앙 카드 선택 모드 】/【 마차 슬롯 선택 모드 】/【 요청 1/2 · 받을 카드 】 등) + 한 줄에 키 하나로 만든다. 배치 안내(PendingText)는 우하단 카드 바로 위로 이동.
3. **느낌표**: 이미 구현돼 있었음(요청 완료 시 머리 위 노란 "!"). 크기 160→70cm, 머리와 겹치지 않게 위치 조정. 확인됨.
4. **거래 요청 UI**: 캐릭터 클릭(조준점 라인 트레이스→`HandlePlayerClick`)→모달→양쪽 '거래한다'→교환 성사, '취소한다'→요청 해제 모두 실제 입력 경로로 확인. 모달 HUD의 Z순서(30500)가 상호작용(32000)·인벤토리(33000, 전체화면 Visible) 위젯 아래라 클릭이 가려질 수 있어 33500으로 올림. 카드 그림이 32px로 작게 나오던 것 수정(96×134, 장수 x N), 라벨을 "요청자가 가져갈 중앙 카드 / 요청자가 주는 대가 카드"로 변경.
5. **가방 탭**: "아직 사용한 카드 없음" 등 '없음' 문구 제거, 보유 아이템만 한 줄씩 22pt로. STORE 간판 아래에 겹쳐 보이던 "플레이어 진행 현황" 제목 제거.
6. **마차 슬롯 증가**: 구매·배열 3칸 확장(BP 이벤트+C++)은 동작했지만 판 그림에 마차가 2대뿐이고 3번 슬롯(WagonPivot2)이 두 슬롯 사이(y=0)에 있으며 빈 슬롯은 안 보여 변화가 없어 보였다. → 슬롯이 3칸인 판에 마차 1대 패널(`T_Board_SingleWagon`/`MI_Board_Image_SingleWagon`, 원본 판 이미지 오른쪽 마차를 잘라 만듦, `SourceArt/UI/Board/`)을 오른쪽에 붙이고 3번 슬롯을 그 위로 이동(`EnsureThirdWagonPanel`, 모든 클라에서 실행). 상점 판매 탭에도 마차 3 표시 확인.
7. **귀한 자원**: BP `ServerStartDraw`와 `BP_CardDeck.RevealTwo`가 `RandomIntegerInRange(0,4)`로 카드 종류를 정해 **금·다이아몬드·아다만티움이 손패/중앙에 나올 수 없었고** 덱도 쓰지 않았다. 손패·마차 머티리얼 배열은 예전 5종 순서(돌·석탄·금·철·다이아)라 구리=금 그림, 은=다이아 그림으로 보였다. 브로커는 `DA_CardInfo` 없이 스폰돼 하드코딩 값을 썼다. → 서버에서 새 드로우의 DrawTypes를 덱(`DrawCard`)으로 교체, 공개 2장도 덱에서 뽑기, 8종 머티리얼 강제 갱신(덱 FloatMats 포함), 브로커에 `DA_CardInfo` 연결. 확인: 첫 손패에 금·아다만티움, 중앙에 다이아·아다만티움, 다이아 거래 후 마차에 심기·표시.
8. **엔딩**: 레벨 카메라/조명을 오브젝트 이름으로 찾아 항상 실패(이름은 `CineCameraActor_UAID_…`, "Winner_Camera"는 라벨) → 태그 우선·라벨 대체로 찾게 하고 레벨 액터에 태그 추가(Winner_Camera, CineCameraActor2~4, Winner_Spotlight). 플레이어를 Winner_Camera 시선 중앙의 바 뒤에 정렬, 스포트라이트를 Movable로 바꾸고 볼류메트릭 산란으로 빛줄기 표시, 10초 배회 후 승자 머리 위 정지 + "○○ 승리! / Space : 결과 보기", 이후 CineCameraActor2~4로 번갈아 승자 강조(호출되지 않던 카메라 전환 연결), 엔딩 중 HUD 숨김. Space → 결과창(순위). **'한 판 더'가 로컬 OpenLevel이라 클라가 끊겨 메인메뉴로 가던 버그** → BP `ServerReadyRematch` 사용(전원 준비 시 servertravel). 확인: 양쪽 준비 후 servertravel·재접속.

### 14-2. 남은 것 / 주의
- 같은 날 에디터를 닫고 전체 빌드 성공(Development Editor, 오류 0). 재시작 후 빌드본으로 2인 PIE 재검증: 덱 드로우(귀한 자원), 키 입력 거래 요청→느낌표→캐릭터 클릭→양쪽 거래한다→교환, 받은 카드 심기 후 거래단계 종료(4/4로 진행), 술병 구매·집기·마시기·던지기, 마차 3칸, 가방 탭, 엔딩 전체, 한 판 더(servertravel), 메인 메뉴로(클라만 이동) 확인.
- 빌드본 첫 검증 때 한 번, 양쪽 결과창에서 '한 판 더'를 누르기 직전에 두 창이 모두 메인메뉴로 이동한 적이 있다(로그상 테스트 클릭 명령이 실행되기 전 `Browse /Game/.../Lvl_MainMenu`). 같은 순서로 두 번 더 해 봤지만 재현되지 않았다. 원인 미확인 — 실제 플레이에서 다시 보이면 로그의 `Browse` 직전 입력을 확인할 것.
- 메인 메뉴 버튼(`ReturnToMainMenu`)은 코드만 확인, 이번 세션에 클릭 검증은 안 함. 2인 PIE에서 키보드 입력은 개발용 명령으로 확인(실제 키보드/마우스 수동 확인 권장).
- 던진 병은 테이블에 물리 충돌이 없어 테이블을 통과할 수 있다(3초 후 제거).
- `WBP_HUD.TxtTurn` 줄바꿈 폭(380)이 좁아 긴 플레이어 이름은 2줄이 된다.

## 15. 2026-11-29 (2차) 채팅·술병·AI 안경·조작 안내·3슬롯 마차

### 15-1. 바뀐 것 (빌드본 2인 PIE에서 확인)
- **채팅창**: 상점 구매/아이템 사용 줄(`상점:` 또는 `사용(구매)`)은 빨간색. 접힌 채팅창은 항상 최신 줄에 고정(`UOreDealInteractionWidget::NativeTick`), 펼친 상태에선 맨 아래에 있을 때만 따라감. 클라에 채팅 위젯이 **2개 중복 생성**되던 것(같은 컨트롤러, 둘 다 화면에 있음)을 `FindOrCreateInteractionWidget`로 재사용하게 수정.
- **술병 모양**: 상점 아이콘처럼 생긴 회전체 메시 `/Game/MaterialTraders/Props/SM_Bottle`(17cm, 원점 중앙, 재질 `M_Bottle_Glass/Label/Cork`, 박스 충돌). 원본 생성 스크립트 `SourceArt/Props/make_bottle_obj.py` → `SM_Bottle.obj`.
- **AI 안경**: 상대 패를 채팅으로 알려 주던 효과 제거. 구매 후 **Tab**으로 `UOreDealDeckInfoWidget`(새 파일) 패널을 열고 닫는다: 덱에 남은 카드 / 버려지거나 판매된 카드를 8종 카드 그림 + 장수로, 덱 소진 횟수까지. 데이터는 `AOreDealAuctionBroker`의 복제 배열 `DeckCountsByType`/`DiscardCountsByType`(서버 0.25초마다 갱신). 상점 버튼 아래 "Tab : AI 안경 (카드 현황)" 표시(보유 시). 상점 가방 탭의 "상대 누적 배치" 표시는 옛 효과라 끔.
- 거래단계 턴 플레이어의 "요청 목록" 키가 Tab → **R**로 바뀜(Tab은 AI 안경).
- **우상단 안내**: `WBP_HUD.TxtTurn` 자동 줄바꿈 끔(줄은 코드에서 직접 나눔), 긴 이름은 12자에서 "…". 4/4 단계에 【 카드 보충 】, 상대 턴에 【 관전 】 제목 추가.
- **3슬롯 마차**: 원인은 레벨에 배치된 마차판 4개의 3번 슬롯 부품(WagonPivot2/Card2/Glow2/Text2)이 인스턴스 값(위치·회전·크기 0/1)으로 덮여 있어 카드·글로우가 판 속에 묻힌 것. 판 4개를 같은 트랜스폼·라벨·SeatIndex·폴더로 **재배치**(저장됨, 액터 이름 UAID는 바뀜). 3칸이 되면 마차 1대 패널을 붙이고 판 전체를 가운데로 옮겨 **2번 슬롯이 정중앙**, 각 슬롯은 그림 속 마차 위에. 또 마우스를 움직이면 조준점 선택이 A/D 슬롯 포커스를 "없음"으로 덮어써 글로우가 꺼지고 심기가 1번 슬롯으로 가던 버그 수정(`ApplyPointerFocus`).
- 확인: 3번 슬롯 선택(D D) 시 Glow2 표시·펄스, Space로 3번 슬롯에 심기·카드 표시, Tab 패널(호스트/클라), 실제 상점 입력으로 구매 시 양쪽 채팅 빨간 줄·최신 표시.

- **혼돈 카드 연출**: 구매(셔플 성공) 시 서버가 모든 컨트롤러에 `ClientShowItemSplash("ChaosCard")` → 각 화면 중앙에 `T_Icon_Chaos`를 560px로 0.18초 팝업, 1초 유지 후 0.6초 동안 흐려지며 사라짐(`UOreDealInteractionWidget::ShowItemSplash`). 구매자의 상점 창은 자동으로 닫혀 연출이 가려지지 않음. 클라가 실제 상점 입력으로 구매해 양쪽 화면에서 확인.

- **거래 요청 창 재디자인**: AI 안경 패널과 같은 스타일(크림 MenuPanel, 그림자 없는 Mona 글씨, 104x146 카드 그림 + 아래 장수, 대화 UI 버튼). 제목만 "○○의 거래 요청"(요청자 본인은 "내 거래 요청 · 최종 확인"), 카드 이름 나열 줄 제거, 대가 0장이면 "없음". 키 안내 "C : 거래한다 · Space : 취소한다".
- **[AI 안경 (Tab)] 버튼**: 상점 (F) 버튼과 같은 모양으로 그 아래에 표시(보유 시). 기능은 Tab과 같음(`ToggleDeckInfo`). 단, 상점 버튼과 마찬가지로 게임 중(커서 숨김)에는 마우스 클릭이 뷰포트로 가므로 키로 사용.

### 15-2. 주의
- Python에서 상점 구매 등 서버 함수를 직접 부르면 클라 RPC(채팅 등)가 전송되지 않는다(14-0 참고). 채팅 확인은 실제 입력 경로(`OreDeal.TestInput`)로.

## 16. 2026-11-29 final_Merge 전체 점검 (2인 PIE, 빌드본)

- 확인: 상점 3탭, 아이템 8종 실제 상점 입력 구매(AI 안경 Tab·나무·마차 슬롯·도끼·술병·혼돈·은근슬쩍·수리하기), 거래단계(요청→느낌표→캐릭터 클릭→양쪽 거래한다→교환→심기→종료), 보급 드로우·턴 넘기기, 엔딩→결과창→한 판 더(servertravel).
- **혼돈 카드 수정**: 모든 패·중앙·덱·버린 카드를 덱까지 전부 손패로 나눠 1인 50장 이상 + 빈 칸(-1) 카드가 생기고 중앙 카드가 사라지던 문제. 이제 섞은 뒤 각자 원래 손패 장수, 중앙도 원래 장수만큼 다시 나누고 나머지는 덱으로. 진행 중이던 거래 요청은 초기화.
- **은근슬쩍 고장 표시**: 고장난 슬롯 위에 빨간 "X / BROKEN" (판매 불가 상태가 판에 안 보였음). 보드 TextRender를 매 틱 지우는 `CleanUpBoardWagonTexts`에서 이 표시만 제외.
- **상점 글자**: 대상 선택 문구를 3줄로(상자 넘침), 알림을 골드 상자 위 가운데로(겹침), 긴 이름 12자 축약(가방 탭·대상 선택).
- 테스트 주의: PIE 창이 에디터 메인 창에 가려지면 `OreDeal.TestClickButton` 클릭이 에디터 뷰포트로 간다(진단 로그 "under cursor"). SlateInspector `Windows select`로 해당 PIE 창을 앞으로 가져온 뒤 클릭. 14-2의 "원인 미확인 메인메뉴 이동"도 이런 창 겹침으로 클릭이 다른 창 버튼에 들어갔을 가능성이 높음.

## 17. 2026-11-30 테이블 위치 이동 · 방 만들기 시네마틱

- **Lvl_Table 테이블을 샹들리에 아래로**: 살롱·샹들리에는 (40,-60)인데 테이블 세트가 (0,0)이라 어긋나 있었음. RoundTable·CardDeck·Table_Bell(2)·Light_TableFill·SM_Shop_Building·BP_TradeManager와 Table/ 폴더(의자·Seat·마차판) 전부 (+40,-60) 이동·저장. 바·Winner_Camera·엔딩 카메라는 그대로.
- **방 만들기 시네마틱(Lvl_MainMenu)**: `LS_HostEnter`(30fps, 2초) — 메뉴 끝 시점(-2.5,1511.9,179 / 피치3, 요-90.35)에서 문 앞(y 640)까지 1.4초에 돌진, 1.07~1.5초 스윙도어가 안쪽으로 열림, 1.2~1.67초 흰색 페이드, 2초 끝. 레벨 액터: `HostEnterCamera`, `SaloonDoor_L/R`(새 문짝 메시 `SM_SaloonDoorLeaf`, 생성 스크립트 `SourceArt/Props/make_saloon_door_obj.py`), `HostEnterSequence`(태그 HostEnterSequence, 자동재생 끔) — 폴더 Cinematics/HostEnter.
- 원래 문짝은 `SM_Saloon_Exterior_v2`에 붙어 있음. 이 메시의 재질 슬롯 4·5·6(WoodDark/WoodMid/Brass)은 문짝 전용이라, 메인메뉴의 Saloon_Exterior 액터에서만 그 슬롯을 `M_Invisible`로 덮고 새 문짝을 같은 자리에 둠(Lvl_Table 쪽 외벽은 그대로).
- 연결: `UOreDealMenuFlow::PlayHostEnterThenOpenLevel`(새 C++ 파일, LevelSequence/MovieScene 모듈 추가) — 메뉴 위젯 제거 → 시퀀스 재생 → 끝나면 OpenLevel(Lvl_Table, listen). WBP_MainMenu의 CreateSession 성공 → 이 함수로 교체(시퀀스 액터가 없으면 바로 OpenLevel). Lvl_Table 도착 시 `AOreDealTablePlayerController::BeginPlay`에서 흰색→화면 0.9초 페이드인.
- 확인: 단독 PIE에서 방 만들기 클릭 → 문 접근·열림·화이트아웃 → 테이블 대기실 페이드인.
