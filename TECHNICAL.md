# Technical Documentation

Poolrooms 프로젝트의 주요 컴퓨터그래픽스 기술 및 구현 원리를 정리한 문서입니다.

## 1. Surface of Revolution (SOR)

2D 프로파일을 회전축을 기준으로 회전시켜 3D 표면을 생성하는 SOR 기법을 활용하였습니다.

- 2D 프로파일 기반 회전체 모델링
- 회전각에 따른 3D 정점 생성
- 정점 연결을 통한 메시 구성
- 도넛 튜브 모델 제작
- 독립적인 SOR 모델링 도구 개발

Y축을 기준으로 회전하는 경우 다음과 같은 좌표 변환 원리를 사용합니다.

- x = r × cos(θ)
- y = h
- z = r × sin(θ)

## 2. 3D Geometry & Level Design

OpenGL을 활용하여 수영장 내부의 3차원 공간을 구성하였습니다.

- 벽, 바닥, 천장 및 미끄럼틀 구현
- 반복적인 타일 구조 표현
- 공간의 높이와 깊이를 고려한 레벨 디자인
- 플레이어의 탐색 동선 및 출구 배치

관련 함수:
- drawRoom()
- drawBox()
- drawQuad()
- drawTiledWall()

## 3. OBJ Model & UV Mapping

OBJ 형식의 3D 모델을 불러와 게임 공간에 배치하였습니다.

- 모델의 정점 및 면 정보 활용
- UV 좌표 기반 텍스처 매핑
- 딸기 도넛 및 초콜릿 도넛 튜브 표현
- 비치볼 모델 렌더링

관련 함수:
- loadTexture()
- drawDonut()
- drawBeachBalls()

## 4. Water Rendering

수영장 환경의 몰입감을 높이기 위해 수면과 물결 효과를 구현하였습니다.

- 수면 렌더링
- 시간에 따른 물결 표현
- 물결의 생성 및 확산
- 벽과 물결 경로의 충돌 여부 확인

관련 함수:
- drawWater()
- drawAmbientWater()
- updateRipples()
- drawRipples()
- ripplePathClear()

## 5. Collision & Floating Objects

별도의 물리 엔진 없이 C++ 기반의 충돌 및 객체 이동 로직을 구현하였습니다.

- 플레이어와 벽 사이의 충돌 감지
- 플레이어와 부유 객체의 충돌 처리
- 객체 이동 가능 범위 검사
- 튜브 및 공의 밀림과 반발 효과
- 수면 위 객체의 부유 움직임 표현

관련 함수:
- hitWall()
- canMove()
- checkFloatingCollision()
- pushFloatingObject()
- updateFloatingObjects()

## 6. Dynamic Lighting

Backrooms 특유의 불안정하고 어두운 공간 분위기를 연출하기 위해 시간에 따라 변화하는 조명 효과를 구현하였습니다.

- 공간 위치에 따른 밝기 계산
- 개별 조명의 밝기 변화
- 불규칙한 조명 깜빡임
- 전체 조명의 소등 및 재점등
- 안개 효과를 통한 공간 분위기 표현

관련 함수:
- getBrightness()
- globalPower()
- getLightIntensity()
- drawCeilingLights()
- setupFog()

## 7. Camera & Player Interaction

1인칭 시점의 공간 탐색을 위해 카메라 및 플레이어 이동 기능을 구현하였습니다.

- 키보드 기반 플레이어 이동
- 마우스 기반 시점 변경
- Yaw 및 Pitch를 활용한 카메라 방향 제어
- 이동에 따른 카메라 흔들림
- 오브젝트 접근 및 상호작용 판정

관련 함수:
- mouseCallback()
- processInput()
- updateCameraBob()
- canCollect()

## 8. Game Progression

공간 탐색과 아이템 수집이 탈출 과정으로 이어지도록 게임의 진행 구조를 설계하였습니다.

미끄럼틀 진입 → 수영장 탐색 → 목표 튜브 발견 → 출구 개방 → 탈출

공간 디자인과 게임 진행 구조를 연결하여 플레이어가 자연스럽게 목표를 탐색하도록 구성하였습니다.

## 9. Audio System

Miniaudio 라이브러리를 활용하여 공간의 분위기와 플레이어의 행동에 따른 음향 효과를 구현하였습니다.

- 수영장 환경음
- 물방울 소리
- 물속 이동 효과음
- 아이템 획득 효과음
- 출입문 효과음
- 조명 관련 효과음

관련 함수:
- initializeAudio()
- updateAudio()
- shutdownAudio()

## Development Tools

- C++
- OpenGL
- GLFW
- Miniaudio
- macOS
- Visual Studio Code

