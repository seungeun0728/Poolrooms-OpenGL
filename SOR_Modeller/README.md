# SOR Modeller

Custom Surface of Revolution Modeling Tool using C++ and OpenGL

## Overview | 프로그램 소개

Poolrooms 프로젝트에 필요한 3D 오브젝트를 직접 제작하기 위해 개발한 SOR 기반 모델링 프로그램입니다.

기존 모델링 프로그램에 의존하지 않고 2D 프로파일을 기반으로 3D 회전체를 생성할 수 있도록 구현하였습니다.

## Development Purpose | 제작 목적

- SOR 모델링 알고리즘의 이해 및 구현
- Poolrooms 내부 오브젝트 직접 제작
- 2D 좌표를 활용한 3D 형상 생성
- 독립적인 모델링 도구 개발

## Modeling Principle | 모델링 원리

SOR(Surface of Revolution)은 2차원 프로파일을 특정 회전축을 기준으로 회전시켜 3차원 표면을 생성하는 기법입니다.

1. 2D 프로파일의 좌표 입력
2. 회전축 및 회전 분할 설정
3. 회전에 따른 3D 정점 생성
4. 정점을 연결하여 메시 구성
5. 생성된 3D 모델 렌더링

## Key Features | 주요 기능

- 2D 프로파일 기반 모델링
- 개별 점 및 좌표 입력
- 회전체 생성
- 3D 메시 시각화
- 회전 분할 수에 따른 모델 정밀도 조절

## Application | 프로젝트 적용

본 모델링 도구는 Poolrooms 프로젝트의 도넛 튜브 등 회전체 오브젝트를 제작하는 과정에 활용되었습니다.

## Development Environment | 개발 환경

- C++
- OpenGL
- macOS
- Visual Studio Code

## File Structure | 파일 구성

- main.cpp : SOR 모델링 프로그램 소스 코드
- sor_modeller : 컴파일된 macOS 실행 파일

<img width="1195" height="789" alt="스크린샷 2026-12-10 오후 11 25 59" src="https://github.com/user-attachments/assets/2c217c42-544e-4b8e-a284-3b42fa1f9c59" />

<img width="197" height="55" alt="image" src="https://github.com/user-attachments/assets/4030ca0d-9574-4348-b143-db1a14dd8b58" />






