# Панель Waveshare для Home Assistant

- `esphome/waveshare-ha-panel.yaml` — основной конфиг ESPHome. Сущности Home Assistant и Yandex Pogoda заданы в `substitutions`, экран описан в `lvgl`.
- `esphome/panel_helpers.h` — форматирование показаний, перевод погодных условий, отсчёты до восхода и заката, автояркость.
- `README.md`, `README.ru.md` — настройка, прошивка и ожидаемое поведение подсветки. `designer/panel-designer-import.yaml` относится к LVGL Designer.
- При поиске исходников исключай все каталоги `.esphome/` — там локальные инструменты, копии для проверки и артефакты сборки.

## Плата

- Waveshare ESP32-S3-LCD-3.16, 16 МБ flash и 8 МБ PSRAM. Экран ST7701 с интерфейсом RGB565 имеет физическое разрешение 320 × 820. Макет LVGL рассчитан на 820 × 320 при текущем повороте 270°.
- GPIO0 используется для выбора ST7701 при инициализации, затем читается как кнопка BOOT. Подсветка управляется инвертированным PWM на GPIO6. При правке дисплея или кнопки учитывай эту последовательность. [Страница платы](https://www.waveshare.com/esp32-s3-lcd-3.16.htm) · [Документация Waveshare](https://www.waveshare.com/wiki/ESP32-S3-LCD-3.16)

## Проверка

- Из корня проекта запусти `esphome config esphome/waveshare-ha-panel.yaml`. Нужен ESPHome 2026.11.0 или новее и локальный `secrets.yaml` рядом с основным YAML. Для проверки изменений C++ используй `esphome compile esphome/waveshare-ha-panel.yaml`.
