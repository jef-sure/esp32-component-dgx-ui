# dgx-ui

*[In English: README.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/README.md)*

dgx-ui — лёгкая библиотека графического интерфейса для дисплеев на чипах ESP32, компонент ESP-IDF на
[DGX](https://github.com/jef-sure/esp32-component-dgx). Кадрового буфера у неё нет: виджеты рисуются прямо на
дисплей. Виджет занимает 28 байт<!-- sizeof dgx_ui_node_t --> ОЗУ и 60 байт<!-- sizeof dgx_ui_widget_t --> флеша, а сама библиотека добавляет к программе около 10 КБ
кода.

- Виджеты: надписи, кнопки, переключатели, флажки, радиокнопки, ползунки, кнопки +/−, списки, выпадающие списки,
  поля ввода с экранной клавиатурой, шкалы и круговой регулятор, графики с осями и легендой, картинки, значки,
  рукописный текст.
- Раскладка строками и столбцами, в логических пикселях или процентах; страница масштабируется под размер дисплея.
  Прокручиваемые контейнеры, всплывающие окна, стопка страниц с кнопкой «назад» и переходами сдвигом.
- Ввод с сенсорного экрана, кнопок платы, энкодера или геймпада, с фокусом клавиатуры.
- Частичная перерисовка: рисуется только изменившееся, каждый пиксель один раз, поэтому значения на SPI-дисплее не
  мерцают.
- Обновление из любых задач: другие задачи и прерывания шлют значения сообщениями в очередь задачи интерфейса.
- Страницы и темы оформления в JSON, их делают в визуальном редакторе страниц в браузере. Ночной режим — вторая
  таблица цветов.
- Страницы на Tcl, командами в духе Tk.

![Значение в рамке, под ним часы и подпись](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/first.png)
![Экран настроек: ползунок, два переключателя, значок, две кнопки](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/settings.png)

Снимки экрана на этих страницах нарисовала сама dgx-ui на виртуальном экране DGX на компьютере.

## Железо

dgx-ui рисует через DGX и работает там же, где DGX. DGX написана для всех чипов ESP32, которые поддерживает ESP-IDF,
и работала на платах с ESP32, ESP32-C3, ESP32-S3 и ESP32-P4; у неё есть драйверы большинства распространённых
контроллеров дисплеев на SPI, QSPI, I2C, 8-битной параллельной шине (I80), параллельном RGB и MIPI-DSI:
[Чипы](https://github.com/jef-sure/esp32-component-dgx/blob/main/README-ru.md#чипы). dgx-ui рисует на цветных дисплеях в 16,
18 и 24 бита на пиксель и на монохромных в 1 бит. Касание даёт [DGX-DI](https://github.com/jef-sure/esp32-component-dgx-di).

Примеры работают на CYD, «Cheap Yellow Display» ESP32-2432S028R (ESP32 и ILI9341 320×240 на SPI), и в окне на
компьютере. [boards](https://github.com/jef-sure/esp32-component-boards) одной строкой настраивает дисплей и касание
известной ей платы.

## Быстрый старт

Самый короткий путь — [руководство для начинающих](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/beginners-guide.md): часы на плате с пустой папки,
страница делается в редакторе страниц.

Чтобы подключить dgx-ui к проекту, в `main/idf_component.yml`:

```yaml
dependencies:
  jef-sure/dgx-ui: "^0.2.1"
```

или `idf.py add-dependency "jef-sure/dgx-ui^0.2.1"`, который сам пишет эту строку. Нужны ESP-IDF 5.2 или новее и
DGX 0.13.5 или новее из ветки 0.13; менеджер компонентов сам возьмёт DGX из реестра.

Цикл интерфейса работает в задаче `app_main`. Отрисовка страницы занимает до 3,4 КБ её стека, а ESP-IDF по умолчанию
даёт 3,5 КБ, поэтому стек увеличивают в `sdkconfig.defaults`, там же, где включают драйвер дисплея DGX
([С чего начать в DGX](https://github.com/jef-sure/esp32-component-dgx/blob/main/README-ru.md#с-чего-начать)):

```
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
```

Плата, которую настраивает boards, получает и то и другое от boards.

Самая маленькая программа: надпись с показанием CO2, которое раз в секунду присылает другая задача. `read_co2()` и
`display_init()` пишете вы: чтение датчика и экран DGX вашего дисплея.
[examples/hello](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/hello/main/main.c) настраивает дисплей вручную, boards делает это одной строкой.

```c
#include "dgx_ui_post.h"
#include "dgx_ui_run.h"
#include "dgx_ui_text.h"
#include "fonts/DejaVuSansBook32.h" /* a font DGX ships */

enum { MSG_CO2 = 1 };
typedef struct { int16_t ppm; } co2_t;
DGX_UI_MESSAGE(co2, MSG_CO2, co2_t) /* defines msg_post_co2() and msg_decode_co2() */

/* the label's message handler: it takes its value from the message */
static bool co2_take(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    co2_t c;
    if (msg_decode_co2(msg, &c) == ESP_OK) dgx_ui_text_printf(ui, i, "CO2 %d ppm", c.ppm);
    return false;
}

/* the label's text: a font, a buffer and a text box over them */
static const dgx_ui_font_variant_t font     = {.font = &DejaVuSansBook32};
static const dgx_ui_text_style_t   co2_style = {.fonts = &font, .count = 1};
static char                        co2_buf[16];
static dgx_ui_textbox_t            co2_box;

/* the widgets are constants in flash; the page function adds them to the tree */
static const dgx_ui_widget_t root_w = {.kind = DGX_UI_BOX, .flags = DGX_UI_COLUMN, .pad = 4};
static const dgx_ui_widget_t co2_w  = {.kind = DGX_UI_LABEL, .text = &co2_box, .take = co2_take};

static int page_add(dgx_ui_t *ui, int parent)
{
    const int root = dgx_ui_add(ui, parent, &root_w);
    dgx_ui_add(ui, root, &co2_w);
    return root;
}

/* any task: post the value and go on, without waiting for the UI */
static void sensor_task(void *queue)
{
    for (;;) {
        const co2_t c = {.ppm = read_co2()};
        msg_post_co2(queue, &c);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* called once the page is on the screen: the sensor task gets the UI queue */
static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    xTaskCreate(sensor_task, "co2", 4096, queue, 4, NULL);
}

void app_main(void)
{
    dgx_screen_t  *scr      = display_init(); /* your DGX screen */
    const uint32_t colors[] = {dgx_screen_rgb(scr, 0, 0, 0), dgx_screen_rgb(scr, 220, 220, 220)}; /* background, foreground */
    dgx_ui_textbox_init(&co2_box, co2_buf, sizeof co2_buf, 1, &co2_style);
    /* the UI main loop: it sleeps while nothing changes and redraws only what changed */
    dgx_ui_run(&(dgx_ui_run_t){.scr = scr, .colors = colors, .color_count = 2, .page = page_add, .started = started});
}
```

`dgx_ui_run()` — главный цикл задачи, которой принадлежит дисплей: он забирает сообщения из очереди, перерисовывает
изменившееся и спит до следующего сообщения или таймера. Что он делает внутри и как написать такой цикл самому —
в [Как это устроено](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/how-it-works.md#деревом-владеет-одна-задача).

Шрифты, которые идут с DGX, как этот, готовы к работе. Сглаженному шрифту, который сборка делает из шрифта,
установленного на машине сборки, там нужны FreeType и fontconfig:
[Сглаженные буквы](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/cookbook.md#сглаженные-буквы).

Дальше — [Начало работы](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/getting-started.md): круглая шкала CO2, которую питает датчик SCD41, на плате или в
окне на компьютере.

## Примеры

Редактор страниц предлагает эти страницы как шаблоны для новой. Каждая — целый проект boards и dgx-ui, который
собирается как есть: страница, её тема оформления, шрифты и код программы.

| Страница | Пример |
| --- | --- |
| ![Пример «Часы»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-clock.png) | [Часы](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/clock/README.md): время крупными цифрами, дата и полоса, которая заполняется секундами |
| ![Пример «Часы из сети»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-clock_net.png) | [Часы из сети](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/clock_net/README.md): те же часы, время с сервера точного времени по Wi-Fi; сеть плате один раз передаёт телефон через [board-setup](https://components.espressif.com/components/jef-sure/board-setup) |
| ![Пример «Элементы управления»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-controls_page.png) | [Элементы управления](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/controls_page/README.md): переключатель, ползунок, кнопки +/− и выбор одного из трёх; каждый сообщает программе об изменении |
| ![Пример «Настройки»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-settings.png) | [Настройки](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/settings/README.md): список настроек, который прокручивается пальцем; значения хранятся во флеше и переживают перезапуск |
| ![Пример «Термостат»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-thermostat.png) | [Термостат](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/thermostat/README.md): круговой регулятор желаемой температуры, внутри — температура в комнате, в кольце − и + |
| ![Пример «Панель»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-dashboard.png) | [Панель](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/dashboard/README.md): четыре показания, у первого — график, который рисуется по столбцу |
| ![Пример «Меню со страницами»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-menu.png) | [Меню со страницами](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/menu/README.md): шесть кнопок с картинками; одна открывает вторую страницу, её кнопка < возвращает назад |
| ![Пример «Полосы»](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-bands.png) | [Полосы](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/bands/README.md): страница, где всё движется; она рисуется в памяти и отправляется полосами, без мерцания, а с одним буфером кадра и без разрывов |

Четыре программы на Tcl, без своего кода на C ([Страницы на Tcl](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/tk.md)):

![Пример tcl_aircon: синий регулятор на 22°, над ним температура в комнате; справа плитки Mode, Preset, Fan и Swing с иконками](https://raw.githubusercontent.com/jef-sure/esp32-component-dgx-ui/0.2.1/docs/images/example-tcl_aircon.png)

- [tcl_aircon](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_aircon/README.md) — пульт на картинке; он управляет сплит-кондиционером марки TCL по UART,
  вместо его модуля Wi-Fi;
- [tcl_hello](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_hello/README.md) — термостат одним скриптом, на теме оформления из dgx-ui; с него удобно начать;
- [tcl_look](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_look/README.md) — тот же скрипт со своими цветами, стилями и шрифтом;
- [tcl_page](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/tcl_page/README.md) — страница термостата нарисована в редакторе страниц, её логика в скрипте.

Ещё три программы, каждая для CYD и для окна на компьютере:

- [hello](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/hello/main/main.c) — надпись и число, которое раз в секунду присылает другая задача, шрифтами, которые
  идут с DGX; с неё начинают свой проект;
- [thin_paint](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/thin_paint/main/thin_paint.c) — значение, присланное задачей, и часы;
- [controls](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/examples/controls/main/controls.c) — кнопка с всплывающим окном, переключатель, выпадающий список, ползунок
  и два поля ввода, код и PIN звёздочками, которые правят на экранной клавиатуре DGX-DI; управление касанием и
  кнопками платы.

## Документация

| Страница | Что в ней |
| -------- | --------- |
| [Руководство для начинающих](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/beginners-guide.md) | часы на плате с пустой папки: страница сначала с ИИ-агентом, потом вручную; программа, Wi-Fi, страница настроек и датчик |
| [Начало работы](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/getting-started.md) | подключение компонента, первая программа по частям, сборка для платы и для компьютера |
| [Как это устроено](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/how-it-works.md) | дерево виджетов, раскладка, состояние и события, сообщения, таймеры, отрисовка и отрисовщики, память; [всё, что есть в dgx-ui](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/how-it-works.md#всё-что-в-ней-есть) |
| [Рецепты](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/cookbook.md) | рецепты, у большинства — снимок экрана, нарисованный кодом рецепта: значения из задачи, кнопки, ползунки, списки, выпадающие списки, шкалы, значки, картинки из PNG, текст в несколько строк и рукописный, прокрутка, всплывающие окна и страницы, клавиши и касание, поля ввода и клавиатура, страницы и темы в JSON, свои отрисовщики и виджеты, дисплеи в 18 и 24 бита и в 1 бит, интерфейс поверх своей отрисовки |
| [Страницы на Tcl](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/tk.md) | страница на Tcl командами в духе Tk, а программа на C — один вызов: термостат, команды, значения и вызовы, вторая страница, страница из редактора под управлением скрипта |
| [Справочник API](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/api.md) | все типы, функции и константы, по заголовочным файлам |
| [Редактор страниц](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/editor/README.md) (на английском) | визуальный редактор страниц проекта в браузере, который рисует их так, как плата: свойства, тема оформления и таблица символов в формах, ИИ-агент рядом по MCP, встраивание в другую страницу |
| [Предпросмотр](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/editor/preview/README.md) (на английском) | dgx-ui, собранная в WebAssembly: страница в JSON, нарисованная в браузере так, как её рисует плата, и вызовы для страницы, которая редактирует страницы |

Подробные страницы называют кое-что своими словами: отрисовщик — «облик», тему оформления — «внешний вид», страницу в
JSON — «описание», редактор страниц — «построитель». Таблица этих слов — в
[Как это устроено](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/how-it-works.md#слова-этих-страниц). Список изменений —
[CHANGES.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/CHANGES.md).

## Возможности

- **Виджеты — константы.** Виджет — `const`-структура, которая может лежать во флеше; дерево держит на виджет
  28 байт<!-- sizeof dgx_ui_node_t --> ОЗУ, в массиве, который даёт программа, а дальше — блоками по 64.
- **Раскладка** строками и столбцами, с отступами и промежутками, в логических пикселях или процентах; виджет может
  занять всё оставшееся место. Логический пиксель может быть дробным числом пикселей, поэтому страница, сделанная
  под 320×240, растёт вместе со шрифтами до любого дисплея, книжного или альбомного. Раскладка пересчитывается, только
  когда изменились экран, виджеты или их размеры.
- **Частичная перерисовка** одним пакетом DGX, каждый виджет с отсечением по своему прямоугольнику. Значение,
  нарисованное заново, пишет каждый пиксель своего поля один раз, поэтому на дисплее за шиной оно не мерцает.
- **Сообщения**: номер и до 12 байт по значению или данные по ссылке, через очередь FreeRTOS, из любой задачи или
  прерывания; каждый виджет сам забирает свои значения. Тикер шлёт сообщение раз в столько-то миллисекунд.
- **Элементы управления**: кнопки, кнопки с картинкой, переключатели, флажки, радиокнопки, ползунки, кнопки +/−,
  списки, выпадающие списки, поля ввода с мигающим курсором и экранной клавиатурой DGX-DI.
  `DGX_UI_BUTTON("Save", &style, CMD_SAVE)` — кнопка одной строкой, которая шлёт команду.
- **Шкалы**: полоса уровня, кольцевая шкала с цветными диапазонами, круговой регулятор, который ставят пальцем на
  кольце, индикатор ожидания.
- **Графики** с осями и легендой: до четырёх рядов значений программы линиями, плавными кривыми или столбцами, на своей
  шкале или на второй, справа; новое значение перерисовывает только те столбцы, которые оно заняло.
- **Текст**: в одну строку или в несколько с переносом по словам; первый шрифт из списка, с которым текст помещается;
  многоточие или прокрутка для слишком длинного текста; буквы, которые появляются по одной; рукописный текст,
  который пишется штрих за штрихом.
- **Картинки и значки**: 1, 4, 8 и 16 бит, из PNG, которые переводятся при сборке, сглаженные значки, рамка из девяти
  картинок (nine-patch); значки Material Symbols Rounded по имени, `DGX_UI_ICON_WIFI`.
- **Всплывающие окна и страницы**: модальные окна или такие, что закрываются касанием снаружи; страницы на весь
  экран в стопке, закрываются кнопкой «назад», на плате, где хватает памяти, — со сдвигом или плавной сменой.
- **Ввод**: касание, клавиши с переходом фокуса (хватает «следующий», «предыдущий» и «нажать», так что подойдёт
  энкодер), кнопки геймпада с автоповтором, набранные символы и событие простоя, когда устройство какое-то время
  никто не трогал.
- **Страницы и темы в JSON** загружаются во время работы или переводятся в константы C при сборке. Страница
  называет обработчики и значения программы по именам через таблицу символов, которую даёт программа, и ни до чего
  другого не дотягивается.
- **Визуальный редактор страниц** в браузере: рисует страницы через dgx-ui, собранную в WebAssembly, так, как их
  рисует плата, и может работать с ИИ-агентом рядом по MCP.
- **Страницы на Tcl** с Tcl из DGX: `column`, `label`, `scale`, `checkbutton`, как в Tk; при сборке скрипт
  компилируется в байт-код, выполняет его цикл интерфейса.
- **Свои виджеты**: свой отрисовщик программы и поведение, которое делает виджет элементом управления; попадание
  касанием, нажатие, фокус и щелчок делает ядро.
- **Простой — значит сон**: виджет с анимацией сам просит время; задача интерфейса, в котором ничего не происходит,
  спит.
- **Наложение** поверх своей отрисовки программы, например игры или карты: дерево сообщает изменившиеся
  прямоугольники, а программа сама вписывает их в свою картинку.
- **Тесты на компьютере**: ядро ничего не рисует и не вызывает DGX, поэтому проверяется без дисплея.

Полный список, с ценой каждой части:
[Всё, что в ней есть](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/how-it-works.md#всё-что-в-ней-есть).

## dgx-ui или LVGL

dgx-ui не держит в ОЗУ картинки экрана: виджеты рисуются прямо на дисплей. Библиотека стоит около 10 КБ кода и
28 байт<!-- sizeof dgx_ui_node_t --> ОЗУ на виджет, поэтому помещается на чип без PSRAM, например на ESP32 платы CYD. LVGL рисует в буфер,
обычно в десятую часть экрана, и держит свои виджеты в пуле памяти, по умолчанию 64 КБ; зато у неё есть таблицы и
правка длинных текстов. [DGX-LVGL](https://github.com/jef-sure/esp32-component-dgx-lvgl)
ставит LVGL на те же дисплеи DGX.

## Размер

Измерено на ESP32 с ESP-IDF 5.5.4, в самой маленькой программе, hello: надпись и число, которое приходит сообщением.

| | |
| --- | --- |
| код dgx-ui в программе | около 10 КБ |
| ОЗУ самой dgx-ui | 24 байта |
| виджет | 28 байт<!-- sizeof dgx_ui_node_t --> ОЗУ и 60 байт<!-- sizeof dgx_ui_widget_t --> флеша |
| сообщение | 20 байт<!-- sizeof dgx_ui_msg_t --> |

Остальные части добавляют свой код только в программу, которая ими пользуется: кольцевая шкала — около 3,8 КБ,
загрузчик страниц из JSON — около 8 КБ. Все части с размерами:
[Память и вес](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/docs/ru/how-it-works.md#память-и-вес).

## Состояние

Версия 0.2.1, в [реестре компонентов ESP](https://components.espressif.com/components/jef-sure/dgx-ui) как
`jef-sure/dgx-ui`. API зафиксирован с версии 0.1.0: изменение, которое сломало бы программу, выйдет в 0.2, а
выпуски 0.1 только исправляют и дополняют.

## Лицензия

MIT, см. [LICENSE](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/LICENSE). Шрифт значков в `icons/` — Material Symbols от Google, под
лицензией Apache 2.0: [icons/README.md](https://github.com/jef-sure/esp32-component-dgx-ui/blob/0.2.1/icons/README.md).
