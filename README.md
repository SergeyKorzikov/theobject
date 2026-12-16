# The Object

Одиночная игра о настоящем четырёхмерном пространстве: 13 разделов (L00–L12) и выход наружу.
Unreal Engine 4.27.2, C++, спецификация 0.6.

**Скачать игру для Mac Intel:** раздел [Releases](../../releases), файл `.dmg`. Как открыть и управление: [Build/Mac/README.txt](Build/Mac/README.txt).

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
| ветка `worlds` | уровни с рассчитанным светом (51 МБ) |

## Как собрать игру

Всё собирается на GitHub, свой Unreal Engine не нужен. Каждая работа запускается изменением одного файла в ветке `dev`:

1. `Tools/ci/mac/kit.txt` — набор исходников движка и игры для Mac (Linux, 3–7 мин). Нужен после изменений в `Source` или `Shaders`.
2. `Tools/ci/content.txt` — содержимое игры (Linux, 5–10 мин). Нужно после изменений в `SourceAssets`, `Data`, `Config`, `Shaders`, `TheObjectEditor`.
3. `Tools/ci/mac/build.txt` — компиляция, проверка и выпуск на Mac (1–7 мин). Строки: `all`; `test play views:0,5,13`; `ship v1.0.0`.

Нужен секрет `UE_REPO_TOKEN` с доступом к исходникам Unreal Engine. Минута Mac стоит из бесплатной квоты как десять минут Linux.

## Проверки ядра

```
g++ ... Tools/native/*.cpp Source/TO{Math4,World4,Sim,View}/Private/*.cpp -o to4tool
to4tool unit  .  ПАПКА_УРОВНЕЙ      независимые проверки математики, сечений, столкновений, звука, сохранений
to4tool app   .                     вся игра через тот же интерфейс, что и в движке
to4tool verify Data/Production/L05.json L05.o4w    прохождение и доказательство, что закрытый проход обойти нельзя
```

Что проверено, а что нет: [Docs/STATUS.md](Docs/STATUS.md).

Музыка принадлежит владельцу проекта: до его разрешения репозиторий остаётся закрытым.
