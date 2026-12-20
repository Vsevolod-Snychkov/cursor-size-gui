# Cursor Size GUI

Лёгкая кроссплатформенная утилита на **C++** и **GTK4** для быстрой смены размера системного курсора с предпросмотром в реальном времени.

## Возможности
- **Живое превью:** отображает ваш актуальный системный курсор в выбранном масштабе до применения настроек.
- **Кроссплатформенность:** нативная работа с API каждой операционной системы:
  - **Linux (GNOME):** `GSettings` + `libXcursor` (включая автоматическое обновление иконки окна под текущую тему курсоров).
  - **Windows:** запись в реестр (`CursorBaseSize`) + мгновенное обновление через Win32 API (`SystemParametersInfo`).
  - **macOS:** настройка параметров универсального доступа (`com.apple.universalaccess`) + отрисовка превью через `CoreGraphics`.

## Скачать
Готовые сборки для **Windows**, **macOS** и **Linux** доступны на странице [Releases](https://github.com).

## Сборка из исходников

### Linux (Fedora / Ubuntu)
```bash
g++ -std=c++17 cursor_size.cpp -o cursor_size_gui \$(pkg-config --cflags --libs gtk4 gio-2.0 xcursor)
```

### Windows (MSYS2 UCRT64)
```bash
g++ -std=c++17 cursor_size.cpp -o cursor_size.exe \$(pkg-config --cflags --libs gtk4) -lgdi32 -luser32 -ladvapi32 -mwindows
```

### macOS (Homebrew)
```bash
clang++ -std=c++17 cursor_size.cpp -o cursor_size_mac \$(pkg-config --cflags --libs gtk4) -framework CoreFoundation -framework ApplicationServices
```
