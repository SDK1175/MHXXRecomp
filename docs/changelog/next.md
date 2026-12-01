# 다음 업데이트에 넣을 것 (릴리즈 때 버전 이름으로 바꿈)

## 다음 디시 글에 같이 넣기 (0.11.1은 디시에 안 올림)

- 보상 상자에서 A를 안 눌렀는데 아이템이 넘어가던 문제 수정 (0.11.1, 이슈 #7)
- Better Inputs 쓰시는 분: Reward Box에는 끄는 스위치가 없음. 포팅 기능을 쓰려면 Better Inputs의 **Seek Next Item** 체크 해제, Better Inputs 기능을 쓰려면 F1 → 기타 → 집회소 → **A를 길게 눌러 아이템 박스로 보내기** 끄기 (0.11.0 글의 안내가 틀렸음)

## 후보

- **GU 플러그인 자동 주소 변환 확장 (이슈 #6, Koyoming870):** vtable 비교(`sub` 뒤 `cmp`), 리터럴 풀·상수 배열의 전역 주소, vtable 슬롯 검사(`fix_code_pointers`). Wishlist 1.3.1의 `visible()` 범위 검사, `ITEM_BOX | 0x80`(orr). 실제 플러그인으로 확인하며. (한패 추가 글리프는 제외)
- **집회소 자동 재입장:** 마을에 다녀온 뒤 같은 방에 바로 다시 들어가기 (나중에 생각하기로 함)
- **0.11.1 후보 (MHGU Recomp에서 옮기기):** 관통탄·관통 화살 고프레임 (c6c13e9, 90d4f91, f22f026, aaddf15, f29581c), 셰이더 캐시 손상 대비 (5a4a8ca), 체력 배율 0.5~10 + 원작/리밸런스 프리셋 (125f6e3, 3474221), 대시로 납도 옵션 (691b617 이후 Actions 커밋들)

## 종강 후 할 것 (겨울 방학)

- **MHGU Recomp 런처 PR:** 원작자 morerokk가 #337에서 "세 번째 exe로, 선택 사항이면 PR 환영". morerokk/MHGURecomp 포크부터. 첫 PR은 뼈대 + 세이브 백업 + 문제 보고. 업데이트·nxinstall·덥크 전용(한패, 버전 확인, 텍스처)은 제외.
- **Skill Simulator 포크 (SDK1175/MHGU-Skill-Simulator 이슈 #1, Koyoming870):** ITEM_BOX/POUCH를 mhxx_gu_data()로, 창 안 패드 입력(MHXX에 메뉴 워드 HLE 없음), 업스트림 v1.1.0 병합. 본인이 로컬에서 고쳐 봤다고 해서 PR로 받기 → v1.1.0-mhxx.
- **대장간 모드:** mhxx-smithy-tree의 next.md (0.13.2 Utility 충돌, 0.14.0 거너 카드 등).
- **릴리즈의 mhgugame.dll 확인:** 게임 실행 파일을 변환한 코드가 릴리즈 zip에 들어 있음. 원작 GU 포팅은 어떻게 배포하는지 조사하고, 유저 PC에서 생성하는 방식이 필요한지 검토 (이슈 #8의 포크 작성자도 같은 이유로 APK를 안 냄).
- **공개용 제보 사이트:** 학교 과제(이슈 트래커)를 키워서 구글 폼·GitHub 대신. 관리자 로그인, 스팸 제한, IP 저장 안 함, HTTPS(허브 서버 + DuckDNS), 오류 페이지, 백업.
- **마크 몬헌식 모드:** 별도 채팅에서 mc_monhun_mod_plan.md로 시작.
