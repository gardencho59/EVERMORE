# EVERMORE
EVERMORE는 C++20으로 개발 중인 턴제 RPG입니다. 현재 콘솔 데모에서 샘플 기사와 몬스터가 기본 공격을 주고받으며 전투가 끝날 때까지 진행됩니다.

## 요구 환경
- Windows
- Visual Studio 2022 (C++를 사용한 데스크톱 개발 워크로드)
- CMake 3.21 이상

## 빌드와 테스트
저장소 루트에서 PowerShell로 실행합니다.
이미 설정된 build 폴더를 사용하는 경우, 빌드와 테스트 명령만 다시 실행하면 됩니다.
```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTS=ON
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## 콘솔 데모
고정 시드로 샘플 기사와 몬스터의 기본 공격 전투를 자동 진행합니다. 콘솔에 공격 순서가 표시되며 현재 샘플은 Victory!로 종료됩니다.
```powershell
.\build\Debug\EVERMORE.exe
```