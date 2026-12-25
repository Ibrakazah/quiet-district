# Сборка под Linux

Проект собирали только на Mac. На Linux его ещё никто не запускал, возможны ошибки.

Нужно: Unreal Engine 5.9 для Linux, видеокарта с Vulkan, желательно 32 ГБ памяти и 100-150 ГБ места.

Уже сделано: Linux добавлен в TargetPlatforms, в Config/DefaultEngine.ini включён Vulkan SM6.

Сборка (UE = папка с Unreal, запускать из папки проекта):

    "$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PWD/QuietDistrict.uproject" -platform=Linux -clientconfig=Development -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="$PWD/Dist" -map=/Game/Maps/City -unattended -utf8

Готовая игра появится в Dist.

## Подсказки для ИИ
- Сначала прочитать README.md. Скрипты в Tools написаны под Mac (пути, UnrealEditor-Cmd), их нужно поправить.
- Игра: Source/QuietDistrict/Core (чистый C++), оболочка Unreal: Source/QuietDistrict/Game.
- Код материалов: Tools/shaders/*.hlsl, сборка: Tools/build_materials.py. Готовые материалы уже лежат в Content/Mat, пересобирать их нужно только после правок.
- Исходников моделей и картинок (SourceAssets целиком, City) здесь нет: в Content всё уже импортировано.
- Геймплей и карту не менять. В конце запустить игру и проверить глазами: серые или чёрные поверхности значат, что сломались шейдеры.

## Важно
В самом репозитории нет папки Content (карта, модели, текстуры, звук). Полный проект лежит в архиве на странице Releases: скачивать надо его.
