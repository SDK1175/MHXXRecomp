# 영문판(MHGU) Forge 플러그인 호환 목록

영문판 MHGU 1.4.0용 Forge 플러그인(`.nro`)을 이 포팅(덥크 일어판 1.5.1)에서 쓴 결과입니다. 플러그인 파일은 고치지 않고
그대로 `mods\모드이름\romfs\nativeNX\plugins\`에 넣습니다. 포팅이 영문판 주소를 덥크 주소로 바꿔 보여 줍니다.

- 이 목록의 모드는 각 제작자의 것입니다. 이 포팅은 어떤 모드도 배포하지 않습니다. 받는 곳은 [MHGURecomp-mods](https://github.com/Oddity-git/MHGURecomp-mods) 목록을 참고하세요.
- 영문판과 덥크의 게임 내부가 다른 부분을 쓰는 기능은 동작하지 않을 수 있습니다. 안 되는 기능은 플러그인이 스스로 끄거나, 로그(`log.txt`)에 이유가 남습니다.
- 세이브 데이터를 건드리는 플러그인은 **세이브를 백업한 뒤** 써 주세요.
- 써 보신 결과(되는 것 / 안 되는 것)는 깃허브 이슈나 구글 폼으로 알려 주세요. 문제 보고 zip에 로그가 들어갑니다.

| 플러그인 | 제작자 | 상태 | 비고 |
|---|---|---|---|
| Damage Numbers | PurplefinNeptuna | ✅ 동작 | Classic / Wilds 스타일 모두 |
| Better Inputs | Fexty12573 | ✅ 동작 | 아이템 바·보상 상자·교역 상자 연속 입력, 메뉴 닫기 대기 |
| KatLib | Katt404 | ✅ 동작 | 다른 플러그인이 쓰는 라이브러리(폴더 이름 `00_KatLib` 그대로) |
| MapAssist | Katt404 | ✅ 동작 | KatLib 필요 |
| UIScale | | ✅ 동작 (사용자 제보) | HUD·UI 크기 조절 |
| Confirm on X | | ✅ 동작 (사용자 제보) | 메뉴의 결정/취소 버튼 바꾸기 |
| MHGU DPS Meter | | ✅ 동작 (사용자 제보) | |
| Better Skill Info | | ✅ 동작 (사용자 제보) | |
| Key Quest Markers | PurplefinNeptuna | ✅ 동작 (0.10.10부터) | 퀘스트 목록의 키·긴급 퀘스트 배지. 덥크에 다르게 생긴 퀘스트 문구 함수 하나를 포트가 이어 줌 |
| World(like) Sharpness Gauge | PurplefinNeptuna | ✅ 동작 (0.10.10부터) | 월드식 날 게이지. **KatLib보다 먼저 로드**해야 함: 런처 → 모드에서 순서를 `00_KatLib` 위로 |
| Monster Weakness Icons | Potobc | 확인 필요 | Forge 플러그인이 아닌 **데이터 모드**: 이제 텍스처는 덥크 위치로 옮겨짐(아래 "데이터 모드") |
| MHGU Utility (Hunter's Compendium) | Rikiar73574 | ✅ 동작 (0.10.8부터) | 아이템·무기 트리·방어구·위시리스트(보유 수량)·스킬 조합(헌터 정보)·퀘스트 추천·채집 지도 아이콘 모두 동작. 검색창 키보드 입력이 빠르게 쳐도 순서대로 들어가고, 패드 버튼 표시는 F1에서 바꾼 버튼 설정을 따름. 원본은 영어: [한글판](https://github.com/SDK1175/mhgu-utility-kor/releases) |
| MHGU Skill Simulator | ZellD-0371 | ✅ 동작 (0.10.9부터, 수정판) | 원본은 덥크 메뉴를 못 알아봐서 창이 안 열림. [덥크용 수정판](https://github.com/SDK1175/MHGU-Skill-Simulator/releases)을 쓰세요: 마을·집회소 + 메뉴 3페이지, 한글 이름, 마우스·휠, 장비 읽기 확인 |
| KatSmithy | Katt404 | ❌ 안 됨 (보류) | 대장간 화면 전체를 바꾸는 큰 모드로, 무기·방어구 데이터를 영문판 구조로 읽어 덥크와 맞지 않음. 빼고 플레이하세요 |
| Faster Field Hunter | Ellipse1638 | 🟡 대부분 동작 | 빠른 채집·질주, 스태미나, 팝업 묶기, 퀘스트 납품, **모두 채집**(0.10.11부터) 동작. **아이템 아이콘**은 덥크에서 스스로 꺼짐 |
| Modern Weapon Trees / Armor Trees / Wishlist (my_weapon_tree) | Xyrezia | ❌ 안 됨 | 영문판 대장간 화면에 붙는 방식이라 덥크 대장간에서는 트리가 뜨지 않음(오류 없이 아무 일도 안 일어남). 무기 목록·이름도 영문판 것을 플러그인 안에 담고 있고 한국어·일본어가 없음. KatSmithy와 같은 이유 |
| GU CraftWheel (퀵 휠) | NovemLaurant | ❌ 안 됨 | 영문판 ＋ 메뉴의 내부 구조(페이지·줄 배치)에 맞춰 만들어져 덥크 메뉴에서는 빈 줄만 생기고 휠도 열리지 않음. Faster Field Hunter와 같은 함수를 건드려 같이 쓰면 시작 검사에서 꺼짐. 넣지 마세요 |
| IAI SLASH HELM BREAKER | | ✅ 동작 (0.10.13부터) | 라이즈 태도의 특수 납도·발도 베기·투구 깨기. 플러그인과 데이터(arc)가 같이 있는 모드라 폴더째 넣으세요. **ZR + B / A / Y**(엑스박스 기본 RT). 게임 안 조작 설정은 안 따르고 F1 매핑만 따름: 다른 버튼으로 쓰려면 F1 → 컨트롤러에서 그 버튼을 ZR에(예: ZR = RB, R = RT). **솔로 전용**: 모드가 없는 사람에게는 동작이 이상하게 보이거나 게임이 멈출 수 있음 |

확인 전: Sprint/Weapon Trigger Split(Katt404, KatLib 필요: 달리기와 무기 조작을 다른 트리거로 나눔, 월드식 조작), FF14-style Damage Text, Armor Fusion(세이브 관련)

확인된 데이터 모드(파일을 통째로 바꾸는 영문판 모드, 사용자 확인):

| 모드 | 상태 | 메모 |
|---|---|---|
| No Flexing Mod | ✅ 동작 | 회복약 뒤 근육 자랑 동작을 없앰. `arc\player\quest\com.arc` 하나를 바꿈. 같은 파일을 바꾸는 다른 모드와는 같이 쓰기 어려울 수 있음 |
| Alisa Ilinichina Amiella (Leather Armor) | ✅ 동작 | 방어구 모델 교체 |
| Long Sword Avenger (Petrified Saber) | ✅ 동작 | 태도 모델 교체. 같은 arc를 바꾸는 모드와 항목 단위로 합쳐짐 |
| Heavy Bowgun Raging Roar (Bone Shooter) | ✅ 동작 | 헤비보우건 모델 교체 |
| Echoes of MH3 Tri | ✅ 동작 | 음악 교체(타이틀, 퀘스트 완료 등). Frontier DOS Music과는 같은 파일을 바꿔서 둘 중 하나만 |

확인된 코드 패치·치트 모드(영문판 주소를 포팅이 덥크 주소로 옮겨 적용, 0.11.3부터):

| 모드 | 상태 | 메모 |
|---|---|---|
| WorldsStrongestGen | ✅ 동작 | `exefs`의 영문판 `.ips`/`.pchtxt` |
| Aerial Jump Slash | ✅ 동작 | 코드 패치 + arc |
| 2B Armor (Bherna) | ✅ 동작 | 코드 패치 + 모델 |
| 4U Charge Blade (Ver 1.1.2) | ✅ 동작 | 영문판 치트 파일(`fb08f1d20fd1204f.txt`)을 `cheats\`에. 같이 든 "60 FPS" 치트는 덥크에서 프레임을 흐트러뜨려서 자동으로 빠짐(포팅의 프레임 설정을 쓰세요) |
| MHGU Definitive Edition | ❌ 영문판용은 안 됨 | 모드 자체 코드(`subsdk1`)가 영문판의 메모리·세이브 구조를 그대로 써서 옮길 수 없음. 세이브 보호를 위해 그 코드는 불러오지 않음. 덥크에서는 덥크용으로 다시 빌드한 [Definitive Edition 덥크판](https://github.com/SDK1175/MHXX-Definitive-Edition/releases)을 쓰세요 (0.11.3 이상) |

## 데이터 모드 (텍스처)

> **영문판 데이터 모드도 다시 맞추고 있습니다(0.11.3부터).** 모델·모션·사운드처럼 파일을 통째로 바꾸는 모드, 영문판 코드 패치(`.ips`/`.pchtxt`), 영문판 치트 파일이 동작합니다. 글씨(.gmd)·수치 테이블을 바꾸는 모드와 모드 자체 코드(`subsdk`)를 가진 모드는 아직 안 됩니다. 이 자동 호환으로도 안 되는 모드가 있을 수 있습니다.

영문판용 데이터 모드(예: Xbox Controller Layout, Monster Weakness Icons)도 그대로 `mods\모드이름\romfs\`에 넣으면 됩니다.
영문판은 파일 위치가 덥크와 달라서(`nativeNX/eng/...`, `nativeNX/loc/...`), 포팅이 게임을 켤 때 덥크 위치로 옮겨 넣습니다.

- **텍스처만** 옮깁니다. 메뉴 배치(.gui)·글씨(.gmd) 같은 데이터는 덥크와 달라 넣으면 화면이 깨지거나 영어로 바뀌므로 옮기지 않습니다(로그에 개수가 남습니다).
- 모드가 **실제로 바꾼 그림만** 옮깁니다. 영문판 모드에 같이 들어 있는 영문판 원본 그림은 덥크 것을 덮지 않습니다.
- 메뉴 그림은 아이콘과 글씨가 한 장에 같이 있어서, 모드가 그린 **부분(16×16 칸)만** 덥크 그림 위에 얹습니다. 그래서 버튼 아이콘 모드를 넣어도 같은 그림의 한글(한글 패치)은 그대로 남습니다.
- 처음 켤 때 한 번 만들어 `cache\gumods`에 두고, 다음부터는 바로 씁니다.
- 텍스처 팩에 같은 그림이 있으면 텍스처 팩 쪽이 먼저입니다.
- 모드가 그림 속 **영어 문구 자체를 고친** 경우, 그 부분은 모드의 영어 그대로 들어옵니다. 한글로 바꾼 그림을 텍스처 팩으로 넣으면 그쪽이 쓰입니다.
