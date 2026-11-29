from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.util import Inches, Pt


ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "docs" / "Vault-Презентация.pptx"

BG = RGBColor(7, 17, 31)
PANEL = RGBColor(16, 26, 42)
CARD = RGBColor(19, 32, 57)
LINE = RGBColor(38, 54, 79)
TEXT = RGBColor(230, 238, 248)
MUTED = RGBColor(147, 164, 186)
ACCENT = RGBColor(34, 211, 238)
GREEN = RGBColor(34, 197, 94)


def set_bg(slide):
    fill = slide.background.fill
    fill.solid()
    fill.fore_color.rgb = BG


def add_text(slide, text, x, y, w, h, size=24, color=TEXT,
             bold=False, align=PP_ALIGN.LEFT, font="Arial",
             valign=MSO_ANCHOR.TOP):
    box = slide.shapes.add_textbox(Inches(x), Inches(y),
                                   Inches(w), Inches(h))
    frame = box.text_frame
    frame.clear()
    frame.margin_left = Inches(0)
    frame.margin_top = Inches(0)
    frame.margin_right = Inches(0)
    frame.margin_bottom = Inches(0)
    frame.vertical_anchor = valign
    frame.word_wrap = True
    p = frame.paragraphs[0]
    p.text = text
    p.alignment = align
    p.font.name = font
    p.font.size = Pt(size)
    p.font.bold = bold
    p.font.color.rgb = color
    return box


def add_title(slide, kicker, title):
    add_text(slide, kicker.upper(), 0.75, 0.45, 11.8, 0.35,
             size=12, color=ACCENT, bold=True)
    add_text(slide, title, 0.75, 0.88, 11.8, 0.75,
             size=30, color=TEXT, bold=True)


def add_card(slide, x, y, w, h, title, body,
             accent=ACCENT, title_size=18, body_size=17):
    shape = slide.shapes.add_shape(
        MSO_SHAPE.ROUNDED_RECTANGLE,
        Inches(x), Inches(y), Inches(w), Inches(h))
    shape.fill.solid()
    shape.fill.fore_color.rgb = CARD
    shape.line.color.rgb = LINE
    shape.line.width = Pt(1)
    add_text(slide, title, x + 0.25, y + 0.22, w - 0.5, 0.4,
             size=title_size, color=accent, bold=True)
    add_text(slide, body, x + 0.25, y + 0.72, w - 0.5, h - 0.92,
             size=body_size, color=TEXT)


def add_bullets(slide, items, x, y, w, h, size=20,
                bullet_color=ACCENT):
    box = slide.shapes.add_textbox(Inches(x), Inches(y),
                                   Inches(w), Inches(h))
    frame = box.text_frame
    frame.clear()
    frame.word_wrap = True
    frame.margin_left = Inches(0.05)
    frame.margin_right = Inches(0.05)
    for i, item in enumerate(items):
        p = frame.paragraphs[0] if i == 0 else frame.add_paragraph()
        p.text = item
        p.level = 0
        p.font.name = "Arial"
        p.font.size = Pt(size)
        p.font.color.rgb = TEXT
        p.space_after = Pt(12)
        p.text = "• " + item


prs = Presentation()
prs.slide_width = Inches(13.333)
prs.slide_height = Inches(7.5)

# 1
slide = prs.slides.add_slide(prs.slide_layouts[6])
set_bg(slide)
add_text(slide, "ИТОГОВАЯ ЗАЩИТА · КТ-6.5", 0.75, 0.55, 11.8, 0.35,
         size=12, color=ACCENT, bold=True)
add_text(slide, "Vault", 0.75, 1.25, 11.8, 1.0,
         size=54, color=TEXT, bold=True)
add_text(slide, "Кроссплатформенный менеджер паролей\nна Qt/C++",
         0.75, 2.25, 7.8, 1.2, size=28, color=MUTED)
add_card(slide, 0.75, 4.15, 5.7, 1.45,
         "Платформы", "Windows · Linux", accent=ACCENT)
add_card(slide, 6.75, 4.15, 5.7, 1.45,
         "Релиз", "v1.0 · CMake · deploy", accent=GREEN)
add_text(slide, "Студент: prositedeveloper · 2026",
         0.75, 6.65, 11.8, 0.35, size=13, color=MUTED)

# 2
slide = prs.slides.add_slide(prs.slide_layouts[6])
set_bg(slide)
add_title(slide, "Слайд 2", "Цель и результаты")
add_card(slide, 0.75, 1.75, 5.85, 2.15,
         "Цель",
         "Единое приложение, демонстрирующее полный цикл кроссплатформенной разработки.",
         accent=ACCENT)
add_card(slide, 6.75, 1.75, 5.85, 2.15,
         "Результат",
         "Рабочий CRUD-сейф с шифрованием, сетью, файлами, тестами и готовыми дистрибутивами.",
         accent=GREEN)
tags = ["GUI", "Model/View", "QPainter", "Threads",
        "SQLite", "HTTP/UDP", "JSON/XML"]
x = 0.75
for i, tag in enumerate(tags):
    w = 1.35 if i not in (1, 5) else 1.75
    shape = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE,
                                   Inches(x), Inches(4.65),
                                   Inches(w), Inches(0.55))
    shape.fill.solid()
    shape.fill.fore_color.rgb = PANEL
    shape.line.color.rgb = LINE
    add_text(slide, tag, x, 4.75, w, 0.28, size=13,
             color=ACCENT, bold=True, align=PP_ALIGN.CENTER)
    x += w + 0.14

# 3
slide = prs.slides.add_slide(prs.slide_layouts[6])
set_bg(slide)
add_title(slide, "Слайд 3", "Архитектура")
add_card(slide, 0.75, 1.75, 7.25, 4.75,
         "Модули приложения",
         "MainWindow\n"
         "├─ PasswordModel → QAbstractTableModel\n"
         "├─ PasswordRepository → SQLite\n"
         "├─ CryptoService → PBKDF2 + ChaCha20 + HMAC\n"
         "├─ PasswordEntryDialog → QThreadPool\n"
         "├─ PasswordStrengthWidget → QPainter\n"
         "├─ ImportExportService → JSON/XML\n"
         "├─ NetworkService → HTTP/UDP\n"
         "└─ QSettings → настройки",
         accent=ACCENT, body_size=17)
add_card(slide, 8.25, 1.75, 4.35, 2.05,
         "Принцип",
         "UI не содержит SQL и сетевой логики.",
         accent=GREEN)
add_card(slide, 8.25, 4.05, 4.35, 2.45,
         "Разделение ответственности",
         "Представление → модель → сервисы → репозиторий.",
         accent=ACCENT)

# 4
slide = prs.slides.add_slide(prs.slide_layouts[6])
set_bg(slide)
add_title(slide, "Слайд 4", "Безопасность и многопоточность")
add_card(slide, 0.75, 1.75, 5.85, 1.9,
         "Ключ",
         "PBKDF2-SHA256: 250 000 итераций и случайная соль.",
         accent=ACCENT)
add_card(slide, 6.75, 1.75, 5.85, 1.9,
         "Данные",
         "ChaCha20 шифрует данные. HMAC-SHA256 проверяет целостность.",
         accent=ACCENT)
add_card(slide, 0.75, 3.95, 5.85, 1.9,
         "Потоки",
         "QRunnable и QThreadPool позволяют не блокировать интерфейс.",
         accent=GREEN)
add_card(slide, 6.75, 3.95, 5.85, 1.9,
         "Секреты",
         "Мастер-пароль не сохраняется. Экспортированные пароли шифруются.",
         accent=GREEN)

# 5
slide = prs.slides.add_slide(prs.slide_layouts[6])
set_bg(slide)
add_title(slide, "Слайд 5", "Технологии и контрольные точки")
columns = [
    ("Модуль", "Qt/C++", "КТ"),
    ("Интерфейс", "Widgets, события", "1.1, 2.2"),
    ("Таблица", "Model/View", "1.2"),
    ("Графика", "QPainter, Animation", "2.1, 2.3"),
    ("Данные", "QThreadPool, SQLite, Files", "3.1–3.3"),
    ("Сеть / форматы", "HTTP, UDP, JSON, XML", "4.1, 4.2"),
    ("Сборка", "CMake, deploy", "5.1, 5.2"),
]
table = slide.shapes.add_table(len(columns), 3, Inches(0.75), Inches(1.75),
                               Inches(11.85), Inches(4.85)).table
table.columns[0].width = Inches(3.2)
table.columns[1].width = Inches(5.7)
table.columns[2].width = Inches(2.95)
for r, row in enumerate(columns):
    for c, value in enumerate(row):
        cell = table.cell(r, c)
        cell.text = value
        cell.fill.solid()
        cell.fill.fore_color.rgb = PANEL if r == 0 else CARD
        cell.margin_left = Inches(0.14)
        cell.margin_right = Inches(0.14)
        cell.margin_top = Inches(0.08)
        cell.margin_bottom = Inches(0.08)
        p = cell.text_frame.paragraphs[0]
        p.font.name = "Arial"
        p.font.size = Pt(16 if r else 17)
        p.font.bold = r == 0
        p.font.color.rgb = ACCENT if r == 0 else TEXT

# 6
slide = prs.slides.add_slide(prs.slide_layouts[6])
set_bg(slide)
add_title(slide, "Слайд 6", "Кроссплатформенность и релиз")

left = ROOT / "docs" / "screenshots" / "windows.png"
right = ROOT / "docs" / "screenshots" / "linux.png"
if left.exists():
    slide.shapes.add_picture(str(left), Inches(0.75), Inches(1.75),
                             width=Inches(5.75))
if right.exists():
    slide.shapes.add_picture(str(right), Inches(6.75), Inches(1.75),
                             width=Inches(5.75))
add_card(slide, 0.75, 5.55, 5.75, 1.1,
         "Windows",
         "Сборка ✅ · тесты 2/2 · запуск ✅",
         accent=GREEN, title_size=16, body_size=14)
add_card(slide, 6.75, 5.55, 5.75, 1.1,
         "Linux",
         "Сборка ✅ · тесты 2/2 · запуск ✅",
         accent=GREEN, title_size=16, body_size=14)

# 7
slide = prs.slides.add_slide(prs.slide_layouts[6])
set_bg(slide)
add_title(slide, "Слайд 7", "Демонстрация и вывод")
add_bullets(slide, [
    "Запуск Windows и Linux-дистрибутивов.",
    "Создание и редактирование записи.",
    "Поиск, генерация и копирование пароля.",
    "Зашифрованный JSON/XML экспорт.",
    "HTTP и UDP.",
    "Тесты, deploy и Git-тег v1.0.",
], 0.95, 1.75, 7.0, 4.8, size=20)
add_card(slide, 8.25, 1.75, 4.35, 3.25,
         "Вывод",
         "Проект закрывает КТ-1.1–КТ-6.5 и демонстрирует полный цикл Qt-разработки.",
         accent=GREEN, body_size=18)
add_card(slide, 8.25, 5.25, 4.35, 1.25,
         "Релиз",
         "README · CHANGELOG · tag v1.0",
         accent=ACCENT, title_size=16, body_size=14)

OUTPUT.parent.mkdir(parents=True, exist_ok=True)
prs.save(OUTPUT)
print(OUTPUT)
