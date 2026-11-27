# Скриншоты

Снимки создаются реальным приложением в изолированном временном профиле:

```bash
cmake -S . -B build/screenshots -DBUILD_SCREENSHOT_TOOL=ON
cmake --build build/screenshots --target ScreenshotCapture
```

Файлы:

- `windows.png` — Windows 10/11, Qt 6.12, MinGW.
- `linux.png` — Debian 12, Qt 6.4.

Инструмент не изменяет пользовательские настройки и не использует реальный парольный сейф.
