# Vault — кроссплатформенный менеджер паролей

**Vault** — desktop-приложение на Qt/C++ для локального хранения и управления паролями. Проект выполнен как сквозной семестровый проект и демонстрирует интеграцию GUI, Model/View, QPainter, событий, анимаций, многопоточности, SQLite, HTTP/UDP, JSON/XML, QSettings, CMake и deploy.

## Возможности

- CRUD-записи с поиском и категориями через `QAbstractTableModel` и `QTableView`.
- Локальное шифрование записей мастер-паролем: PBKDF2-SHA256, ChaCha20 и HMAC-SHA256.
- Асинхронный генератор паролей в пуле потоков Qt.
- Кастомный виджет силы пароля на `QPainter` с анимированным индикатором.
- Импорт/экспорт зашифрованных JSON и XML.
- HTTP-запросы через `QNetworkAccessManager` и UDP-пакеты через `QUdpSocket`.
- Настройки приложения через `QSettings`.
- SQLite-хранилище с отдельным репозиторием данных.
- Единый интерфейс для Windows и Linux.

## Технологический стек

| Область | Технология |
|---|---|
| Язык | C++20 |
| GUI | Qt 6 Widgets |
| Model/View | QAbstractTableModel, QTableView |
| Графика | QPainter, QPropertyAnimation |
| Потоки | QRunnable, QThreadPool |
| Данные | SQLite, QSqlDatabase |
| Сеть | QNetworkAccessManager, QUdpSocket |
| Форматы | QJsonDocument, QXmlStreamReader/QXmlStreamWriter |
| Настройки | QSettings |
| Сборка | CMake 3.20, Ninja |
| Deploy | windeployqt, собственный Linux deploy-скрипт |

## Требования

- Qt 6.4 или новее.
- CMake 3.20 или новее.
- Компилятор C++20.
- Ninja (рекомендуется).
- SQLite-драйвер Qt.

## Сборка

### Сборка через qmake

Проект можно открыть в Qt Creator напрямую через [PasswordManager.pro](PasswordManager.pro).
Сборка из командной строки:

```powershell
mkdir build-qmake
cd build-qmake
qmake6.exe ..\PasswordManager.pro
mingw32-make -j4
```

На Linux:

```bash
mkdir -p build-qmake
cd build-qmake
qmake6 ../PasswordManager.pro
make -j4
```

### Windows (MinGW)

```powershell
cmake -S . -B build/windows -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.0/mingw_64"
cmake --build build/windows --parallel
ctest --test-dir build/windows --output-on-failure
cmake --build build/windows --target deploy_windows
```

Готовый дистрибутив: `dist/windows/`.

### Linux

```bash
cmake -S . -B build/linux -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=/usr/lib/x86_64-linux-gnu/cmake/Qt6
cmake --build build/linux --parallel
ctest --test-dir build/linux --output-on-failure
cmake --build build/linux --target deploy_linux
```

Готовый дистрибутив: `dist/linux/`. Запуск:

```bash
cd dist/linux
./run.sh
```

## Проверка

| Платформа | Сборка | Тесты | Запуск дистрибутива |
|---|---|---|---|
| Windows 10/11, MinGW 13.1, Qt 6.12 | ✅ | 2/2 | ✅ |
| Debian 12, GCC 12.2, Qt 6.4 | ✅ | 2/2 | ✅ |

## Структура

```text
src/                  Основные классы приложения
tests/                QtTest-тесты криптографии и SQLite
scripts/              Linux deploy
dist/windows/         Самодостаточный Windows-дистрибутив
dist/linux/           Самодостаточный Linux-дистрибутив
docs/                 Руководство, архитектура, презентация
```

## Хранилище и безопасность

- База данных: `%LOCALAPPDATA%/PasswordManager/Vault/passwords.sqlite` на Windows и `~/.local/share/PasswordManager/Vault/passwords.sqlite` на Linux.
- Мастер-пароль не сохраняется.
- Соль и проверочный токен сохраняются в QSettings.
- Экспортируемые пароли также шифруются.
- Приложение не является заменой системного менеджера секретов; код предназначен для учебного демонстрационного проекта.


## Скриншоты программы
Windows
![Скриншот Windows](docs/screenshots/windows.png)
Linux
![Скриншот Linux](docs/screenshots/linux.png)

## Документация

- [Руководство пользователя](docs/user-guide.md)
- [Архитектура](docs/architecture.md)
- [Презентация](docs/presentation.html)
- [Презентация PowerPoint](docs/Vault-Презентация.pptx)
- [История изменений](CHANGELOG.md)