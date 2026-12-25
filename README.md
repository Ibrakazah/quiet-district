# Тихий квартал на Unreal 5.9

Исходники игры на Godot лежат в `parkour-city/godot`, подробные заметки по переносу в `parkour-city/unreal/notes`.

## Как собирается содержимое
Скрипты в `Tools/`, все запускаются без окна через `Import.uproject` (в нём нет кода на C++, поэтому лицензия Xcode не нужна):

    "/Users/Shared/Epic Games/UE_5.9/Engine/Binaries/Mac/UnrealEditor-Cmd" "$PWD/Import.uproject" -run=pythonscript -script="$PWD/Tools/ИМЯ.py" -unattended -nullrhi -nosplash -nosound -stdout -FullStdOutLogOutput

1. `python3 Tools/prep.py <godot> SourceAssets` и `python3 Tools/prep_props.py <godot> SourceAssets`: готовят файлы из Godot.
2. `import_city.py`: 870 сеток города и 7 сеток столкновений.
3. `import_textures.py`: картинки, машины, деревья.
4. `python3 Tools/check_shaders.py`: разбор кода материалов (`Tools/shaders/*.hlsl`), потом `build_materials.py`.
5. Убрать старый `Content/Maps/City.umap`, потом `build_level.py`.
6. Люди: `import_people_tex.py`, `python3 Tools/make_fist.py`, `import_people.py` (материалы им раздаёт `build_materials.py`).
7. `import_sounds.py` (звуки из `SourceAssets/sfx`) и `build_fx.py` (кровь, искры).
8. `python3 Tools/heights.py`, потом `check_level.py`: сверка уровня с исходной картой.

## Что важно знать
- Вся математика материалов идёт в метрах и осях Godot, перевод осей в `build_level.py` (P, XF).
- Шейдерам нужен Metal Toolchain (`xcodebuild -downloadComponent MetalToolchain`).
- После загрузки уровня без окна сетки собираются в фоне: сначала `get_num_triangles` у каждой, потом лучи, иначе лучи проходят насквозь.
- Свет в далёких окнах из Godot не перенесён нарочно: свет будет только в домах, куда можно войти.

## Код
- `Source/QuietDistrict/Core`: вся игра на чистом C++ без Unreal, в метрах и осях Godot. `Parkour` (паркур), `Hero` (камера, тело, бой), `Foe` (заражённые), `Ragdoll` (падение тел), `Nav` (пути), `Town` (город целиком: шум, ночь, ультрафиолет, подкрепления), `TriWorld` (столкновения), `Rig` (скелет и движения).
- `Source/QuietDistrict/Game`: тонкая оболочка Unreal. `QdHero` (ввод, руки, ноги), `QdCity` (заражённые, брызги, звук, свет по часам, интерфейс), `QdData` (чтение `Content/Data`).
- `Content/Data`: `collision.bin` (`python3 Tools/bake_collision.py`), `people.bin/json`, `meta.json`, `nav.bin` (Godot: `-s Tools/bake_nav.gd -- путь/nav.bin`).
- Сборка: `Tools/build.sh`. Проверки без Unreal: `Tests/run.sh` (паркур, 161 отрезок маршрутов), `Tests/town.sh` (заражённые и бой).
- Ключи игры для проверок: `-qdroute=m3` (бот бежит маршрут), `-qdfoes` (с заражёнными), `-qdfight` (бой со всеми видами), `-qdhour=22`, `-qdshots=папка -qdevery=1 -qdmax=20` (снимки и выход), `-qdquiet` (не забирать мышь).

## Приложение и проверки без окна
- `Tools/package.sh` собирает `Dist/Mac/QuietDistrict.app` (1–2 минуты). Копия для игры: `parkour-city/build/Тихий квартал (Unreal).app`.
- `Tools/film.sh СЕК папка ШИР ВЫС ключи…` гоняет готовую игру без окна. С окном на компьютере пользователя не запускать.
- `-qdquality=0|1|2`: быстро, средне, красиво. На 3024×1964 (M5): 8,3, 14,1 и 31,8 мс на кадр. `-qdmenu` открывает меню.
- Меню по Esc: `Game/QdMenu.*`, настройки лежат в `Saved/settings.txt`.

## Город, вещи и жилые дома
- Город строится из `City/`: `Tools/make_city.sh` (Blender, столкновения, карта путей), затем без окна `import_city.py`, `build_materials.py`, `build_level.py`. Перед `build_level.py` убрать старый `Content/Maps/City.umap`.
- Ящики и мелочь: `Tools/make_loot.py` (Blender), затем `Tools/import_loot.py`. Расстановка и рецепты в `Source/QuietDistrict/Core/Loot.cpp`.
- Клавиши: F взять, держать F обыскать; Tab рюкзак и сборка; H аптечка. В пяти жилых домах безопасно, вечером там можно спать до утра.
- Снимки без окна: `-qdat=x,y,z,поворот,наклон`, `-qdbox=номер`, `-qddo=use|heal|bag|make0..4`.
- Бригада Grok: `python3 Tools/crew.py задачи.json сколько_сразу`. Каждая задача в своей копии `.crew/`, правки оттуда переносятся только после проверки.

- Всё подряд (код, импорт, материалы, уровень, приложение): `Tools/all.sh`, ход в `.crew/all/ход.txt`. Перед каждым шагом ждёт, пока закроют игру.
- Кадры движений без Unreal: `Tools/poses/film.sh сцена имя вид шаг кадров столбцов` → `.crew/film/имя.jpg`.

## Проверки ядра
- `Tests/run.sh` лазание по городу, `Tests/town.sh` заражённые и бой, `Tests/one.sh имя` одна тема: combat, guard, hunter, spitter, screamer, loot, sleep, home, fuzz (случайная игра), crowd. Общая заготовка `Tests/kit.h`, образец внизу файла.
- Рой Grok держит 40 задач сразу (около 9 ГБ), дольше всего идут 10 минут. Порядок, который сработал: рецензенты по темам, по два независимых правщика на часть игры, слияние вручную, потом новые рецензенты против самих правок (они нашли больше десятка свежих ошибок).
