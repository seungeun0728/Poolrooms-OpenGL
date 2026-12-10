# Poolrooms-OpenGL

Backrooms-inspired 3D exploration game developed using C++ and OpenGL.

## Project Overview | 프로젝트 소개

Backrooms의 Poolrooms를 모티브로 제작한 3D 탐험 및 탈출 게임입니다.

팀 프로젝트에서 개인적으로 담당한 Poolrooms 레벨을 별도의 저장소로 구성하였습니다.

플레이어는 계단을 통해 수영장에 진입하고, 공간을 탐색하며 초콜릿 도넛 튜브를 찾아 탈출해야 합니다.

## My Contributions | 개인 담당 역할

**이승은 — 전체 게임 기획 및 Poolrooms 레벨 설계·구현**

- 전체 게임 콘셉트 및 진행 구조 기획
- Poolrooms 공간 디자인 및 플레이어 동선 설계
- C++ 및 OpenGL 기반 3D 환경 구현
- SOR 모델링 프로그램 제작
- 도넛 튜브 및 수영장 오브젝트 모델링
- UV 매핑 및 텍스처 적용
- 물결, 부유 효과 및 객체 충돌 구현
- 조명 및 불규칙한 깜빡임 효과 구현
- 환경음 및 상호작용 효과음 적용

## Level Design | 공간 설계

- 수영장 크기: 20m × 55m
- 벽 높이: 9m
- 계단을 통한 공간 진입
- 탐색, 아이템 발견, 출구 개방, 탈출로 이어지는 선형적 게임 구성
- 제한적인 조명과 반복적인 공간 구조를 활용한 긴장감 연출

## SOR Modeling | 회전체 모델링

SOR(Surface of Revolution) 기법을 활용하여 2D 프로파일을 회전시켜 3D 회전체를 생성하는 모델링 프로그램을 제작하였습니다.

- 2D 프로파일 및 좌표 입력
- 회전축을 기준으로 3D 정점 생성
- 회전체 메시 구성
- 도넛 튜브 모델링
- OBJ 모델 활용 및 텍스처 적용

직접 제작한 모델링 도구는 SOR_Modeller 폴더에서 확인할 수 있습니다.

## Graphics & Physics | 그래픽 및 물리 구현

- OpenGL 기반 3D 렌더링
- OBJ 모델 로딩
- UV 매핑 및 텍스처 렌더링
- 수면 및 물결 표현
- 수면 위 객체의 부유 효과
- 플레이어와 오브젝트 간 충돌 처리
- 객체 간 반발 효과
- 조명 깜빡임 및 공간 분위기 연출

## Controls | 조작 방법

| Key | Action |
| --- | --- |
| W | 앞으로 이동 |
| A | 왼쪽 이동 |
| S | 뒤로 이동 |
| D | 오른쪽 이동 |
| Mouse | 시점 변경 |
| E | 오브젝트 상호작용 |
| ESC | 게임 종료 |

## Development Environment | 개발 환경

- macOS
- C++
- OpenGL
- GLFW
- Miniaudio
- Visual Studio Code
- Git / GitHub

## Build & Run | 빌드 및 실행

### Requirements

- Xcode Command Line Tools
- Homebrew
- GLFW

### Install GLFW

```bash
brew install glfw
```

### Build

```bash
clang++ -std=c++17 main.cpp -o poolrooms \
$(pkg-config --cflags --libs glfw3) \
-framework OpenGL \
-framework CoreFoundation \
-framework CoreGraphics \
-framework ImageIO \
-framework CoreAudio \
-framework AudioToolbox
```

### Run

```bash
./poolrooms
```

## Project Structure | 파일 구조

```text
Poolrooms-OpenGL/
├── models/
├── sounds/
├── SOR_Modeller/
│   ├── main.cpp
│   └── sor_modeller
├── main.cpp
├── miniaudio.h
├── poolrooms
└── README.md
```

## Credits | 프로젝트 정보

- Project: Backrooms – Poolrooms
- Year: 2026
- Project Type: Team Project – Individual Contribution
- Audio Library: Miniaudio

본 저장소는 팀 프로젝트 중 개인 담당 레벨과 모델링 도구를 중심으로 구성되었습니다.

<img width="1042" height="691" alt="스크린샷 2026-12-10 오후 11 33 54" src="https://github.com/user-attachments/assets/60501f67-d741-4372-8033-37537f722108" />

