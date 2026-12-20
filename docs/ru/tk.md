# Страницы на Tcl

[In English](../en/tk.md)

Страницу dgx-ui можно написать скриптом на Tcl, теми словами, которыми Tk делает свои виджеты: `row`, `column`,
`label`, `button`, `checkbutton`, `scale`, `radiobutton`, `progressbar`, `toplevel`. Интерпретатор — из DGX: скрипт
компилируется при сборке прошивки, опечатка в команде или параметре останавливает сборку на своей строке, а модуль
выполняется из флеш-памяти в цикле dgx-ui. Вся программа на C тогда — один вызов.

На этой странице — термостат, написанный так, затем каждая команда, как значение виджета попадает в скрипт и обратно,
вторая страница поверх первой, страница построителя, которой управляет скрипт, и сколько всё это стоит. Сам язык —
что из Tcl 8.6 есть, а чего нет — описан в DGX:
[Скрипты на Tcl](https://github.com/jef-sure/esp32-component-dgx/blob/main/docs/tcl-ru.md).

## Термостат

![Термостат: регулятор желаемой температуры, внутри него температура в комнате, под ним Heating и переключатель Heat](../images/example-thermostat.png)

Регулятор желаемой температуры: палец поворачивает его, его кнопки - и + меняют её на шаг; внутри — температура в
комнате; под ним — что делает отопление, и переключатель Heat. `main/thermostat.tcl`:

```tcl
set wanted 220   ;# tenths of a degree: the dial shows it, the finger and its - and + set it
set room 215     ;# the room's, from a sensor or from the net
set heat 1       ;# the switch Heat

# "21.5°" of tenths of a degree
proc degrees {tenths} {
    format "%s%d.%d°" [expr {$tenths < 0 ? "-" : ""}] [expr {abs($tenths) / 10}] [expr {abs($tenths) % 10}]
}

# what the heating does
proc heating {} {
    global room wanted heat
    expr {!$heat ? "Off" : $room < $wanted ? "Heating" : "Idle"}
}

# the dial moved: its value the last word
proc wanted_changed {value} {
    .wanted configure -text [degrees $value]
    .state configure -text [heating]
}

column -pad 12 -gap 8 {
    scale -look dial -variable wanted -from 100 -to 300 -resolution 5 -command wanted_changed -column -rest -pad 6 {
        box -rest
        label -style small -text Room
        label .room -style mid -text [degrees $room]
        label -style small -text wanted
        label .wanted -look wanted -style centre -text [degrees $wanted]
        box -rest
    }
    row -gap 4 -height 40 {
        label .state -style text -text [heating] -rest -stretch
        label -text Heat -width 44 -stretch
        checkbutton -variable heat -width 72 -height 40
    }
}

# every second: the room's temperature, and what the heating does
while 1 {
    .room configure -text [degrees $room]
    .state configure -text [heating]
    after next 1000
}
```

Скрипт выполняется один раз с первой строки. То, что он сделал до первой паузы, и есть страница: здесь колонка и всё в
ней, до `after next 1000` в цикле в конце. Дальше цикл dgx-ui рисует страницу, принимает касания и между проходами
выполняет скрипт по шагу: `while` просыпается раз в секунду и пишет две надписи, а `wanted_changed` выполняется
всякий раз, когда палец сдвинул регулятор.

`-look dial`, `-style small` и прочие называют облики и стили оформления страницы —
[`thermostat_look.json`](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.1.20/examples/thermostat/main/thermostat_look.json)
из примера thermostat, где та же страница сделана в построителе.

## Сборка

Команды Tcl dgx-ui собирает, только когда включён интерпретатор DGX. В `sdkconfig.defaults`:

```
CONFIG_DGX_ENABLE_TCL=y
CONFIG_FREERTOS_HZ=1000
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
```

Цикл dgx-ui выполняется в `app_main`, и скрипты в нём же: отрисовка страницы берёт до 3,4 КБ стека, а ESP-IDF по
умолчанию даёт 3,5 КБ. `main/CMakeLists.txt`:

```cmake
idf_component_register(SRCS "main.c")
dgx_fonts_scale(FIT 320 240 FRACTION)  # the page in points of a frame of 320 x 240, as large as the display lets it
dgx_ui_appearance(thermostat_look.json)
dgx_tcl_need(thermostat.tcl)           # the script compiled into dgx_asset_thermostat
dgx_font_need(thermostat_mid SIZE 26pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "-0123456789.°")
dgx_font_need(text SIZE 16pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-+")
dgx_font_need(small SIZE 13pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 ,.:%°-")
dgx_fonts_files()
```

`dgx_tcl_need()` компилирует скрипт с командами DGX и dgx-ui: `scale -lok dial` остановит сборку, назвав файл и
строку. У страницы на Tcl нет файла JSON, из которого `dgx_ui_texts()` берёт её тексты, поэтому шрифтам буквы
перечислены явно. `main/main.c`, дисплей и касание платы — от
[jef-sure/boards](https://github.com/jef-sure/esp32-component-boards):

```c
#include "boards_dgx_ui.h"
#include "dgx_assets.h"      /* dgx_asset_thermostat: thermostat.tcl, compiled when the program is built */
#include "dgx_fonts.h"       /* DGX_FONTS_SCALE16: the scale its fonts in pt were made at on this display */
#include "thermostat_look.h" /* made from thermostat_look.json: thermostat_look_appearance */

void app_main(void)
{
    /* the loop of dgx-ui on the display of the board, with its touch: it makes the interpreter, runs the script, and
       the widgets the script makes at its first step are the page */
    board_dgx_ui_run(&(dgx_ui_run_t){.appearance  = &thermostat_look_appearance,
                                     .unit16      = DGX_FONTS_SCALE16,
                                     .module      = dgx_asset_thermostat,
                                     .module_size = dgx_asset_thermostat_size});
}
```

С `module` и без `page` [`dgx_ui_run()`](api.md#dgx_ui_runh) сам делает интерпретатор в 16 КБ общей кучи (больше
просит `module_kb`), добавляет в него команды dgx-ui, загружает модуль и запускает его, а когда цикл кончается,
освобождает всё это. Если модуль не загрузился или не сделал страницы, об этом сказано в журнале, и ничего не
выполняется.

Программа идёт и на компьютере, в окне с дисплеем платы: выберите плату `host` скриптом `board_select.py` из boards,
как сказано в [примерах](../../examples/README.md).

## Команды

| Команда | В Tk | Что делает |
| ------- | ---- | ---------- |
| `row`, `column` | `frame` с `pack -side left` или `top` | контейнер, который кладёт вложенные виджеты в ряд или в колонку; они делаются в его теле, последнем слове |
| `box` | `frame` | контейнер без направления; `-row` или `-column` велят ему класть вложенные так |
| `label` | `label` | текст, `-text` |
| `button` | `button` | кнопка: `-text`, `-image` (картинка из таблицы программы), `-command` выполняется на каждый щелчок, `-repeat` — снова и снова, пока её держат |
| `checkbutton` | `checkbutton` | переключатель: его `-variable` 0 или 1 |
| `scale` | `scale` | ползунок: его `-variable` от `-from` до `-to` (от 0 до 100) с шагом `-resolution`; с `-look`, облик которого сам управляет виджетом, `ring_dial`, — регулятор, и в его теле лежат виджеты |
| `radiobutton` | `radiobutton` | одна из группы с общей `-variable`: её `-value`, `-text` |
| `progressbar` | `ttk::progressbar` | значение, которое только показывается, пальцем не двигается: его `-variable` от `-from` до `-to`, полоса или, по `-look`, кольцо, и в его теле лежат виджеты |
| `chart` | нет | график значений скрипта с осями и легендой: `-count`, `-series`, `-mode`; `push` и `clear` (ниже) |
| `toplevel` | `toplevel` | своя страница, не видна до `wm deiconify` |
| `destroy` | `destroy` | виджет и всё, что в нём, убраны, их пути тоже |
| `page` | | страница JSON из построителя, загруженная так же, как dgx-ui грузит страницу |

Все команды, которые делают виджет, берут:

| Параметр | Что значит |
| -------- | ---------- |
| `-width`, `-height` | размер, в точках страницы или в процентах контейнера, `58%` |
| `-rest` | виджет занимает то, что осталось в контейнере по его направлению, пополам с другими `-rest` |
| `-stretch` | занимает весь контейнер поперёк |
| `-hidden`, `-disabled` | не виден; виден, но пальцем не управляется |
| `-style`, `-look` | стиль и облик оформления, по их именам |
| `-in` | контейнер, в который он ляжет, по его пути, вместо того, чьё тело выполняется |
| `-id` | вместо нового виджета берётся виджет с этим `"id"` страницы, загруженной `page` |

Контейнер берёт `-pad`, поле вокруг вложенных, `-gap`, промежуток между ними, а колонка — `-scroll`, если она может
быть выше контейнера и её двигает палец.

## Пути, значения и вызовы

У виджета, к которому скрипт потом обращается, есть путь, его первое слово, `.room`. Путь становится командой виджета:

| Подкоманда | У кого | Что делает |
| ---------- | ------ | ---------- |
| `configure` | у всех | пишет параметры, те же, с которыми виджет делали: `.room configure -text 22.0°` |
| `cget -text` | `label` | его текст |
| `invoke` | `button` | выполняет её `-command`, как щелчок |
| `get`, `set` | `scale` | его значение |
| `select` | `radiobutton` | выбирает её |

`-variable` виджета — глобальная переменная скрипта, целое число. Скрипт пишет её, и виджет показывает её на
следующем проходе; палец пишет её, и выполняется `-command` виджета. Одну переменную могут показывать несколько
виджетов: так делают кнопки одной группы `radiobutton`. `-command` у `button`, `checkbutton` и `radiobutton` — скрипт;
у `scale` — команда с первыми словами, к которым значение добавляется последним словом, как в Tk:
`-command wanted_changed` вызывает `wanted_changed 225`.

Время у скрипта своё: `after 900` приостанавливает только тот скрипт, который его вызвал, `after next 1000` держит шаг
в секунду от прошлого срока, а цикл dgx-ui спит до ближайшего из сроков виджетов и скриптов.

## Вторая страница

![Меню: шесть плиток в два ряда, Clock, Light, Climate, Music, Timer, Settings](../images/example-menu.png)

`toplevel` делает свою страницу; её тело делает её виджеты, и она не видна, пока `wm deiconify` не откроет её поверх
нижней. `wm withdraw` закрывает её, как клавиша «назад». Процедура делает составной элемент из нескольких виджетов:

```tcl
set ceiling 1         ;# the switch Ceiling, 0 or 1
set ceiling_level 70  ;# the slider, 0 to 100 in steps of 5

toplevel .light {
    column {
        row -look bar -height 40 {
            button -look back -style title -text < -width 48 -height 40 -command {wm withdraw .light}
            label -style title -text Light -rest -stretch
        }
        column -rest -pad 12 -gap 6 {
            row -height 40 {
                label -text Ceiling -rest -stretch
                checkbutton -variable ceiling -width 80 -height 40
            }
            scale -variable ceiling_level -to 100 -resolution 5 -width 100% -height 32
        }
    }
}

# a tile: its picture, a button that runs command, over its name
proc tile {name image {command {}}} {
    column -rest -gap 2 {
        button -look tile -image $image -rest -stretch -command $command
        label -style centre -text $name
    }
}

column -pad 8 -gap 8 {
    row -rest -gap 8 {
        tile Clock clock
        tile Light light {wm deiconify .light}
        tile Climate climate
    }
    row -rest -gap 8 {
        tile Music music
        tile Timer timer
        tile Settings settings
    }
}
```

Картинки, которые называет `-image`, — программы: таблица имён и картинок, её дают `pictures` и `picture_count` в
`dgx_ui_run_t`.

## График

В Tk графика нет; в dgx-ui он есть, и в Tcl это команда `chart`. Скрипт задаёт ряды и добавляет их значения; график
хранит их сам, `-count` мест в каждом ряду. Это график из примера Dashboard, мощность за последнюю минуту:

```tcl
chart .graph -rest -count 60 -mode sweep -series {{-name Power -kind line -area 1 -decimals 1}}

while 1 {
    after next 1000
    .graph push [list [expr {$watts / 100}]]   ;# tenths of a kW, written as 1.8 by -decimals 1
}
```

Каждый ряд — список параметров: `-name` — его имя в легенде; `-kind` — `line`, `curve` или `bars`; `-area 1` —
закрасить область под линией; `-right 1` — шкала справа; `-hidden 1`; `-decimals` и `-unit` — как пишутся подписи его
шкалы. Рядов до четырёх; `push` принимает список из значения для каждого, `{}` там, где значения нет. `-mode shift`
ставит новое значение справа и сдвигает остальные влево; `-mode sweep` пишет слева направо и снова по кругу,
оставляя пустым место после нового, и перерисовываются только столбцы рядом с новым значением. `-step 6` рисует линию
сетки и деление нижней оси на каждом шестом месте; `-from` и `-to` закрепляют левую шкалу, иначе она находится по
значениям. `clear` очищает всё.

Цвета, оси, легенда и шрифт — дело облика, `chart` из внешнего вида:

```json
"chart": {"draw": "chart", "params": {"paper": null, "field": "paper", "grid": "fill", "axis": "border", "ink": "dim",
                                      "color1": "accent", "color2": "ink", "color3": "dim", "color4": "border",
                                      "axes": ["left", "bottom"], "legend": "none", "width": 2, "area": 72, "soft": true,
                                      "font": "small"}}
```

## Страница построителя в скрипте

Построитель страниц пишет страницу в JSON. Скрипт может загрузить её как есть и управлять её виджетами так же, как
своими: `dgx_ui_tcl_page()` из CMake делает из страницы процедуру Tcl с именем её файла, которая загружает её и берёт
каждый виджет с `"id"` под путём из этого id. Значение страницы тогда — переменная с этим именем, обработчик страницы —
процедура с этим именем, которой значение передаётся последним словом:

```cmake
dgx_ui_tcl_page(thermostat.json APPEARANCE thermostat_look.json)
dgx_tcl_need(${thermostat_tcl_page} code.tcl)  # dgx_asset_thermostat: the procedure first, then the script
```

```tcl
set wanted 220
proc wanted_changed {value} {
    .wanted_text configure -text [degrees $value]
}
thermostat                                     ;# the page loaded, its widgets of ids taken up: .wanted_text, .room
.wanted_text configure -text [degrees $wanted]
```

Так внешний вид страницы рисуется в построителе, а её логика пишется на Tcl вместо C. Вызовы `page` и `-id`, которые
делает процедура, описаны в [API](api.md#dgx_ui_tclh).

График страницы процедура оставляет скрипту: сколько мест у его значений, знает только скрипт. Об этом она говорит в
комментарии. После процедуры скрипт берёт график и добавляет значения:

```tcl
dashboard                                      ;# the page of the Dashboard example loaded
chart .graph -id graph -count 60 -mode sweep   ;# its chart, the page's series, sixty places
.graph push [list 18]
```

## Программа со своим интерпретатором

Программа, у которой свой интерпретатор со своими командами на C, отдаёт его циклу в `tcl` вместо `module`: начинает
в нём команды dgx-ui вызовом `dgx_ui_tcl_begin()` без дерева и без оформления, их даёт цикл, и до `dgx_tcl_init()`
ставит `queue` своей конфигурации из `dgx_ui_tcl_queue()`, чтобы событие с вывода сразу будило цикл. Вызовы описаны
в [API](api.md#dgx_ui_tclh).

## Сколько это стоит

- Программа без `CONFIG_DGX_ENABLE_TCL` не несёт ничего из этого. С ним в прошивке остаются только команды, которые
  зовут её скрипты.
- Каждый виджет скрипта живёт в своей памяти: её берёт `malloc()`, когда скрипт делает виджет, и освобождают, когда
  виджет убран или цикл кончился; страница JSON, загруженная `page`, — до конца цикла.
- Скрипт выполняет 1000 шагов за оборот цикла, `DGX_UI_RUN_TCL_STEPS`, а в первый, который делает страницу, — до
  100000.

## Чем это не Tk

- Нет `pack` и `grid`: виджет ложится в контейнер, чьё тело его делает, или в тот, что назван `-in`, а контейнер
  раскладывает его по `-width`, `-height`, `-rest` и `-stretch`.
- `-variable` хранит целое число. Температура хранится в десятых долях, как выше, а текстом её пишет скрипт.
- Цвета, шрифты и то, как виджет нарисован, — не параметры виджета: это оформление, его называют `-style` и `-look`.
- Нет `bind`, `canvas` и `entry`; виджет своего вида программа делает на C.
