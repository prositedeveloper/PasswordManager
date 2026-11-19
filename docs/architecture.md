# Архитектура Vault

## Общая схема

```text
MainWindow
  ├── PasswordModel (QAbstractTableModel)
  ├── PasswordRepository (SQLite)
  ├── CryptoService (PBKDF2 + ChaCha20 + HMAC)
  ├── PasswordEntryDialog
  │     └── PasswordGeneratorWorker (QThreadPool)
  ├── PasswordStrengthWidget (QPainter)
  ├── ImportExportService (JSON/XML)
  ├── NetworkService (HTTP/UDP)
  └── QSettings
```

## Решения

### MVC/MV

`PasswordModel` отделяет представление от коллекции записей. `QTableView` работает с моделью через стандартный интерфейс Qt, а репозиторий отвечает только за сохранение.

### Repository

SQLite инкапсулирован в `PasswordRepository`. UI не содержит SQL и не зависит от структуры таблицы. Это упрощает тестирование и замену хранилища.

### Шифрование

Мастер-пароль преобразуется в ключ через PBKDF2-SHA256 с солью. Данные шифруются ChaCha20, целостность проверяется HMAC-SHA256. Мастер-пароль не сохраняется.

### Многопоточность

Генерация выполняется через `QRunnable` в `QThreadPool`. Рабочий объект возвращает результат сигналом, не изменяя UI напрямую.

### Кастомная графика

`PasswordStrengthWidget` рисует индикатор через `QPainter`. `QPropertyAnimation` плавно изменяет числовую силу пароля.

### Сеть

`NetworkService` изолирует HTTP и UDP. Ответы возвращаются сигналами, поэтому пользовательский интерфейс не блокируется.

### Кроссплатформенность

Вся логика использует Qt API и стандарт C++20. Платформенные различия ограничены CMake-presets и deploy-скриптами.

## Контрольные точки

| КТ | Реализация |
|---|---|
| КТ-1.1 GUI | Главное окно, навигация, диалоги |
| КТ-1.2 Model/View | PasswordModel и QTableView |
| КТ-2.1 QPainter | PasswordStrengthWidget |
| КТ-2.2 События | Сигналы/слоты Qt |
| КТ-2.3 Анимации | QPropertyAnimation |
| КТ-3.1 Многопоточность | QRunnable/QThreadPool |
| КТ-3.2 Файлы | JSON/XML import/export |
| КТ-3.3 SQLite | PasswordRepository |
| КТ-4.1 Сеть | HTTP и UDP |
| КТ-4.2 JSON/XML | Импорт/экспорт |
| КТ-4.3 Настройки | QSettings |
| КТ-5.1 CMake | Кроссплатформенная сборка |
| КТ-5.2 Deploy | dist/windows и dist/linux |
| КТ-6.1 Тесты | QtTest |
| КТ-6.2 Документация | README и руководство |
| КТ-6.3 Релиз | тег v1.0 |
| КТ-6.4 Демо | Дистрибутивы и презентация |
| КТ-6.5 Защита | Архитектура и ответы по коду |

## Почему Qt/C++

- Один код для Windows и Linux.
- Нативные виджеты и производительная работа с данными.
- Встроенные модели, SQL, сеть, JSON/XML и настройки.
- CMake обеспечивает воспроизводимую сборку.
- Qt deploy-tools позволяют получить запускаемый дистрибутив.
