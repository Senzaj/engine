# engine

Просмотрщик 3D-моделей на C++23 и OpenGL 3.3. Для первой сборки нужен интернет — CMake сам скачает Assimp.

## macOS

Установите инструменты разработчика командой `xcode-select --install` и дождитесь окончания установки. Если у вас ещё нет [Homebrew](https://brew.sh/ru/), установите его.

В Терминале выполните команды по порядку.

```bash
brew install cmake glfw
git clone https://github.com/Senzaj/engine.git
cd engine
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$(brew --prefix glfw)"
cmake --build build --parallel
./build/bin/engine
```

## Windows (x64)

Установите [Git](https://git-scm.com/download/win), [CMake](https://cmake.org/download/) и Visual Studio 2022 с компонентом «Разработка классических приложений на C++». При установке CMake добавьте его в `PATH`.

Откройте PowerShell в папке для проектов и установите GLFW через vcpkg.

```powershell
git clone https://github.com/microsoft/vcpkg.git
.\vcpkg\bootstrap-vcpkg.bat
.\vcpkg\vcpkg.exe install glfw3:x64-windows
```

В том же окне скачайте, соберите и запустите проект.

```powershell
git clone https://github.com/Senzaj/engine.git
cd engine
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_TOOLCHAIN_FILE=$PWD/../vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release --parallel
.\build\bin\Release\engine.exe
```

## После запуска

Чтобы открыть свою модель, скопируйте её вместе с текстурами в папку `models` рядом с исполняемым файлом. Модель загрузится автоматически. Для выхода нажмите `Esc`.

Для повторного запуска выполните последнюю команду для своей системы из папки `engine`.
