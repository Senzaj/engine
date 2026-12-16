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

Выберите один из двух способов сборки.

### Visual Studio 2022 и vcpkg

Этот способ сработает с большей вероятностью, чем следующий. Установите [Git](https://git-scm.com/download/win), [CMake](https://cmake.org/download/) и Visual Studio 2022 с компонентом «Разработка классических приложений на C++». При установке CMake добавьте его в `PATH`.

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

### MSYS2 (UCRT64)

Лично у меня на домашнем компьютере стоит именно эта утилита для компиляторов. Установите [MSYS2](https://www.msys2.org/), откройте **MSYS2 UCRT64** и выполните `pacman -Syu`. Если терминал попросит закрыть окно, снова откройте UCRT64 и повторите обновление.

Установите инструменты и GLFW.

```bash
pacman -S --needed git mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,glfw}
```

В том же терминале скачайте, соберите и запустите проект. Если проект уже скачан, перейдите в папку `engine` и начните с команды `cmake`.

```bash
git clone https://github.com/Senzaj/engine.git
cd engine
cmake -S . -B build-msys2 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-msys2 --parallel
./build-msys2/bin/engine.exe
```

## После запуска

Чтобы открыть свою модель, скопируйте её вместе с текстурами в папку `models` рядом с исполняемым файлом. Модель загрузится автоматически при запуске.

Для повторного запуска выполните последнюю команду из выбранного блока сборки из папки `engine` или запустите исполняемый файл по пути.

## Управление

| Клавиши или мышь | Действие |
| --- | --- |
| `W` / `S` | Вперёд / назад |
| `A` / `D` | Влево / вправо |
| Пробел / левый `Ctrl` | Подняться / опуститься |
| Движение мыши | Повернуть камеру |
| Колесо мыши | Изменить угол обзора |
| `1`–`9` | Выбрать цвет источника света |
| `↑` / `↓` | Увеличить / уменьшить яркость источника |
| `←` / `→` | Ослабить / усилить фоновое освещение |
| `B` | Переключить цвет фона |
| `0` | Сбросить настройки света и фона |
| `Esc` | Выйти |

Стрелки можно удерживать.
