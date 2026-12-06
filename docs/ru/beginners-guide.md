# Часы на плате: руководство для начинающих

*[In English](../en/beginners-guide.md)*

В этом руководстве мы с нуля сделаем часы на плате с экраном:

1. создадим проект `my_ui_project` и выберем плату;
2. нарисуем страницу с временем в построителе страниц;
3. напишем программу и запустим её в окне на компьютере, потом на плате;
4. подключим Wi-Fi, чтобы часы брали время из сети;
5. добавим значок Wi-Fi, по касанию которого открываются настройки;
6. сделаем страницу настроек с выбором часового пояса;
7. добавим датчик температуры и влажности в нижнюю треть экрана.

В конце на экране будет вот это:

![Часы: время крупными цифрами на высоте одной трети экрана, в левом верхнем углу знак Wi-Fi, внизу температура и влажность; на компьютере датчика нет, поэтому там прочерки](../images/beginners-window.png)

Интерфейс можно построить двумя способами:

- **С агентом** — простой способ, с него руководство и начинается ([часть 1](#часть-1-с-агентом)). Вы говорите
  словами, что нужно, а страницу и код готовит модель, например Claude Code. На вас остаются кнопки построителя,
  сохранение, сборка и прошивка.
- **Вручную** — то же самое мышью и правкой файлов ([часть 2](#часть-2-вручную)). Эта часть для тех, кто работает без
  агента или хочет понять, что агент сделал.

Результат у обоих способов один, поэтому их можно смешивать: например, страницу собрать с агентом, а программу взять из
второй части. Оба способа можно начать и со страницы из галереи построителя, которая работает как есть:
[Страница из примера](#страница-из-примера).

## Что нужно

- ESP-IDF 6.1 и Linux с SDL2 и libbsd для окна на компьютере. В Debian и Ubuntu:

  ```sh
  sudo apt install build-essential libsdl2-dev libbsd-dev libfreetype-dev pkg-config fontconfig fonts-dejavu python3-pil
  ```

- VS Code с расширениями ESP-IDF и CMake Tools.
- Плата. Здесь это Guition JC3248W535: ESP32-S3, экран 320 на 480, тачскрин. Для другой платы вместо `jc3248w535`
  подставьте её имя из [таблицы boards](https://github.com/jef-sure/esp32-component-boards/blob/main/README.ru.md).
  Для Wi-Fi нужен чип, у которого есть и Wi-Fi, и Bluetooth LE: ESP32-S2 и ESP32-P4 не подойдут. Шаги до девятого
  проходятся и без платы, в окне на компьютере.
- Для шагов с Wi-Fi — телефон с приложением ESP BLE Provisioning (Google Play, App Store).
- Для шага 13 — модуль датчика AHT10 и кабель к разъёму платы, подробнее в [шаге 13](#13-добавьте-датчик).
- Для части 1 — Claude Code или другой агент, который работает с MCP.

Из компонентов понадобятся три, все из реестра ESP:

| Компонент | Что делает |
| --- | --- |
| `jef-sure/boards` | знает железо: запускает экран, тачскрин и датчики выбранной платы |
| `jef-sure/dgx-ui` | рисует страницы с виджетами; вместе с ним приходит графическая библиотека `jef-sure/dgx` |
| `jef-sure/board-setup` | Wi-Fi с телефона, время из сети и страница настроек |

Шаги 1–4 одинаковы для обоих способов.

## 1. Создайте проект

Начинать лучше с boards: компонент ведёт железо проекта, и при смене платы программа остаётся прежней.

В терминале активируйте ESP-IDF и создайте проект из примера:

```sh
source ~/.espressif/tools/activate_idf_v6.1.sh      # если ESP-IDF поставлен через install.sh: . ~/esp/esp-idf/export.sh
compote project create-from-example -p my_ui_project jef-sure/boards:hello
cd my_ui_project
```

Пример называется `hello`. Дайте проекту своё имя сразу, пока плата не выбрана: в `CMakeLists.txt` замените последнюю
строку `project(hello)` на `project(my_ui_project)`.

Создайте в корне проекта `sdkconfig.defaults`. Цикл страницы работает в `app_main`, а 3,5 КБ стека, которые ESP-IDF
даёт ей по умолчанию, — мало:

```
# the loop of the page runs in app_main: more stack than the 3.5 KB of the default
CONFIG_ESP_MAIN_TASK_STACK_SIZE=8192
```

## 2. Добавьте dgx-ui

```sh
idf.py add-dependency "jef-sure/dgx-ui^0.1.17"
idf.py reconfigure
```

Первая команда записывает компонент в `main/idf_component.yml`, вторая скачивает всё нужное в `managed_components/`.
DGX приходит сама. Ещё `reconfigure` записывает в `.vscode/` окружение ESP-IDF для VS Code.

## 3. Выберите плату

```sh
python3 managed_components/jef-sure__boards/tools/board_select.py host --as jc3248w535 .
```

В проекте теперь две цели: плата `jc3248w535` и компьютер `host_jc3248w535`, который показывает её экран в окне. Текущей
стала вторая, с неё и начнём.

Если плату вы ещё не выбрали, её можно подобрать в редакторе boards:
[Начало работы с boards](https://github.com/jef-sure/esp32-component-boards/blob/main/docs/ru/getting-started.md#2-плата).

## 4. Откройте проект в VS Code

1. Откройте папку: `code .`
2. Ctrl+Shift+P → «Developer: Reload Window».
3. Когда CMake Tools спросит пресет, выберите «the computer as Guition JC3248W535».
4. Если внизу справа появится «compile_commands.json is missing», нажмите «Generate compile_commands.json».
5. Откройте новый терминал ESP-IDF: Ctrl+Shift+P → «ESP-IDF: Open ESP-IDF Terminal». Старые терминалы закройте: в них
   осталась прежняя цель.

Пункты 2, 3 и 5 повторяются каждый раз, когда меняется плата.

Проверьте, что всё собирается:

```sh
idf.py build
build/host_jc3248w535/my_ui_project.elf
```

Откроется окно 320 на 480: белый экран и синяя полоса сверху. Это программа примера.

# Часть 1. С агентом

Агенту вы пишете в его чате, например в чате Claude Code в VS Code. Построитель страниц держите открытым рядом: правки
агента появляются на его панели сразу.

| Делает агент | Делаете вы |
| --- | --- |
| заполняет формы страницы, шрифта и внешнего вида; ставит и меняет виджеты, смотрит картинку страницы и проверяет, где что оказалось | нажимаете кнопки форм, которые он заполнил: страницу, шрифт, внешний вид |
| пишет код программы, картинки и страницу настроек | сохраняете страницу: Ctrl+S |
| называет строки, которые нужны в `CMakeLists.txt` | говорите «копируй», когда код вас устраивает, и вписываете строки в `CMakeLists.txt` |
| подсказывает команды | собираете и прошиваете |

Код агент пишет в чате или в отдельной папке. В проект он кладёт его по вашему слову.

## 5. Подключите агента

Один раз на машину подключите к агенту сервер редактора:

```sh
python3 managed_components/jef-sure__boards/tools/boards_mcp.py --install
```

Команду надо выполнять после `idf.py reconfigure` из шага 2. Вместе с сервером она ставит агенту инструкции, а
инструкция для страниц, `boards-dgx-ui`, записывается, только если dgx-ui уже лежит в проекте. Если вы подключали
редактор раньше, повторите команду.

Затем:

1. Перезапустите агента в папке проекта: новый чат Claude Code или «Developer: Reload Window». Команда `/mcp` должна
   показывать сервер `boards`.
2. Попросите агента: «Дай ссылку на страницы».
3. Откройте ссылку: щелчок по ней открывает страницу во встроенном браузере VS Code.
4. Перейдите на вкладку «страницы». Это построитель: он читает и пишет файлы проекта и рисует страницу так, как её
   нарисует плата.

Ссылка живёт, пока работает сервер агента. После перезапуска агента или переподключения MCP она меняется: если страница
не отвечает, попросите новую ссылку. Перед этим сохраните правки в построителе (Ctrl+S).

## 6. Сделайте страницу

Странице нужны три файла-заготовки: сама страница, шрифт и внешний вид с цветами и стилем текста. Их пишут кнопки
построителя, потому что они добавляют строки в `CMakeLists.txt`. Агент заполняет формы этих кнопок, а нажимаете их вы.
Скажите:

> Сделай страницу home, шрифт timer для крупных цифр — DejaVu Sans Condensed Bold, 31.25 % ширины экрана — и внешний
> вид main_time.

Агент заполнит формы по очереди: сначала страницу, потом шрифт, потом внешний вид. Заполненная форма обведена, и в ней
написано «Это заполнил агент: проверьте и нажмите…». Форма шрифта встаёт справа на место вкладок, а панель рисует
страницу выбранным начертанием; форма внешнего вида стоит на вкладке «Внешний вид». Нажмите кнопку под формой и скажите
агенту «готово»:

1. «Создать страницу». Построитель запишет `main/home.json` и строку `dgx_ui_tree(home.json)` в `main/CMakeLists.txt`.
   На панели появится пустая тёмная страница.
2. «Добавить шрифт». На экране 320 на 480 это 100 пикселей: построитель пишет это под размером.
3. «Сделать внешний вид». Построитель запишет `main/main_time.json` с цветами и со стилем `text`, который пишет шрифтом
   `timer`.

![Построитель с пустой страницей home: справа форма шрифта, которую заполнил агент, на панели кнопки первого виджета](../images/beginners-new-page.png)

**Теперь виджеты.** Скажите:

> Покажи на странице home время цифрами вида 12:34: по горизонтали посередине, середина цифр на высоте 1/3 экрана. Нижняя
> треть пока пустая. Метку назови time, её текст меняет программа в функции timer, которую вызывает сообщение.

Агент поставит виджеты, посмотрит картинку страницы и проверит, где оказались цифры. Внизу построителя видно, что он
сделал последним. Если что-то не так, говорите дальше обычными словами: «крупнее», «другой цвет». Когда страница
устраивает, сохраните её: Ctrl+S. У несохранённой страницы в списке страниц стоит точка, а перед закрытием вкладки
построитель переспросит.

Пока шрифт переделывается под новые буквы, над панелью написано «делается шрифт timer…», и надписи может не быть.

Если агент просит что-то поменять в `CMakeLists.txt`, например начертание шрифта, меняете вы: файл он сам не правит.

### Что получилось

![Страница в построителе: дерево виджетов слева, цифры 12:34 на экране, свойства надписи справа](../images/beginners-page.png)

На панели — цифры 12:34 в верхней трети экрана, ниже пусто. Щелчок по цифрам на панели выбирает надпись, и справа
видны её свойства: в заголовке группы «Для кода программы» должно стоять `имя time` и `сообщения timer`. Как устроена эта страница, разобрано
[во второй части](#страница-вручную-шаг-6).

В `main/CMakeLists.txt` теперь написано:

```cmake
idf_component_register(SRCS "main.c")
dgx_ui_appearance(main_time.json)
dgx_ui_tree(home.json APPEARANCE main_time.json)
dgx_ui_texts(timer_texts timer)
dgx_font_need(timer SIZE 100px BITS 4 POSTSCRIPT DejaVuSansCondensed-Bold TEXTS ${timer_texts} LETTERS "0123456789")  # size: 31.25% of the width
dgx_fonts_files()
```

Править здесь ничего не надо. В шрифт попадают знаки из двух мест:

- `TEXTS ${timer_texts}` — то, что написано на странице этим шрифтом. Надпись `12:34` даёт двоеточие.
- `LETTERS "0123456789"` — то, что программа напишет во время работы. Отсюда все цифры: и 5, и 9, хотя на странице их нет.

Если программа пишет знак, которого нет ни там, ни там, например `--:--`, на его месте будет пустота: добавьте его в
`LETTERS`.

Размер в строке всегда в пикселях, а процент, из которого он посчитан, построитель помнит в комментарии в конце строки.
Если потом вы смените плату, под шрифтом появится, сколько пикселей нужно на новом экране, и кнопка «Пересчитать». Поменять
размер можно и в любой момент, кнопкой «Размер…».

## 7. Напишите программу

Раз в секунду программа посылает сообщение `MSG_CLOCK`. Надпись ловит его функцией `timer()` и пишет в себя время.

> Напиши main.c: запусти экран и тачскрин платы, покажи страницу home и раз в секунду обновляй в ней время.
> Функция timer ловит сообщение MSG_CLOCK, номера сообщений — в messages.h. Часовой пояс — Берлин.

Посмотрите на код и скажите «копируй». Он должен делать то же, что [код второй части](#программа-вручную-шаг-7).

## 8. Запустите на компьютере

```sh
idf.py build
build/host_jc3248w535/my_ui_project.elf
```

Откроется окно, в нём идёт время компьютера. Мышь — это тачскрин.

Из VS Code то же самое: F7 собирает, Ctrl+Shift+F5 запускает.

## 9. Запустите на плате

Подключите плату по USB:

```sh
idf.py --preset jc3248w535 -p /dev/ttyACM0 build flash monitor
```

Порт у вас может быть другим. Монитор закрывается по Ctrl+]. Пока он открыт, порт занят, и следующая прошивка не
пройдёт. Порт может держать и агент, если он смотрит журнал платы: попросите его остановиться.

На экране появятся часы, но время неверное: отсчёт идёт от полуночи 1 января 1970 года по UTC, то есть в Берлине с 01:00.
Время плата возьмёт из сети.

## 10. Подключите Wi-Fi

Добавьте компонент:

```sh
idf.py add-dependency "jef-sure/board-setup^0.0.2"
idf.py reconfigure
```

Допишите в `sdkconfig.defaults`, после строки из шага 1:

```
# the program with Wi-Fi and Bluetooth is larger than the 1 MB of the default table
CONFIG_PARTITION_TABLE_SINGLE_APP_LARGE=y
# the smaller Bluetooth stack: board-setup takes the network over BLE
CONFIG_BT_NIMBLE_ENABLED=y
```

Скажите агенту:

> Подключи board-setup: Wi-Fi с телефона и время из сети. README компонента лежит в
> managed_components/jef-sure__board-setup. Устройство назови CLOCK.

Посмотрите на код и скажите «копируй».

### Что получилось

Соберите и прошейте плату, как на шаге 9. Вместо часов плата покажет QR-код. Прочитайте его приложением ESP BLE
Provisioning, выберите сеть и введите пароль. Плата перезапустится, покажет часы и через несколько секунд поставит верное
время. Сеть она запоминает, при следующем включении QR-кода не будет.

На компьютере настраивать нечего: сеть у него своя.

## 11. Добавьте значок Wi-Fi

QR-код вместо часов мешает, если сети нет. Сделаем иначе: часы идут всегда, а в левом верхнем углу стоит значок:

| Значок | Что значит |
| --- | --- |
| шестерёнка | Wi-Fi не настроен |
| бегущие дуги | подключается |
| знак Wi-Fi | подключено |

Касание значка посылает программе сообщение `MSG_WIFI_SETUP`, и она перезапускается в настройку.

Такого виджета в dgx-ui нет, поэтому это виджет вида «Свой, программы» (`own`): страница отводит ему место, а рисует его
программа. Построитель рисует вместо значка рамку с его именем.

> Добавь значок Wi-Fi в левый верхний угол. Когда Wi-Fi не настроен, там шестерёнка, когда подключается — анимация, когда
> подключён — знак Wi-Fi. Без сети должны идти часы, а настройка board-setup открывается касанием значка.

Агент добавит виджет на страницу и подготовит код и картинки. Делайте по порядку:

1. сохраните страницу (Ctrl+S);
2. скажите «копируй»;
3. внесите в `CMakeLists.txt` строки, которые он назовёт;
4. соберите.

Если собрать между первым и вторым, сборка остановится: страница уже называет функции, которых в программе ещё нет.

### Что получилось

![Страница со значком: рамка с именем wifi_sign в левом верхнем углу, под ней время](../images/beginners-sign.png)

Соберите и запустите на компьютере (шаг 8). В углу сразу знак Wi-Fi: сеть у компьютера есть.

На плате с несохранённой сетью — шестерёнка и часы. Коснитесь её: плата перезапустится и покажет QR-код. После настройки
пойдёт анимация, а когда плата подключится, появится знак Wi-Fi. Если плата уже знает сеть с шага 10, шестерёнки не будет.

## 12. Сделайте страницу настроек

Часовой пояс пока записан в программе. Вынесем его в настройки: устройство само покажет веб-страницу, а сохранённое
прочитает программа. Страница настроек — обычный HTML-файл проекта с формой. Поля формы сборка превращает в структуру
`settings_t`.

> Сделай страницу настроек board-setup: settings.html с выбором часового пояса и именем в сети, часовой пояс берётся из
> настроек. Касание значка Wi-Fi открывает настройки.

Дальше как раньше: посмотрите код, «копируй», строка в `CMakeLists.txt`, сборка.

### Что получилось

Касание значка на плате, которая знает сеть, перезапускает её в настройки: на экране появятся адрес страницы и QR-код с
ним. Откройте адрес с телефона или компьютера в той же сети, поменяйте пояс и нажмите «Сохранить». Страница ждёт
5 минут, потом плата сама возвращается к часам. Пароля у страницы нет: пока она открыта, её видит любой в этой сети.

Если сети плата не знает, то же касание открывает настройку Wi-Fi с телефона.

## 13. Добавьте датчик

Нижнюю треть экрана мы оставили пустой. Поставим туда температуру и влажность с датчика AHT10.

Понадобятся модуль AHT10 (маленькая плата с четырьмя отверстиями VIN, GND, SCL, SDA) и кабель с разъёмом HC 1.25 на
4 контакта с одной стороны и гнёздами 2,54 мм с другой. Отверстия модуля — под пайку: впаяйте в них гребёнку из комплекта
или сами провода.

Нужен boards 0.2.7 или новее. Посмотрите строку `jef-sure/boards` в `main/idf_component.yml`: если версия там ниже,
напишите `^0.2.7`, выполните `idf.py reconfigure` и перезапустите агента.

**Плата.** Датчик меняет железо проекта, а его ведёт редактор boards. Он открыт по той же ссылке, что и построитель, на
вкладке «подбор».

1. На вкладке «подбор», в карточке Guition JC3248W535, нажмите «закрепить плату»: это плата, которая у вас уже есть.
2. Скажите агенту:

   > Добавь к плате модуль AHT10, датчик температуры и влажности. Он включается в разъём P3, JST1.25 4P. Экран и
   > тачскрин платы остаются.

   Агент поставит блоки на холст, а справа появится набор «Guition JC3248W535 + AHT10 module».
3. Раскройте в карточке набора «провода» и подключите модуль так, как там написано:

   ![Карточка набора: кабель от P3 платы к модулю, отверстия модуля под пайку, провода SDA, SCL, VIN и GND на контакты разъёма P3](../images/beginners-wires.png)

   | Модуль AHT10 | Разъём P3 платы |
   | --- | --- |
   | GND | контакт 1, GND |
   | VIN | контакт 2, 3V3 |
   | SDA | контакт 3, GPIO 17 |
   | SCL | контакт 4, GPIO 18 |

4. Отметьте «добавить сборку на компьютере» и нажмите в карточке «сделать проект…». Редактор покажет, какие файлы
   запишет; нажмите «записать».

Редактор запишет плату программы `my_ui_project_jc3248w535` в `components/local-boards/` и компьютер для неё,
`host_my_ui_project_jc3248w535`. Текущим станет компьютер. Повторите пункты 2, 3 и 5 шага 4; пресет теперь «the computer
as Guition JC3248W535 with AHT10 module for my_ui_project». Соберите один раз:

```sh
idf.py build
```

После сборки построитель знает экран новой платы. До неё он показывает 320 на 240.

**Страница и программа.** Скажите:

> В нижней трети покажи температуру и влажность с AHT10 одной строкой, вида 21.4 °C   46 %, шрифтом reading — DejaVu
> Sans Condensed Bold, 12.5 % ширины экрана. Надпись назови climate, текст в неё пишет функция climate по сообщению
> MSG_CLIMATE. Датчик запускает boards, а программа читает его через его библиотеку в своей задаче раз в 2 секунды, без
> #if.

Агент заполнит форму шрифта: нажмите «Добавить шрифт». Потом он сделает стиль `reading` и надпись. Дальше как раньше:
сохраните страницу (Ctrl+S), скажите «копируй», впишите в `CMakeLists.txt` то, что агент назовёт (`climate.c` в `SRCS`),
и соберите.

### Что получилось

![Страница в построителе: в нижней трети надпись с прочерками вместо температуры и влажности, справа её свойства](../images/beginners-climate.png)

На компьютере датчика нет: вместо чисел стоят прочерки, а в журнале строка `climate: the board has no AHT10`. Прошейте
плату:

```sh
idf.py --preset my_ui_project_jc3248w535 -p /dev/ttyACM0 build flash monitor
```

Через пару секунд внизу появятся температура и влажность, они обновляются раз в 2 секунды.

# Часть 2. Вручную

Здесь то, что в первой части делал агент: построитель без агента, страница, код и файлы. Остальное общее и
описано в первой части:

- подготовка — шаги 1–4;
- запуск — шаги 8 и 9;
- компонент board-setup и `sdkconfig.defaults` — начало шага 10;
- модуль, кабель и версия boards — начало шага 13.

## Построитель без агента (шаг 5)

Запустите сервер редактора из папки проекта и оставьте терминал открытым:

```sh
python3 managed_components/jef-sure__boards/tools/boards_mcp.py --serve --port 8765
```

Он напечатает ссылку. Откройте её в VS Code (Ctrl+Shift+P → «Browser: Open Integrated Browser») или в обычном браузере и
перейдите на вкладку «страницы». Язык выбирается в правом верхнем углу.

## Страница из примера

В галерее построителя лежат страницы, которые работают как есть: у каждой свой внешний вид, шрифты и программная
часть. Если начать с такой страницы, проект сразу собирается и запускается, а дальше страницу можно менять как свою.

1. На вкладке «страницы» нажмите «+ Новая страница» под списком страниц. В проекте без страниц галерея открывается
   сама.

   ![Галерея: шесть страниц, нарисованных под экран проекта, и карточка пустой страницы](../images/beginners-gallery.png)

2. Щёлкните «Часы». Откроется карточка примера: страница живая, рядом сказано, что делает её программная часть и какие
   файлы запишет кнопка «Начать с этого примера».

   ![Карточка примера «Часы»: страница на панели, справа — что это и что будет записано](../images/beginners-example.png)

3. Нажмите «Начать с этого примера». Построитель запишет страницу, её внешний вид, `main/clock.c` и их строки в конец
   `main/CMakeLists.txt`, а `main/main.c` — пока он такой, каким проект создан. «Отменить» внизу возвращает всё назад.
4. Соберите и запустите, как сказано в шагах 8 и 9.

Свой главный файл построитель не перезаписывает: на вкладке «Страница» будут строки, которые в него нужно вставить.

## Страница вручную (шаг 6)

Свойства в построителе подписаны словами, а ключ файла и что делает свойство видны при наведении на название. Пока
правите поле, под ним стоит строка о нём.

**Страница.** Слева, в разделе «Страницы», оставьте имя `home` и нажмите «Создать страницу». На панели появится пустая
страница с кнопками первого виджета. Внизу построитель напишет, что записал, и предложит «Отменить».

**Шрифт.** В разделе «Шрифты» нажмите «Добавить шрифт». Форма встанет справа на место вкладок, а панель будет рисовать
страницу выбранным начертанием:

- имя `timer`;
- в поле «Начертание» наберите `Condensed` и выберите в списке «DejaVu Sans · Condensed Bold»;
- у размера выберите единицу «% ширины» и введите 31.25: под числом построитель напишет, что это 100 пикселей;
- в «Ещё знаки» уже стоят цифры: их будет писать программа. Оставьте как есть.

Форма показывает строки, которые запишет в `main/CMakeLists.txt`. Нажмите «Добавить шрифт» под формой.

![Форма шрифта: имя timer, начертание, размер в процентах ширины, края, ещё знаки](../images/beginners-font.png)

**Внешний вид.** Справа, на вкладке «Внешний вид», введите имя `main_time` и нажмите «Сделать внешний вид». Если шрифта ещё нет, построитель просит сначала добавить его: тогда стиль `text` сразу получит шрифт.

**Стиль.** На вкладке «Внешний вид», в «Стилях», щёлкните `text`, поставьте `align` — `center` и в `flags` отметьте
`middle`: текст встанет по центру своего прямоугольника. Потом вернитесь на вкладку «Виджет».

**Виджеты.** «+ Добавить виджет» над деревом «Виджеты» открывает сразу все виды, а первая строка говорит, куда ляжет
новый виджет: внутрь выбранного контейнера или после него; если у контейнера есть место после него, предлагаются оба,
выбрано «Внутрь». Поэтому перед каждым добавлением щёлкайте в дереве названный контейнер. Контейнер сразу добавляется
«столбиком».

1. Выберите корень, «+ Добавить виджет», «Контейнер». Это верхняя часть экрана: у «Размера», в «↕ высота», нажмите «%»
   и введите 66.67.
2. Выберите этот верхний контейнер и добавьте внутрь ещё контейнер, в «Раскладке» отметьте «занять остаток».
3. Снова верхний контейнер, внутрь — «Надпись». В «Содержимом»: «Текст» — `12:34`, «Стиль текста» — `text`. Раскройте
   группу «Для кода программы»: «Имя для программы» — `time`, «Буфер текста, байт» — 10, «Сообщения» — «новое имя…» и
   `timer`.
4. Снова верхний контейнер, добавьте внутрь контейнер с «занять остаток».
5. Корень, добавьте внутрь контейнер с «занять остаток». Это нижняя треть, пока пустая.

Сохраните: Ctrl+S.

### Что получилось

`main/home.json` (порядок ключей может отличаться):

```json
{
  "dgx-ui": 1,
  "name": "home",
  "tree": {
    "kind": "box",
    "flags": ["column"],
    "children": [
      {
        "kind": "box",
        "flags": ["column"],
        "want": [0, "66.67%"],
        "children": [
          {"kind": "box", "flags": ["column", "rest"]},
          {"kind": "label", "id": "time", "style": "text", "text": "12:34", "text_size": 10, "take": "timer"},
          {"kind": "box", "flags": ["column", "rest"]}
        ]
      },
      {"kind": "box", "flags": ["column", "rest"]}
    ]
  }
}
```

Как это работает:

- Верхняя часть занимает две трети высоты, а надпись стоит в её середине. Середина двух третей — это как раз одна треть
  экрана.
- `rest` («занять остаток») значит «всё, что осталось». Два таких контейнера, над надписью и под ней, делят остаток
  поровну и держат её посередине.
- `text_size` («Буфер текста») — размер буфера в байтах. Без него текст постоянный, и программа его не поменяет.
- `take` («Сообщения») — функция программы, которой виджет отдаёт сообщения. Её мы напишем на следующем шаге.

Страница, которую сделал агент, может отличаться от этой: например, стоять на других контейнерах. Важно, чтобы цифры
стояли на месте, а у надписи были `id`, `text_size` и `take`.

## Программа вручную (шаг 7)

Создайте `main/messages.h`:

```c
#pragma once

enum {
    MSG_CLOCK = 1, /* the ticker of the loop, once a second */
};
```

Замените `main/main.c`:

```c
#include <stdlib.h>
#include <time.h>

#include "boards.h"
#include "boards_dgx.h"
#include "boards_dgx_di.h"
#include "dgx_ui_run.h"
#include "home.h"      /* made from home.json: home_add(), and timer() declared */
#include "main_time.h" /* made from main_time.json: main_time_appearance */
#include "messages.h"

/* the label's take: a message came; the clock's is claimed, and the time written into the label */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    if (msg->what != MSG_CLOCK) return false;
    const time_t now = time(NULL);
    struct tm    tm;
    localtime_r(&now, &tm);
    dgx_ui_text_printf(ui, i, "%02d:%02d", tm.tm_hour, tm.tm_min);
    return true;
}

void app_main(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); /* Berlin */
    tzset();
    /* the display, then its touch, before the first picture */
    board_display_t display = {0};
    if (!board_display_init(&display)) return;
    board_touch_t touch;
    const bool    touched = board_touch_start(&display, &touch);
    dgx_ui_run(&(dgx_ui_run_t){.scr          = board_dgx_screen(&display),
                               .appearance   = &main_time_appearance,
                               .page         = home_add,
                               .pointer      = touched ? board_dgx_di_pointer(&touch) : NULL,
                               .mm_w         = display.mm_w,
                               .mm_h         = display.mm_h,
                               .tickers      = (const dgx_ui_run_ticker_t[]){{MSG_CLOCK, 1000}},
                               .ticker_count = 1});
}
```

`home.h` и `main_time.h` в проекте искать не надо: сборка делает их из `home.json` и `main_time.json`. Функция
`dgx_ui_run()` — готовый цикл: рисует, слушает касания и рассылает сообщения.

Дальше — запуск, как в шагах 8 и 9.

## Wi-Fi вручную (шаг 10)

Сначала добавьте компонент и строки `sdkconfig.defaults`, как в [начале шага 10](#10-подключите-wi-fi).

В `main/main.c` добавьте заголовок:

```c
#include "board_setup.h"
```

и вызов перед `dgx_ui_run()`:

```c
    board_setup_start(&(board_setup_t){.name = "CLOCK", .pop = "morphing", .screen = board_dgx_screen(&display)});
```

`pop` — слово, которым телефон подтверждает, что это ваше устройство. QR-код несёт его в себе.

Что должно получиться — в шаге 10.

## Значок Wi-Fi вручную (шаг 11)

**Виджет на странице.** В построителе выберите первый контейнер «занять остаток», тот, что над надписью, и в его
«Раскладке» снимите «столбиком»: тогда значок встанет по обоим числам «Места». Добавьте внутрь «Свой, программы».
Задайте ему:

| Свойство | Ключ | Значение |
| --- | --- | --- |
| Имя для программы | `id` | `wifi` |
| Облик | `look` | «новое имя…» и `wifi_sign` |
| Значение | `value` | «новое имя…» и `wifi_shown` |
| Место | `at` | 4 и 4 |
| Размер | `want` | 48 и 48 |
| События | `on_event` | «новое имя…» и `wifi_event` |
| Тик, мс | `tick_ms` | 100 |

Сохраните: Ctrl+S. Построитель рисует вместо значка рамку с его именем: рисунок есть только у программы.

**Картинки.** Их рисует небольшая программа на Python. Создайте `main/art/make_art.py`:

```python
#!/usr/bin/env python3
"""Draws the pictures of the Wi-Fi sign, masks for dgx_image_need(): gear.png, wifi.png and connecting.gif.

The sign of Wi-Fi is a dot and three quarter arcs over it. The animation has no arc, one, two and three, 300 ms each,
the last one twice as long. Needs Pillow. Run it after a change: python3 make_art.py
"""
import math
import os

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SIZE, K = 32, 16  # the side of a picture, and how many times larger it is drawn to have soft edges
ARCS = 3


def canvas():
    image = Image.new("L", (SIZE * K, SIZE * K), 0)
    return image, ImageDraw.Draw(image)


def disc(draw, x, y, r, ink=255):
    draw.ellipse([(x - r) * K, (y - r) * K, (x + r) * K, (y + r) * K], fill=ink)


def small(image):
    return image.resize((SIZE, SIZE), Image.LANCZOS)


def wifi(arcs):
    image, draw = canvas()
    cx, cy, pen = SIZE / 2, SIZE - 6.5, 3.2
    disc(draw, cx, cy, 2.5)
    for k in range(1, arcs + 1):
        r = (cy - 4) * k / ARCS
        box = [(cx - r - pen / 2) * K, (cy - r - pen / 2) * K, (cx + r + pen / 2) * K, (cy + r + pen / 2) * K]
        draw.arc(box, 225, 315, fill=255, width=round(pen * K))
        for angle in (225, 315):
            a = math.radians(angle)
            disc(draw, cx + r * math.cos(a), cy + r * math.sin(a), pen / 2)
    return small(image)


def gear():
    image, draw = canvas()
    c, teeth, body, tip = SIZE / 2, 8, 10.0, 14.0
    for k in range(teeth):
        a = 2 * math.pi * k / teeth
        at = lambda r, w: ((c + r * math.cos(a) - w * math.sin(a)) * K, (c + r * math.sin(a) + w * math.cos(a)) * K)
        draw.polygon([at(body - 2, -3.2), at(tip, -2.2), at(tip, 2.2), at(body - 2, 3.2)], fill=255)
    disc(draw, c, c, body)
    disc(draw, c, c, 4.4, 0)
    return small(image)


def masked(mask):
    image = Image.new("RGBA", mask.size, (255, 255, 255, 0))
    image.putalpha(mask)
    return image


masked(gear()).save(os.path.join(HERE, "gear.png"), optimize=True)
masked(wifi(ARCS)).save(os.path.join(HERE, "wifi.png"), optimize=True)
# a GIF has no soft opacity: light on black, the brightness is the mask
palette = [v for k in range(256) for v in (k, k, k)]
frames = []
for n in range(ARCS + 1):
    frame = Image.frombytes("P", (SIZE, SIZE), wifi(n).tobytes())
    frame.putpalette(palette)
    frames.append(frame)
frames[0].save(os.path.join(HERE, "connecting.gif"), save_all=True, append_images=frames[1:],
               duration=[300] * ARCS + [600], loop=0, optimize=False, disposal=1)
```

Запустите её: рядом появятся `gear.png`, `wifi.png` и `connecting.gif`.

```sh
python3 main/art/make_art.py
```

**Код виджета.** Создайте `main/wifi_sign.h`:

```c
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dgx_ui.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

extern const dgx_ui_look_t wifi_sign;  /* "look": draws the picture of the value */
extern int32_t             wifi_shown; /* "value": which picture */

/* "on_event": at a tick the picture of the moment, at a tap the message */
void wifi_event(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx);

/* before the page is added: the pictures read; started: Wi-Fi is started, so it is connecting or connected */
void wifi_sign_begin(bool started);

/* the queue of the loop MSG_WIFI_SETUP goes to; NULL: the loop has ended */
void wifi_sign_queue(QueueHandle_t queue);
```

и `main/wifi_sign.c`:

```c
#include "wifi_sign.h"

#include "board_setup.h"
#include "dgx_assets.h"
#include "dgx_image.h"
#include "dgx_image_file.h"
#include "dgx_ui_msg.h"
#include "dgx_ui_paint.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "main_time.h"
#include "messages.h"

static const char *TAG = "wifi_sign";

/* the values: the gear, the sign, and from CONNECTING on the frames of the animation */
enum { GEAR, CONNECTED, CONNECTING };

int32_t wifi_shown;

static dgx_image_file_t gear, connected, connecting; /* count 0: the file did not read, and its place is paper */
static bool             wifi_started;
static int64_t          connecting_since; /* us; 0: not connecting */
static QueueHandle_t    loop_queue;

static void read(dgx_image_file_t *file, const uint8_t *bytes, uint32_t size, const char *name)
{
    if (dgx_image_file_open(bytes, size, file) == ESP_OK && file->kind == DGX_IMAGE_FILE_MASK) return;
    ESP_LOGE(TAG, "%s: not a file of masks", name);
    *file = (dgx_image_file_t){0};
}

/* the picture of now: the animation begins anew each time the connection is lost */
static int32_t picture_now(void)
{
    if (!wifi_started) return GEAR;
    if (board_setup_connected()) {
        connecting_since = 0;
        return CONNECTED;
    }
    const int64_t now = esp_timer_get_time();
    if (!connecting_since) connecting_since = now;
    return CONNECTING + (int32_t)dgx_image_file_frame(&connecting, (uint64_t)(now - connecting_since) / 1000);
}

void wifi_sign_begin(bool started)
{
    read(&gear, dgx_asset_wifi_gear, dgx_asset_wifi_gear_size, "wifi_gear");
    read(&connected, dgx_asset_wifi_on, dgx_asset_wifi_on_size, "wifi_on");
    read(&connecting, dgx_asset_wifi_connecting, dgx_asset_wifi_connecting_size, "wifi_connecting");
    wifi_started     = started;
    connecting_since = 0;
    wifi_shown       = picture_now();
}

void wifi_sign_queue(QueueHandle_t queue)
{
    loop_queue = queue;
}

void wifi_event(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)
{
    (void)node, (void)ctx;
    if (what == DGX_UI_EVENT_TICK) {
        dgx_ui_set_value(ui, i, picture_now());
    } else if (what == DGX_UI_EVENT_ACTIVATED && loop_queue) {
        const dgx_ui_msg_t msg = {.what = MSG_WIFI_SETUP};
        xQueueSend(loop_queue, &msg, 0);
    }
}

static bool draw(const dgx_ui_look_t *look, dgx_ui_paint_t *paint, dgx_ui_t *ui, int i, uint32_t now_ms)
{
    (void)look, (void)now_ms;
    const dgx_ui_node_t    *n     = dgx_ui_node(ui, i);
    const int               value = dgx_ui_value_of(n);
    const dgx_image_file_t *file  = value == GEAR ? &gear : value == CONNECTED ? &connected : &connecting;
    const unsigned          index = value > CONNECTING ? (unsigned)(value - CONNECTING) : 0;
    dgx_image_t             image;
    if (index >= file->count || dgx_image_file_image(file, index, &image) != ESP_OK) {
        dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, n->y, n->w, n->h);
        return false;
    }
    const int x = n->x + (n->w - image.width) / 2, y = n->y + (n->h - image.height) / 2;
    if (paint->on_background) {
        dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, n->y, n->w, n->h);
    } else {
        /* the paper in four pieces round the picture, so that every pixel is written once */
        const int right = x + image.width, below = y + image.height;
        if (y > n->y) dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, n->y, n->w, y - n->y);
        if (below < n->y + n->h) dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, below, n->w, n->y + n->h - below);
        if (x > n->x) dgx_ui_lay_paper(paint, DGX_UI_PAPER, n->x, y, x - n->x, image.height);
        if (right < n->x + n->w) dgx_ui_lay_paper(paint, DGX_UI_PAPER, right, y, n->x + n->w - right, image.height);
    }
    const int              ink = value == GEAR ? main_time_color_accent : main_time_color_ink;
    const dgx_image_blit_t how = {.flags = DGX_IMAGE_SOFT | DGX_IMAGE_SILHOUETTE | (paint->on_background ? 0u : DGX_IMAGE_OPAQUE),
                                  .color = dgx_ui_color(paint, ink),
                                  .bg    = dgx_ui_color(paint, paint->paper),
                                  .scale = 1};
    dgx_image_blit(paint->scr, x - paint->ox, y - paint->oy, &image, &how);
    return false;
}

/* the finger alone: pressed and clicked, the focus left where it is */
static const dgx_ui_behavior_t tapped    = {0};
const dgx_ui_look_t            wifi_sign = {.draw = draw, .fill = DGX_UI_PAPER, .behavior = &tapped};
```

Создайте `main/home_names.h`. В нём то, что страница называет в программе; облик `wifi_sign` сборка сама объявить не
может, поэтому даём ей заголовок, а `timer()` тогда объявляем там же:

```c
#pragma once

#include "dgx_ui_msg.h"
#include "wifi_sign.h"

/* the take of the label of the time */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg);
```

В `main/messages.h` добавьте второе сообщение:

```c
#pragma once

enum {
    MSG_CLOCK      = 1, /* the ticker of the loop, once a second */
    MSG_WIFI_SETUP = 2, /* a tap on the Wi-Fi sign */
};
```

В `main/CMakeLists.txt` добавьте `wifi_sign.c`, картинки и `HEADERS home_names.h`:

```cmake
idf_component_register(SRCS "main.c" "wifi_sign.c")
dgx_image_need(wifi_gear PNG art/gear.png MASK BITS 4)
dgx_image_need(wifi_on PNG art/wifi.png MASK BITS 4)
dgx_image_need(wifi_connecting GIF art/connecting.gif MASK BITS 4)
dgx_ui_appearance(main_time.json)
dgx_ui_tree(home.json APPEARANCE main_time.json HEADERS home_names.h)
dgx_ui_texts(timer_texts timer)
dgx_font_need(timer SIZE 100px BITS 4 POSTSCRIPT DejaVuSansCondensed-Bold TEXTS ${timer_texts} LETTERS "0123456789")  # size: 31.25% of the width
dgx_fonts_files()
```

Замените `main/main.c`:

```c
#include <stdlib.h>
#include <time.h>

#include "board_setup.h"
#include "boards.h"
#include "boards_dgx.h"
#include "boards_dgx_di.h"
#include "dgx_ui_run.h"
#include "home.h"      /* made from home.json: home_add(); timer() declared too */
#include "main_time.h" /* made from main_time.json: main_time_appearance */
#include "messages.h"  /* MSG_CLOCK, MSG_WIFI_SETUP */
#include "wifi_sign.h"

/* the label's take: the clock's tick, the time written into the label */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    if (msg->what != MSG_CLOCK) return false;
    const time_t now = time(NULL);
    struct tm    tm;
    localtime_r(&now, &tm);
    dgx_ui_text_printf(ui, i, "%02d:%02d", tm.tm_hour, tm.tm_min);
    return true;
}

static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    (void)ui, (void)ctx;
    wifi_sign_queue(queue);
}

static bool message(dgx_ui_t *ui, const dgx_ui_msg_t *msg, void *ctx)
{
    (void)ui, (void)ctx;
    if (msg->what == MSG_WIFI_SETUP) board_setup_settings();
    return true;
}

void app_main(void)
{
    setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1); /* Berlin */
    tzset();
    board_display_t display = {0};
    if (!board_display_init(&display)) return;
    board_touch_t touch;
    const bool    touched = board_touch_start(&display, &touch);
    /* a board with no touch has no sign to tap, and waits for the phone here */
    const bool wifi = board_setup_start(&(board_setup_t){.name            = "CLOCK",
                                                         .pop             = "morphing",
                                                         .screen          = board_dgx_screen(&display),
                                                         .without_network = touched});
    wifi_sign_begin(wifi);
    dgx_ui_run(&(dgx_ui_run_t){.scr          = board_dgx_screen(&display),
                               .appearance   = &main_time_appearance,
                               .page         = home_add,
                               .pointer      = touched ? board_dgx_di_pointer(&touch) : NULL,
                               .mm_w         = display.mm_w,
                               .mm_h         = display.mm_h,
                               .tickers      = (const dgx_ui_run_ticker_t[]){{MSG_CLOCK, 1000}},
                               .ticker_count = 1,
                               .started      = started,
                               .message      = message});
}
```

`without_network` говорит board-setup не ждать телефон, если сети нет, а отдать управление программе. Настройку тогда
открывает `board_setup_settings()`.

Что должно получиться — в шаге 11.

## Страница настроек вручную (шаг 12)

Создайте `main/settings.html`. Здесь несколько поясов, добавьте свои: `value` — строка в формате переменной `TZ`.

```html
<!DOCTYPE html>
<html lang="ru">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Настройки часов</title>
    <style>
        body { font: 1rem/1.4 system-ui, sans-serif; max-width: 32rem; margin: 0 auto; padding: 1rem; color-scheme: light dark; }
        label { display: block; margin-top: 1rem; }
        input[type=text], select { width: 100%; box-sizing: border-box; font: inherit; padding: .5rem; }
        button { font: inherit; padding: .5rem 1.5rem; margin: 1.5rem .5rem 0 0; }
    </style>
</head>
<body>
    <h1>Настройки часов</h1>
    <form method="post">
        <label for="timezone">Часовой пояс</label>
        <select name="timezone" id="timezone">
            <option value="UTC0">UTC</option>
            <option value="GMT0BST,M3.5.0/1,M10.5.0">Лондон</option>
            <option value="CET-1CEST,M3.5.0,M10.5.0/3" selected>Берлин, Париж, Рим, Мадрид</option>
            <option value="EET-2EEST,M3.5.0/3,M10.5.0/4">Киев, Афины, Хельсинки</option>
            <option value="MSK-3">Москва</option>
            <option value="&lt;+04&gt;-4">Тбилиси, Самара</option>
            <option value="&lt;+05&gt;-5">Алматы, Ташкент, Екатеринбург</option>
            <option value="EST5EDT,M3.2.0,M11.1.0">Нью-Йорк, Торонто</option>
        </select>

        <label for="host_name">Имя в сети</label>
        <input type="text" name="host_name" id="host_name" maxlength="31" value="" pattern="[A-Za-z0-9]([A-Za-z0-9\-]*[A-Za-z0-9])?">

        <label><input type="checkbox" name="clear_wifi"> Забыть сеть Wi-Fi</label>
        <label><input type="checkbox" name="clear_all"> Сбросить всё</label>

        <button type="submit">Сохранить</button>
        <button type="submit" name="cancel" value="1" formnovalidate>Отмена</button>
    </form>
</body>
</html>
```

В `main/CMakeLists.txt` после `idf_component_register(...)` добавьте:

```cmake
board_setup_form(settings.html)
```

В `main/main.c` добавьте заголовок:

```c
#include "settings.h" /* made from settings.html: settings_t, settings_get() */
```

Часовой пояс возьмите из настроек: замените первые две строки `app_main()` на эти:

```c
    settings_t settings;
    settings_get(&settings);
    setenv("TZ", settings.timezone, 1);
    tzset();
```

и отдайте форму board-setup, добавив строку в вызов `board_setup_start()`:

```c
                                                         .form            = &settings_form,
```

Что должно получиться — в шаге 12.

## Датчик вручную (шаг 13)

Сначала то, что общее для обоих способов: модуль, кабель и версия boards — в [начале шага 13](#13-добавьте-датчик).

**Плата.** Без агента плату с датчиком можно собрать в редакторе мышью, теми же блоками на вкладке «подбор», а можно
описать файлом. Файл короче. Создайте `components/local-boards/boards/my_ui_project_jc3248w535/board.json`:

```json
{
    "format": "jef-sure/boards",
    "format_version": 2,
    "kind": "project",
    "name": "my_ui_project_jc3248w535",
    "extends": "jc3248w535",
    "title": "Guition JC3248W535 with AHT10 module",
    "buses": {"i2c": {"i2c1": {"sda": 17, "scl": 18}}},
    "modules": {"climate": {"module": "aht10_module", "on": {"i2c.i2c1": {}}, "supply": {"VIN": "3V3"}}}
}
```

- `extends` — плата каталога, к которой добавляется модуль;
- `buses` — шина I2C на выводах разъёма P3: SDA на GPIO 17, SCL на GPIO 18;
- `modules` — модуль AHT10 на этой шине, питание 3,3 В.

Выберите эту плату вместе с компьютером:

```sh
python3 managed_components/jef-sure__boards/tools/board_select.py host --as my_ui_project_jc3248w535 .
```

Повторите пункты 2, 3 и 5 шага 4 и соберите один раз (`idf.py build`): после этого построитель знает экран новой платы.
Модуль подключите по таблице из шага 13.

**Шрифт.** В разделе «Шрифты» нажмите «Добавить шрифт»:

- имя `reading`;
- в «Начертании» наберите `Condensed` и выберите «DejaVu Sans · Condensed Bold»;
- единица «% ширины», число 12.5: построитель напишет, что это 40 пикселей;
- «Ещё знаки» оставьте как есть.

Нажмите «Добавить шрифт» под формой.

**Стиль.** На вкладке «Внешний вид», под «Стилями», в поле «имя нового стиля» введите `reading` и нажмите «Добавить».
Новый стиль берёт первый шрифт проекта, `timer`. Выберите в его `fonts` шрифт `reading`, поставьте `align` — `center` и
отметьте в `flags` `middle`. Вернитесь на вкладку «Виджет».

**Надпись.** Щёлкните в дереве последний контейнер — это нижняя треть — и нажмите «+ Добавить виджет», «Надпись»: она
ляжет внутрь. Дайте ей:

- в «Содержимом»: «Текст» `--.- °C   -- %` (между °C и прочерками три пробела), «Стиль текста» `reading`;
- в «Раскладке»: отметьте «во всю ширину» и «занять остаток»;
- в группе «Для кода программы»: «Имя для программы» `climate`, «Буфер текста, байт» 24, «Сообщения» — «новое имя…» и
  `climate`.

Сохраните: Ctrl+S.

### Что получилось

Нижний контейнер в `main/home.json` теперь такой (порядок ключей может быть другим):

```json
      {
        "kind": "box",
        "flags": ["column", "rest"],
        "children": [
          {
            "kind": "label",
            "id": "climate",
            "flags": ["stretch", "rest"],
            "style": "reading",
            "text": "--.- °C   -- %",
            "text_size": 24,
            "take": "climate"
          }
        ]
      }
```

В `main/main_time.json` рядом со стилем `text` появился второй:

```json
    "reading": {"fonts": ["reading"], "align": "center", "flags": ["middle"]}
```

а в конце `main/CMakeLists.txt` — строки шрифта:

```cmake
dgx_ui_texts(reading_texts reading)
dgx_font_need(reading SIZE 40px BITS 4 POSTSCRIPT DejaVuSansCondensed-Bold TEXTS ${reading_texts} LETTERS "0123456789")  # size: 12.5% of the width
```

Знаки `-`, `.`, `°`, `C` и `%` шрифт берёт из текста надписи, цифры — из `LETTERS`. Буфера в 24 байта хватает и на
`-12.5 °C   100 %`: знак `°` в UTF-8 занимает два байта.

**Программа.** Датчик запускает boards: `board_sensor_start()` находит на плате датчик влажности и запускает его так же,
как это делает его библиотека, а `board_aht10()` отдаёт её дескриптор. Читает программа сама, через библиотеку
k0i05/esp_ahtxx, которую boards добавил в проект вместе с платой. Чтение ждёт датчик около 80 мс, поэтому оно идёт в
отдельной задаче, и цикл страницы не ждёт. Раз в 2 секунды задача шлёт сообщение `MSG_CLIMATE`, а надпись забирает его
в функции `climate()`.

Добавьте третье сообщение в `main/messages.h`:

```c
#pragma once

enum {
    MSG_CLOCK      = 1, /* the ticker of the loop, once a second */
    MSG_WIFI_SETUP = 2, /* a tap on the Wi-Fi sign */
    MSG_CLIMATE    = 3, /* a measurement of the sensor, every 2 s */
};
```

Создайте `main/climate.h`:

```c
#pragma once

#include <stdbool.h>

#include "dgx_ui.h"
#include "dgx_ui_msg.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

/* the take of the label of the sensor: MSG_CLIMATE written into it */
bool climate(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg);

/* the task of the sensor started: every 2 s a measurement, sent to the loop's queue */
void climate_start(QueueHandle_t queue);
```

и `main/climate.c`:

```c
#include "climate.h"

#include "boards.h"
#include "boards_esp_ahtxx.h"
#include "dgx_ui_post.h"
#include "dgx_ui_text.h"
#include "esp_log.h"
#include "freertos/task.h"
#include "messages.h"

static const char *TAG = "climate";

/* one measurement: what the message MSG_CLIMATE carries */
typedef struct {
    float temperature; /* °C */
    float humidity;    /* %RH */
} measurement_t;

/* The sensor started by boards, then read here, through its library: the reading waits for the sensor about 80 ms,
   so it runs in a task of its own, and the loop of the page never waits. The AHT10 asks for 2 s between measurements. */
static void climate_task(void *queue)
{
    board_sensor_t sensor;
    ahtxx_handle_t aht10 = board_sensor_start(BOARD_ROLE_HUMIDITY, &sensor) ? board_aht10(&sensor) : NULL;
    if (!aht10) {
        ESP_LOGW(TAG, "the board has no AHT10");
        vTaskDelete(NULL);
    }
    for (;;) {
        measurement_t now;
        if (ahtxx_get_measurement(aht10, &now.temperature, &now.humidity) == ESP_OK) dgx_ui_post(queue, MSG_CLIMATE, &now, sizeof now);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

void climate_start(QueueHandle_t queue)
{
    xTaskCreate(climate_task, "climate", 4096, queue, 4, NULL);
}

bool climate(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)
{
    measurement_t now;
    if (dgx_ui_msg_copy(msg, MSG_CLIMATE, &now, sizeof now) != ESP_OK) return false;
    dgx_ui_text_printf(ui, i, "%.1f °C   %.0f %%", now.temperature, now.humidity);
    return true;
}
```

В `main/home_names.h` подключите `climate.h`: там объявлена функция `climate()`, которую называет страница.

```c
#pragma once

#include "climate.h"
#include "dgx_ui_msg.h"
#include "wifi_sign.h"

/* the take of the label of the time */
bool timer(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg);
```

В `main/CMakeLists.txt` впишите `climate.c` в `SRCS`:

```cmake
idf_component_register(SRCS "main.c" "wifi_sign.c" "climate.c")
```

В `main/main.c` подключите заголовок:

```c
#include "climate.h"
```

и запустите задачу датчика в `started()`, рядом с очередью значка:

```c
static void started(dgx_ui_t *ui, QueueHandle_t queue, void *ctx)
{
    (void)ui, (void)ctx;
    wifi_sign_queue(queue);
    climate_start(queue);
}
```

На компьютере у boards вместо библиотеки заглушка: датчика нет, `board_aht10()` возвращает `NULL`, задача пишет в журнал
одну строку и заканчивается, а на экране остаются прочерки. Поэтому `#if` в программе не нужен: тот же код собирается и
для платы, и для окна.

Что должно получиться — в шаге 13.

# Справка

## Файлы проекта

| Файл | Кто его пишет | Что в нём |
| --- | --- | --- |
| `main/home.json` | построитель | страница: виджеты и их места |
| `main/main_time.json` | построитель | цвета, стили и облики |
| `main/CMakeLists.txt` | построитель и вы | что собирается: страница, шрифт, картинки, настройки |
| `main/main.c`, `main/messages.h` | вы или агент | программа |
| `main/wifi_sign.*`, `main/home_names.h`, `main/art/` | вы или агент | значок Wi-Fi |
| `main/settings.html` | вы или агент | страница настроек |
| `main/climate.*` | вы или агент | датчик: задача, которая его читает, и функция надписи |
| `components/local-boards/`, `selection.json` | редактор boards или вы | плата программы: JC3248W535 с модулем AHT10 |
| `sdkconfig.defaults` | вы | настройки сборки, общие для всех плат |
| `sdkconfig.defaults.<плата>`, `CMakePresets.json` | `board_select.py` | выбранные платы |

## Если что-то не так

| Что видно | Почему и что делать |
| --- | --- |
| `idf.py: command not found` | ESP-IDF не активирован: команда из шага 1 или терминал «ESP-IDF: Open ESP-IDF Terminal» |
| `IDF_TARGET` не совпадает с целью | терминал остался от прежней платы: откройте новый или выполните `unset IDF_TARGET` |
| агент не видит страниц и инструментов `ui_` | `boards_mcp.py --install` выполнен до dgx-ui: повторите его и перезапустите агента |
| страница построителя не отвечает | сервер перезапустился: попросите у агента новую ссылку или запустите `--serve` снова |
| панель с экраном обрезана | масштаб выбран вручную: в кнопке экрана вверху справа выберите 1× |
| надпись не видна сразу после правки | шрифт переделывается под новые буквы; над панелью в это время написано «делается шрифт…» |
| у стиля `text` нет шрифта | внешний вид сделали раньше шрифта: «Внешний вид», «Стили», `text`, «Добавить шрифт» |
| `'wifi_sign' undeclared` или `'timer' undeclared` | нет `home_names.h` или `HEADERS home_names.h` в `dgx_ui_tree()` |
| `undefined reference to 'wifi_event'` | `wifi_sign.c` не вписан в `SRCS` |
| «облик wifi_sign: рисует программа; здесь рамка с его именем» | это не ошибка: построитель не может нарисовать облик программы |
| на другой плате время мелкое или не помещается | шрифт посчитан для прежнего экрана: в построителе под шрифтом нажмите «Пересчитать» |
| цифры не по центру, программа большая | в строке шрифта стоит `TEXTS home.json`, как писал прежний построитель: замените на `TEXTS ${timer_texts}` и добавьте `dgx_ui_texts()` (шаг 6) |
| `app partition is too small` | в `sdkconfig.defaults` нет строк из шага 10. На ESP-IDF 5 после того, как их дописали, ещё удалите `sdkconfig.<плата>` |
| плата перезагружается снова и снова, в журнале `stack overflow in task main` | в `sdkconfig.defaults` нет строки стека (шаг 1). На ESP-IDF 5 после того, как её дописали, ещё удалите `sdkconfig.<плата>` |
| построитель показывает экран 320 на 240 | новую плату ещё не собирали: `idf.py build`, потом обновите страницу построителя |
| на плате прочерки, в журнале `the board has no AHT10` | модуль не отвечает: проверьте провода по карточке набора, не перепутаны ли SDA и SCL, и что модуль включён в P3 |
| на компьютере прочерки, в журнале `the board has no AHT10` | это не ошибка: у компьютера датчика нет |
| `boards_esp_ahtxx.h: No such file or directory` при сборке на компьютере | boards старше 0.2.7: поднимите версию, как сказано в начале шага 13 |
| редактор ставит модуль не на P3, а провода питания ведёт неизвестно куда | boards старше 0.2.7: поднимите версию, как сказано в начале шага 13 |
| прошивка не подключается к порту | порт держит монитор или агент: закройте монитор, остановите запись журнала |
| часы показывают не то время | пока нет сети, это нормально; при знаке Wi-Fi проверьте часовой пояс |

## Что дальше

- [Начало работы](getting-started.md): программа с датчиком, написанная без построителя.
- [Как это устроено](how-it-works.md): раскладка, сообщения, рисование.
- [Рецепты](cookbook.md): кнопки, списки, ползунки, страницы и переходы.
- [Справочник](api.md): все вызовы и ключи описаний.
