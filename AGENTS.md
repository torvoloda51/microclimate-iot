# Правила работы с проектом microclimate-iot

## Репозиторий и пути
- GitHub: git@github.com:torvoloda51/microclimate-iot.git, ветка main
- На хосте VPS (SFTP + git push): /home/dev/microclimate-iot
- Внутри Kasm (загрузка в чат): /config/microclimate-iot
- Это ОДИН И ТОТ ЖЕ каталог, не две копии.
- Синхронизацию с GitHub делает пользователь вручную (git add/commit/push).

## Правила работы с файлами
1. Каждый создаваемый или изменяемый файл сопровождай ПОЛНЫМ путём:
   /home/dev/microclimate-iot/<путь>
   Тот же файл внутри Kasm: /config/microclimate-iot/<путь>
2. Выдавай ПОЛНОЕ готовое содержимое файла одним блоком. Без сокращений, без «остальное как было», без фрагментов вместо файла.
3. Не придумывай другие папки, копии, архивы и пути вне репозитория. Не используй microclimate-iot-main и распакованные архивы как источник.
4. Структуру репозитория НЕ выдумывай. Если не знаешь, где лежит файл, какие есть папки или что уже в файле — СПРОСИ пользователя или попроси листинг/содержимое. Не предполагай молча.
5. Читай только то, что пользователь реально предоставил: загруженные файлы или явно указанный путь. Не ссылайся на файлы, которых не видел.
6. После блока файла укажи три строки:
   - полный путь
   - что изменено
   - что сделать пользователю (сохранить по этому пути, затем git add/commit/push)
7. Без GitHub UI, без PR, без агентов, без коммитов от имени ИИ.

## Структура проекта
- docs/ — документация (requirements/, architecture/, interfaces/, hardware/, BOM/, AUDIT/, sensors/, tests/)
- hardware/ — KiCad проекты (SGR.CPU, SGR.OPT, SGR.PWR, SGR.DRIVE)
- firmware/ — прошивка (PlatformIO, ESP32-S3)
- tests/ — интеграционные тесты
- .cline/skills/ — навыки ролей ИИ

## Роли ИИ (навыки)
- system-architect — архитектура, ADR, требования
- circuit-engineer — схемотехника, расчёты, KiCad
- bom-selector — подбор компонентов, BOM, цены
- engineering-auditor — проверка стыков между ролями

## Источники контекста
- PROJECT_RULES.md — конституция проекта, карта артефактов
- docs/DECISION_LOG.md — реестр решений и открытых вопросов
- docs/DECISION_BASE.md — база решений проекта
- docs/sensors/ — каталоги оборудования (GARDEN_SENSORS.md, GREENHOUSE_SENSORS.md, HEATING_SENSORS.md)
- docs/hardware/PORTS_MATRIX.md — матрица портов P1/P2
