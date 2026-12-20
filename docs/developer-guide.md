# Vault — руководство разработчика

Документ описывает структуру кода, сборку, тестирование и соглашения,
которым следует проект. Для пользовательских сценариев см.
[user-guide.md](user-guide.md), для архитектурных решений —
[architecture.md](architecture.md).

## 1. Структура исходников

| Папка | Назначение |
|---|---|
| `src/core/` | Бизнес-логика: `CryptoService`, `PasswordGeneratorWorker`, `LogService`, `ReminderService` |
| `src/models/` | `PasswordEntry` (сущность) и `PasswordModel` (QAbstractTableModel) |
| `src/widgets/` | Кастомные виджеты (`PasswordStrengthWidget`, рисование через QPainter) |
| `src/windows/` | `MainWindow`, `PasswordEntryDialog` |
| `src/storage/` | `PasswordRepository` — доступ к SQLite |
| `src/network/` | `NetworkService` — HTTP, UDP, TCP |
| `src/api/` | `ImportExportService` — обмен данными JSON/XML |
| `resources/` | `resources.qrc`, иконки, изображения, стили, переводы |
| `tests/` | QtTest-тесты |
| `tools/` | Вспомогательные утилиты (тестовые данные, скриншоты) |

Бизнес-логика не зависит от UI: сервисы не включают заголовки виджетов.
Представление отделено от данных через `QAbstractTableModel`.

## 2. Сборка

### CMake (основной способ)

```powershell
cmake -S . -B build/windows -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.12.0/mingw_64"
cmake --build build/windows --parallel
ctest --test-dir build/windows --output-on-failure
```

### qmake (альтернатива)

```bash
mkdir -p build-qmake && cd build-qmake
qmake6 ../PasswordManager.pro
make -j4
```

Стандарт — C++17. Для MSVC включён `/W4`, для GCC/Clang —
`-Wall -Wextra -Wpedantic`.

## 3. Тесты

```bash
ctest --test-dir build/windows --output-on-failure
```

Регистрируются три теста:

- `CryptoServiceTest` — шифрование, расшифровка, обнаружение подмены payload;
- `PasswordRepositoryTest` — CRUD в SQLite;
- `PasswordStrengthWidgetTest` — оценка стойкости пароля.

## 4. Соглашения по коду

- Имена классов — `CamelCase` (`MainWindow`, `PasswordModel`).
- Имена методов — `camelCase` (`reloadEntries`, `persistEntry`).
- Поля-члены — `m_` + `camelCase` (`m_repository`, `m_autosaveTimer`).
- Константы — `UPPER_SNAKE_CASE` (`MAX_UNLOCK_ATTEMPTS`, `AUTOSAVE_INTERVAL_MS`).
- Сигналы и слоты — только указатели на методы, без макросов `SIGNAL/SLOT`.
- Виджеты создаются с родителем или добавляются в layouts; владение
  моделью и сервисами — через Qt object tree либо `std::unique_ptr`.
- Каждый публичный класс имеет комментарий в заголовочном файле;
  нетривиальные решения поясняются inline-комментариями.

## 5. Логирование

`LogService::initialize()` вызывается в `main.cpp` до создания окна.
Все сообщения Qt (`qDebug`, `qWarning`, `qCritical`) и явные вызовы
`LogService::info/warning/error` пишутся в файл:

- Windows: `%LOCALAPPDATA%/PasswordManager/Vault/vault.log`
- Linux: `~/.local/share/PasswordManager/Vault/vault.log`

При размере более 1 МиБ файл ротируется в `vault.log.1`.

## 6. Хранение и автосохранение

- База данных: `passwords.sqlite` рядом с логом.
- Схема v2 содержит поле `status`; при открытии старой базы
  выполняется миграция `ALTER TABLE`.
- Изменения записей сохраняются сразу; раз в 60 секунд `QTimer`
  синхронизирует `QSettings`. При закрытии окна вызывается `saveAll()`.

## 7. Напоминания

`ReminderService::findStale()` выбирает записи, не обновлявшиеся дольше
90 дней (`DEFAULT_MAX_AGE_DAYS`). `MainWindow` проверяет их через `QTimer`
раз в 5 минут и сразу после запуска, показывает уведомление через
`QSystemTrayIcon` (если трей доступен) и пишет сообщение в статус-бар и лог.

## 8. Сетевые функции

`NetworkService` предоставляет три неблокирующих метода:

- `fetchJson(url)` — HTTP GET, сигналы `httpFinished/httpFailed`;
- `sendUdp(address, port, payload)` — датаграмма, сигналы `udpSent/udpFailed`;
- `sendTcp(address, port, payload)` — TCP-сообщение с таймаутом 3 с,
  сигналы `tcpSent/tcpFailed`. Каждая отправка использует отдельный сокет,
  поэтому повторные нажатия не конфликтуют.
- `startTcpEchoServer()/stopTcpEchoServer()` — локальный эхо-сервер для
  проверки TCP без внешних утилит; кнопка «Запустить эхо-сервер» на странице
  «Сеть».

## 9. Ресурсы и тема

Стиль хранится в `resources/styles/dark.qss` и загружается через
`:/styles/dark.qss`. Плейсхолдер `%1` заменяется акцентным цветом из
настроек. Иконка окна — `:/icons/app.svg`.
