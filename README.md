# The Object

Одиночная игра о настоящем четырёхмерном пространстве: 13 разделов (L00–L12) и выход наружу.
Unreal Engine 4.27.2, C++, спецификация 0.6.

**Скачать:** раздел [Releases](../../releases).

- Mac Intel — файл `.dmg`, как открыть и управление: [Build/Mac/README.txt](Build/Mac/README.txt)
- Windows 10 и 11 — файл `-Windows.zip`, как открыть и управление: [Build/Windows/README.txt](Build/Windows/README.txt)

## Что где лежит

| Папка | Содержание |
|---|---|
| `Source/TOMath4`, `TOWorld4`, `TOSim`, `TOView` | ядро без зависимости от движка: математика R⁴, сечения, столкновения, головоломки, карта, меню, звук, сохранения |
| `Source/TheObject` | модуль Unreal: показывает то, что описало ядро |
| `Source/TheObjectEditor` | команда `TOContent`: собирает текстуры, материалы, звуки и модели из `SourceAssets` |
| `Data/Production` | описания 13 уровней и места снаружи |
| `SourceAssets` | исходники содержимого, `LICENSES.csv`: источник, автор, лицензия и контрольная сумма каждого файла |
| `Tools/authoring`, `Tools/native` | построение уровней, расчёт света в R⁴, проверки |
| `Tools/ci`, `.github/workflows` | сборка на GitHub |
| ветка `worlds` | уровни с рассчитанным светом и графы мест (55 МБ) |

## Как собрать игру

Всё собирается на GitHub, свой Unreal Engine не нужен. Каждая работа запускается изменением одного файла в ветке `dev`:

1. `Tools/ci/mac/kit.txt` — набор исходников движка и игры для Mac (Linux, 3–7 мин). Нужен после изменений в `Source` или `Shaders`.
2. `Tools/ci/content.txt` — содержимое игры для обеих систем (Linux, 10–40 мин). Нужно после изменений в `SourceAssets`, `Data`, `Config`, `Shaders`, `TheObjectEditor`. Этапы `cook pak` — для Mac, `wincook winpak` — для Windows. Шейдеры Direct3D компилирует программа для Windows, запущенная через Wine.
3. `Tools/ci/mac/build.txt` — компиляция, проверка и упаковка для Mac (8–20 мин). Строки: `all`; `test play views:0,5,13`; `pack v0.10.1`.
4. `Tools/ci/win/build.txt` — то же для Windows. Строки: `compile game`; `app`; `test play views:0,3 start`; `pack v0.10.1`.
5. `Tools/ci/publish.txt` — публикация упакованных игр в Releases. Это делает владелец: открыть файл на сайте GitHub, убрать `# ` перед `publish v0.10.1` и сохранить. Упакованные игры хранятся неделю.

Номер версии стоит в трёх местах: `Source/TOView/Private/TO4Version.h`, `Config/DefaultGame.ini`, `Tools/ci/release_notes.md`.

Нужен секрет `UE_REPO_TOKEN` с доступом к исходникам Unreal Engine. Минута Mac стоит из бесплатной квоты как десять минут Linux, минута Windows — как две. Промежуточные результаты лежат в кэше GitHub и пропадают, если неделю ими не пользоваться; `Tools/ci/stores.txt` удаляет лишние и продлевает нужные.

## Проверки ядра

```
g++ ... Tools/native/*.cpp Source/TO{Math4,World4,Sim,View}/Private/*.cpp -o to4tool
to4tool unit  .  ПАПКА_УРОВНЕЙ      независимые проверки математики, сечений, столкновений, звука, сохранений
to4tool app   .                     вся игра через тот же интерфейс, что и в движке
to4tool hands .                     вся игра одними клавишами и мышью, по тому, что видно на экране
to4tool lost  .  ПАПКА_УРОВНЕЙ      растерянные игроки: бродят наугад, потом просят подсказку
to4tool nav   .  ПАПКА_УРОВНЕЙ      граф мест, по которому подсказка находит путь (файлы .nav)
to4tool verify Data/Production/L05.json L05.o4w    прохождение и доказательство, что закрытый проход обойти нельзя
```

Что проверено, а что нет: [Docs/STATUS.md](Docs/STATUS.md).

Музыка принадлежит владельцу проекта: до его разрешения репозиторий остаётся закрытым.
