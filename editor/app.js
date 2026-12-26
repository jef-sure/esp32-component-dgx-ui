// The builder's page: the pages of a project and the widgets of the one open, the panel the preview draws with the
// selection outlined over it, the properties of the selected widget, and the texts by hand. No build step: the
// templates are compiled by the Vue of vendor/. dgxUiBuilderMount() mounts it on an element of a page.
'use strict';

const dgxUiBuilderMount = (() => {
    const { computed, ref, watch, nextTick, onMounted, onUnmounted } = Vue;
    const { LOAD_CODES, SCREENS, ZOOMS, DEPTHS } = dgxUiBuilderStore;
    // what the loader's codes mean, as dgx_ui_load.h says
    const CODE_WORDS = {
        SYNTAX: 'not JSON, a string not well-formed UTF-8, or a value of the wrong type for its key',
        VERSION: 'no "dgx-ui", or one that is not 1',
        KEY: 'a key unknown, or twice in one object',
        KIND: 'no kind, or one unknown',
        FIELD: 'a key of no meaning for the kind',
        RANGE: 'a number out of its range, a fraction or an exponent',
        NAME_BAD: 'a name of a character not allowed, or longer than 23',
        UNKNOWN: 'a name its table has not',
        NO_LOOK: 'no look said, and the looks name none for the kind',
        NO_STYLE: 'a text, and no style to draw it in',
        TOO_DEEP: 'nested deeper than the loader goes',
        MEMORY: 'the memory smaller than the need',
        NODES: 'no memory for more widgets',
        ID: 'an id on a second widget, or too many ids',
        MISSING: 'what an appearance must say is not said',
    };
    const NEW_NAME = '\u0000new', NULL_NAME = '\u0000null', ABSENT = '', ADD_FONT = '\u0000font', IMPORT_PNG = '\u0000png';
    // the names a person reads for the words of the format: the kinds of widgets, and the looks and draws of the library;
    // a list shows the name and, after it, the word the file holds
    const KIND_WORDS = { box: 'Box', frame: 'Frame', label: 'Label', picture: 'Picture', icon: 'Icon', list: 'List', switch: 'Switch',
                         slider: 'Slider', button: 'Button', input: 'Input field', dropdown: 'Dropdown', own: 'The program\'s own', radio: 'Radio button',
                         chart: 'Chart' };
    // the kinds of the palette, by what they are for; a kind of the format in none is put under the last
    const PALETTE = { text: ['label', 'input'], controls: ['button', 'switch', 'radio', 'slider', 'dropdown', 'list'], pictures: ['picture', 'icon'],
                      values: ['chart'], layout: ['box', 'frame', 'own'] };
    const PALETTE_WORDS = { text: 'Text', controls: 'Controls', pictures: 'Pictures', values: 'Values', layout: 'Layout' };
    // the elements of the palette that are no kind of their own: a kind with keys of a start, a chart an "own" of the look
    // chart with a series and the name of its values
    const ELEMENTS = { chart: { kind: 'own', keys: { look: 'chart', data: 'chart_values', want: ['100%', 80],
                                                     series: [{ name: 'Values', kind: 'line' }] } } };
    // a small drawing of each kind for the palette, 28 by 20
    const KIND_ICONS = {
        label: '<text x="14" y="15" text-anchor="middle" font-size="13" fill="currentColor" font-family="system-ui">Aa</text>',
        input: '<rect x="3" y="4" width="22" height="12" rx="2" fill="none" stroke="currentColor"/><path d="M7 7v6" stroke="currentColor"/>',
        button: '<rect x="3" y="4" width="22" height="12" rx="2" fill="currentColor" opacity=".55"/>',
        switch: '<rect x="5" y="5" width="18" height="10" rx="5" fill="none" stroke="currentColor"/><circle cx="18" cy="10" r="3" fill="currentColor"/>',
        radio: '<circle cx="14" cy="10" r="6" fill="none" stroke="currentColor"/><circle cx="14" cy="10" r="2.5" fill="currentColor"/>',
        slider: '<path d="M3 10h22" stroke="currentColor"/><rect x="15" y="5" width="3" height="10" fill="currentColor"/>',
        dropdown: '<rect x="3" y="4" width="22" height="12" rx="2" fill="none" stroke="currentColor"/><path d="M17 9l3 3 3-3" fill="none" stroke="currentColor"/>',
        list: '<path d="M4 5h20M4 10h20M4 15h20" stroke="currentColor"/>',
        picture: '<rect x="5" y="3" width="18" height="14" fill="none" stroke="currentColor"/><path d="M5 15l6-6 4 4 3-2 5 5" fill="none" stroke="currentColor"/>',
        icon: '<rect x="9" y="5" width="10" height="10" fill="none" stroke="currentColor"/><path d="M9 5l10 10M19 5L9 15" stroke="currentColor"/>',
        box: '<rect x="4" y="3" width="20" height="14" fill="none" stroke="currentColor" stroke-dasharray="3 2"/>',
        frame: '<rect x="4" y="3" width="20" height="14" rx="2" fill="none" stroke="currentColor" stroke-width="2"/>',
        own: '<text x="14" y="15" text-anchor="middle" font-size="13" fill="currentColor" font-family="ui-monospace,monospace">{ }</text>',
        chart: '<path d="M4 3v14h21" fill="none" stroke="currentColor"/><path d="M5 14l5-5 4 3 5-7 5 4" fill="none" stroke="currentColor" stroke-width="1.5"/>',
    };
    // the tabs of the pane beside the panel: the widget selected, the page's files, its appearance, its names file
    const TAB_WORDS = { properties: 'Widget', page: 'Page', appearance: 'Appearance', names: 'Names' };
    // what a widget that draws nothing lacks, said on its stand-in (store.js standIns)
    const STAND_IN_WORDS = { picture: 'no picture chosen yet', children: 'an empty box', look: 'no look yet' };
    const LOOK_WORDS = { box: 'Plain box', frame: 'Frame', nine: 'Frame of nine pictures', scroll: 'Scrolling box', text: 'One line of text',
                         lines: 'Several lines of text', hand_lines: 'Handwriting', button: 'Button', picture_button: 'Button with a picture',
                         choice: 'Radio or switch as a button',
                         switch: 'Switch', checkbox: 'Checkbox', radio: 'Radio button', slider: 'Slider', list: 'List', dropdown: 'Dropdown',
                         input: 'Input field', level: 'Level bar', ring: 'Ring scale', ring_dial: 'Dial', chart: 'Chart', picture: 'Picture, 1 bit', indexed: 'Picture, 4 or 8 bits',
                         rgb565: 'Picture, 16 bits', soft_picture: 'Picture with soft edges', spinner: 'Spinner' };
    // the properties of a widget by their names for a person, the key of the file in the title; a key not here shows itself
    const FIELD_WORDS = { kind: 'Kind', id: 'Name for the program', flags: 'Layout and behaviour', state: 'At the start', look: 'Look',
                          style: 'Text style', text: 'Text', text_size: 'Text buffer, bytes', lines: 'Lines', value: 'Value', picture: 'Picture',
                          min: 'Least', max: 'Greatest', step: 'Step', tag: 'Tag', pad: 'Padding', gap: 'Gap', at: 'Place', want: 'Size',
                          on_event: 'Events', tick_ms: 'Tick, ms', take: 'Messages', ctx: 'Data for the function', editor: 'Notes of the editors',
                          data: 'The chart\'s values', series: 'Series', mark: 'Mark on the ring' };
    // the properties grouped by what a person is doing; a key of no group goes into Other, after them
    const FIELD_GROUPS = { content: ['text', 'style', 'lines', 'picture', 'value', 'mark', 'data', 'series', 'min', 'max', 'step'], layout: ['flags', 'at', 'want', 'pad', 'gap'],
                           look: ['look', 'state'], code: ['id', 'on_event', 'tick_ms', 'take', 'ctx', 'tag', 'text_size'] };
    const GROUP_WORDS = { content: 'Content', layout: 'Layout', look: 'Look', code: 'For the program’s code', other: 'Other' };
    // what is set for the program's code, said in the heading of its folded group
    const CODE_SAID_WORDS = { id: 'name {0}', on_event: 'events {0}', tick_ms: 'a tick each {0} ms', take: 'messages {0}', ctx: 'data {0}', tag: 'tag {0}',
                              text_size: 'a buffer of {0} bytes' };
    // the two numbers of a pair, by what they are
    const PAIR_WORDS = { at: ['↔ across', '↕ down'], want: ['↔ wide', '↕ tall'] };
    // what each property does, in a line: the title of its name, and a line under it while it is being edited
    // the same of a page of a program in Tcl, where the script takes up its widgets
    const TCL_FIELD_HINTS = { id: 'the name the script takes the widget up by, with a dot before it: .volume of volume',
                              on_event: 'the script\'s procedure told of the widget\'s events, its value the last word',
                              value: 'the script\'s variable that holds the widget\'s number',
                              mark: 'the script\'s variable that holds a second number, shown as a dot on the ring',
                              take: 'a function of C: a program in Tcl has none',
                              ctx: 'the words the procedure is given before the value',
                              data: 'the values of the chart: the script takes it up by chart -id and pushes them' };
    const FIELD_HINTS = { kind: 'what the widget is: a box, a label, a button and so on',
                          id: 'the name the program finds the widget by',
                          flags: 'how the widget lays out what is in it, and how it answers a finger',
                          state: 'hidden or disabled when the page is shown',
                          look: 'what draws the widget: a look of the library, of the appearance or of the program',
                          style: 'a style of the appearance: the font and the alignment of the text',
                          text: 'the text shown; the program changes it when it has a buffer',
                          text_size: 'the bytes of the buffer the program writes the text into',
                          lines: 'how many lines the text takes; 1 when not set',
                          value: 'the program\'s variable that holds the widget\'s number: a slider\'s place, a switch on or off',
                          mark: 'the program\'s variable that holds a second number, shown as a dot on the ring: the temperature now, beside the one asked for',
                          picture: 'a picture the program names',
                          min: 'the least value', max: 'the greatest value',
                          step: 'how much a key or a finger changes the value at a time',
                          tag: 'a number for the program: its function tells the widgets apart by it',
                          pad: 'room inside the widget at its edges',
                          gap: 'room between the widgets inside it',
                          at: 'where in its box: across and down from the upper left corner; a negative number from the far edge',
                          want: 'the width and the height; 0 or not set: the size of what it holds',
                          on_event: 'the program\'s function told of taps, presses and ticks',
                          tick_ms: 'every so many ms its on_event is told DGX_UI_EVENT_TICK',
                          take: 'the program\'s function the messages of the loop are given to',
                          ctx: 'what the program\'s function is given with each event',
                          editor: 'kept by the tools that edit the page; the board reads nothing of it',
                          data: 'the program\'s dgx_ui_chart_data_t that holds the values of the series',
                          series: 'the lines of the chart: each its name in the legend, how it is drawn, its scale' };
    // a series of a chart, its words as a person reads them
    const SERIES_KIND_WORDS = { line: 'line', curve: 'curve', bars: 'bars' };
    const SERIES_FLAG_WORDS = { area: 'area', right: 'right scale', hidden: 'hidden' };
    const SERIES_FLAG_HINTS = { area: 'the area under the line filled', right: 'the values of the scale on the right', hidden: 'not drawn, nor counted in a scale' };
    // the words of flags and of the state, as a person reads them, the word of the file in the title
    const FLAG_WORDS = { column: 'in a column', row: 'in a row', stretch: 'to the full width', rest: 'take the rest', relative: 'from the touch',
                         drag: 'dragged', canvas: 'a canvas of its own', repeat: 'repeat while held', scroll: 'scrolled', swipe: 'swiped',
                         hidden: 'hidden', disabled: 'disabled' };
    const FLAG_HINTS = { column: 'the widgets in it one under another',
                         row: 'the widgets in it side by side',
                         stretch: 'across its column as wide as the column, across its row as tall as the row',
                         rest: 'along its column or row, all the room the others leave',
                         relative: 'a slider moved by the way the finger goes, from wherever it went down',
                         drag: 'a button dragged up or down as well as pressed, as the knob of a scroll bar',
                         canvas: 'the widget has a canvas of its own, made after the layout',
                         repeat: 'a button told again and again while it is held, as the + of a stepper',
                         scroll: 'a column whose widgets may be taller than it: a window over them and a scroll bar',
                         hidden: 'not shown until the program shows it',
                         disabled: 'shown, and answers no finger until the program enables it' };
    // the stand-ins the preview says it draws, told to a person; the agent reads the preview's own words
    const NOTE_WORDS = [
        { match: /^draw (\S+): the program's own, a frame with the look's name$/, text: 'draw {0}: the program draws it; here a frame with the look\'s name' },
        { match: /^look (\S+): the program's own, a frame with its name$/, text: 'look {0}: the program draws it; here a frame with its name' },
        { match: /^font (\S+): no file for (.+), (\S+) stands in, its measures not the board's$/,
          text: 'font {0}: no file for {1}; {2} drawn in its place, its measures not the board\'s' },
        { match: /^picture (\S+): a crossed square of 16 pixels stands in$/, text: 'picture {0}: the program gives it; here a crossed square' },
        { match: /^picture (\S+): a crossed square stands in$/, text: 'picture {0}: the program gives it; here a crossed square' },
        { match: /^picture (\S+): @(\S+), its file not given \(the build makes it\): a crossed square stands in$/,
          text: 'picture {0}: its file {1} is made by a build; a crossed square until then' },
        { match: /^style of a text that names none: the program's own, TerminusTTFMedium12 stands in$/,
          text: 'a text with no style: here in Terminus 12, on the board in the style the program gives' },
        { match: /^style (\S+): the program's own, TerminusTTFMedium12 stands in$/, text: 'style {0}: the program\'s; here in Terminus 12' },
    ];
    // the look a widget of a kind takes when it names none: the library's own for a box, a frame and a label, else the
    // look the table names by the kind's word
    const DEFAULT_LOOKS = { box: 'box', frame: 'frame', label: 'text' };
    // what a name field's two choices besides the names mean, by its key: not said, and null
    const ABSENT_WORDS = { style: 'the first style' };
    const NULL_WORDS = { look: 'none: not drawn' };
    const KEY_NAMES = ['Next', 'Prev', 'Activate', 'Back', 'More', 'Less']; // DGX_UI_KEY_*, in their order
    // what the program was told, said for a person (DGX_UI_EVENT_*)
    const EVENT_WORDS = { ACTIVATED: 'activated', CHANGED: 'the value is {0}', FOCUS: 'focused', BACK: 'back', EDIT: 'its editor is asked for',
                          TICK: 'a tick', NO_MEMORY: 'no memory', SHOWN: 'shown', COVERED: 'covered' };
    // the page's longer texts, each its own key of the translations
    const LONG_TEXTS = {
        pointsOfFrame: 'Points of the frame the project declares by dgx_fonts_scale(): the page in points grows with the font on every ' +
                       'display, as DGX makes the font at the build.',
        noFontsYet: 'No font of the project yet: texts are drawn in the fonts DGX ships, Terminus 12 among them. Add one: the builder ' +
                    'writes its line dgx_font_need() into the CMakeLists and draws it at once, and the build makes the same font.',
        fontsByBuild: 'These fonts are made by a build, and drawn once it has made them: a font of a face by its PostScript name and a size ' +
                      'in pixels or in points the builder makes at once when served, by python3 managed_components/jef-sure__dgx-ui/tools/dgx_ui_serve.py.',
        noAppearance: 'No appearance: the texts take the style the program gives in C. An appearance holds the colours, the styles with ' +
                      'their fonts, and the looks; the program then packs its colours (docs: dgx_ui_appearance.h).',
        noAppearanceShort: 'No appearance yet: the colours of the page, and the fonts of its texts. Make one:',
        lookBrought: 'A program in Tcl whose line dgx_ui_tcl_program() names no LOOK is drawn on the appearance dgx-ui brings, ' +
                     'looks/default_look.json of its copy in the project. Making it this program\'s copies it beside the line as look.json ' +
                     'and puts LOOK look.json in the line; from then on the builder edits it.',
        scriptAwaits: 'What the page names and the script defines: a procedure for each handler, told of the widget\'s events with ' +
                      'its value the last of its words, and a variable for each value. Added empty, before the line that loads the page; ' +
                      'nothing the script has is changed.',
        fontFirst: 'Add a font first: the style text of the appearance then takes it.',
        appearanceByHand: 'This page has no appearance, and its call in the CMakeLists is not one the builder can add it to: the line ' +
                          'dgx_ui_appearance() and APPEARANCE in the page\'s call are written by hand.',
        appearanceAtRunTime: 'A page read at run time: the appearance it is tried on is chosen in the Page tab.',
        namesNone: 'This page has no names file, so its names follow the rule: a value volume is the program\'s variable volume, an event ' +
                   'is its function of that name. A names file says otherwise, name by name, and names the program\'s own looks and pictures.',
        noStyleFont: 'The project has no font yet: Add a font opens its form under Fonts, and the font added goes into this style.',
        textSize: 'The size of the buffer the program writes the text into by dgx_ui_text_set(), in bytes of UTF-8, its ending 0 among ' +
                  'them: a Latin letter takes 1, a Cyrillic one 2, a mark such as « or — 2 or 3, so fewer letters fit than bytes. A longer ' +
                  'text is cut. Not set: the text is constant.',
        sizeNoId: 'The text has a buffer, and the program reaches the widget by no id and no handler: give it an id, or an on_event that ' +
                  'writes it.',
        idNoSize: 'The program finds the widget by its id, and its text is constant: dgx_ui_text_set() changes nothing. For a text the ' +
                  'program writes, set text_size.',
        tickMs: 'Every so many ms the widget\'s on_event is told DGX_UI_EVENT_TICK: a clock, a reading shown anew. The loop wakes for it.',
        tickConstant: 'The widget ticks and its text is constant: its handler cannot change it. For a text it writes, set text_size.',
        tickNoHandler: 'The widget ticks and nobody hears it: give it an on_event, the program\'s function told DGX_UI_EVENT_TICK.',
        ctxNoHandler: 'The widget\'s ctx is given to its on_event with each event: with no on_event nothing reads it. Remove it, or ' +
                      'give the widget an on_event.',
        markNoRing: 'The mark is a dot on a ring scale or a dial, "Ring scale" and "Dial" among the looks: the look of this widget draws none. ' +
                    'Remove it, or give the widget such a look.',
        // the same, short, shown under the field: the long one its title
        markNoRingShort: 'Does nothing: only a ring scale and a dial draw a mark.',
        ctxNoHandlerShort: 'Does nothing: there is no on_event, "Events", to get it.',
        textSizeShort: 'Bytes of its buffer, of UTF-8 and the ending 0: a Cyrillic letter takes 2. Not set: a constant text.',
        sizeNoIdShort: 'A buffer, and nothing writes it: give it a "Name for the program" (id), or "Events" (on_event).',
        idNoSizeShort: 'Its text is constant: set "Text buffer" (text_size) for the program to change it.',
        tickMsShort: 'Every so many ms its "Events" function (on_event) is told DGX_UI_EVENT_TICK.',
        shownValue: 'A value for the panel alone, as if the program wrote it into this name: a bar, a ring or an icon shown as it ' +
                    'will look. Nothing is written into the page; on the board the program writes the variable. Empty: 0.',
        tickConstantShort: 'Its text is constant: set "Text buffer" (text_size), so that its function can change it.',
        tickNoHandlerShort: 'Nobody hears its tick: give it "Events" (on_event).',
        atColumnShort: 'In a column only the first number is used: uncheck "in a column" of the box to place it freely.',
        atRowShort: 'In a row only the second number is used: uncheck "in a row" of the box to place it freely.',
        atColumn: 'In a column only the first number of at is used, across: the box stacks its children one under another. Uncheck ' +
                  '"column" of the box to place each where it asks.',
        atRow: 'In a row only the second number of at is used, down: the box stacks its children side by side. Uncheck "row" of the box ' +
               'to place each where it asks.',
        styleFonts: 'A font reaches a text through a style of the page\'s appearance: Appearance, Styles, its fonts.',
        start: 'Open a project\'s directory. The builder reads its CMakeLists for dgx_ui_tree(), dgx_ui_names() and dgx_ui_appearance(), ' +
               'finds the other descriptions of pages in it, and takes the fonts DGX writes into build/.',
        local: 'Nothing leaves the page: the preview runs in it, and a file is written only when you save it.',
        asking: 'These descriptions were written by hand. Saving writes them in the builder\'s form: the keys of a widget in one order, ' +
                'two spaces of indent, a short widget on one line. What they hold stays as written, strings and numbers too.',
        opened: 'On the screen: the page "{0}", opened by an action; clicks select nothing in it.',
        unread: 'The text does not read: {0}, at byte {1}.',
        broken: 'As it is now, the appearance is refused, or the pages drawn on it are: these. Save anyway, or cancel and mend it.',
        boardsCopy: 'The page of jef-sure/boards is this project\'s main one, and holds this builder: python3 {0}/tools/boards_mcp.py --serve, ' +
                    'or the boards MCP server of your agent.',
        boards: 'The page of jef-sure/boards is this project\'s main one, and holds this builder: the boards MCP server of your agent, or ' +
                'tools/boards_mcp.py --serve of jef-sure/boards.',
        noPages: 'No page yet. The first one starts from an example, or empty: at the right.',
        noComponent: 'A new page goes into the folder of a component, main/ or components/<name>/, whose CMakeLists calls ' +
                     'idf_component_register(), and is made where the builder writes files in place: open the project\'s folder, or serve it.',
    };

    function useWords() {
        const store = dgxUiBuilderStore();
        const t = (text, ...values) => dgxUiTranslate(store.language, text, ...values);
        // a verdict of the loader in words: null when taken
        const verdictText = (verdict) => {
            if (!verdict || verdict.code === 0) return null;
            if (verdict.code < 0) return verdict.said;
            const code = LOAD_CODES[verdict.code] ?? String(verdict.code);
            const named = verdict.name ? ` "${verdict.name}"` : '';
            return t('{0} at byte {1}{2}: {3}', `DGX_UI_LOAD_${code}`, verdict.offset, named, t(CODE_WORDS[code] ?? 'refused'));
        };
        // a kind, a look or a draw by its name and its word: "Button · button"; a name of the project's own as it is
        const kindName = (kind) => (KIND_WORDS[kind] ? t(KIND_WORDS[kind]) : kind);
        const lookName = (look) => (LOOK_WORDS[look] ? t(LOOK_WORDS[look]) : look);
        const fieldName = (key) => (FIELD_WORDS[key] ? t(FIELD_WORDS[key]) : key);
        const fieldHint = (key) => (store.page?.script && TCL_FIELD_HINTS[key] ? t(TCL_FIELD_HINTS[key]) : FIELD_HINTS[key] ? t(FIELD_HINTS[key]) : '');
        const flagName = (word) => (FLAG_WORDS[word] ? t(FLAG_WORDS[word]) : word);
        const flagHint = (word) => (FLAG_HINTS[word] ? `${word}: ${t(FLAG_HINTS[word])}` : word);
        // a note of the preview in the person's words, the page it is of before it; one not known as the preview said it
        const noteText = (note) => {
            const [, page, rest] = note.match(/^page (\S+): (.*)$/) ?? [null, null, note];
            const known = NOTE_WORDS.find((one) => one.match.test(rest));
            const said = known ? t(known.text, ...rest.match(known.match).slice(1)) : rest;
            return page ? t('page {0}: {1}', page, said) : said;
        };
        // a widget as the tree and a button name it: its kind in words, its id
        const widgetName = (item) => kindName(item.kind) + (item.id ? ` #${item.id}` : '');
        // a text as the builder shows it in a line of its own: each icon of the font of the icons by its name, [wifi]
        const shownText = (text) => {
            if (typeof text !== 'string' || !/[\ue000-\uf8ff]/u.test(text)) return text;
            if (store.icons === null) store.loadIcons();
            return text.replace(/[\ue000-\uf8ff]/gu, (c) => (store.iconName(c) ? `[${store.iconName(c)}]` : c));
        };
        return { store, t, verdictText, LONG_TEXTS, kindName, lookName, fieldName, fieldHint, flagName, flagHint, noteText, widgetName, shownText };
    }

    // ---- the pages of the project and the widgets of the one open ----

    // the size of a font: pixels, a percent of the screen's width or height, or points of the frame of the project's
    // dgx_fonts_scale(), the pixels it is there beside it; the unit first. A change of the unit keeps the size while the
    // number is the form's own, and keeps the number once it is typed: 31.25 typed and "% of the width" chosen after it is
    // 31.25 % of the width
    const FontSize = {
        props: { modelValue: { type: Object, required: true } },
        emits: ['update:modelValue'],
        setup(props, { emit }) {
            const words = useWords(), store = words.store;
            const plan = computed(() => store.sizePlan(props.modelValue));
            const byHand = ref(false);
            const typed = (value) => ((byHand.value = true), emit('update:modelValue', { ...props.modelValue, value }));
            const choose = (unit) => {
                if (byHand.value) return emit('update:modelValue', { ...props.modelValue, unit });
                const { pixels } = plan.value;
                const value = unit === 'px' ? pixels : unit === 'pt' ? Math.max(1, Math.round((pixels * 16) / (store.unitOf(store.project?.scale) * 16)))
                    : Math.round((pixels / store.screen[unit]) * 10000) / 100;
                emit('update:modelValue', { unit, value });
            };
            return { ...words, plan, typed, choose, LONG_TEXTS };
        },
        template: `
            <label class="font-size">{{ t('Size') }}
                <select :value="modelValue.unit" @change="choose($event.target.value)" :aria-label="t('Size')">
                    <option value="px">{{ t('pixels') }}</option><option value="width">{{ t('% of the width') }}</option>
                    <option value="height">{{ t('% of the height') }}</option>
                    <option v-if="store.project?.scale || modelValue.unit === 'pt'" value="pt" :title="t(LONG_TEXTS.pointsOfFrame)">{{ t('points of the frame') }}</option></select>
                <input type="number" :value="modelValue.value" @input="typed($event.target.value)" min="0" step="any"></label>
            <p v-if="(plan.percent || plan.unit === 'pt') && !plan.wrong" class="note size-said">{{ t('{0} px on this screen, {1}x{2}', plan.pixels, store.screen.width, store.screen.height) }}</p>
        `,
    };

    // an element brought into view in its pane alone: a page that hosts the builder keeps its own scroll, its header
    // where it is
    const showInPane = (element) => {
        const pane = element?.closest('.pane');
        if (!pane) return;
        const top = element.getBoundingClientRect().top - pane.getBoundingClientRect().top + pane.scrollTop;
        pane.scrollTop = Math.max(0, top - pane.clientHeight / 3);
    };

    const TreePane = {
        components: { FontSize },
        setup() {
            const words = useWords(), store = words.store;
            const label = (item) => words.widgetName(item) + (item.text !== null ? ` "${words.shownText(item.text)}"` : '');
            // the palette: where its widget goes, into the box selected or after the widget selected, both offered for a box
            // that has a place after it; a kind picked added there, the palette closed
            const selectedItem = computed(() => store.tree.find((one) => one.key === store.selection.join('.')) ?? null);
            const canInto = computed(() => !!selectedItem.value && store.holding.includes(selectedItem.value.kind));
            const canAfter = computed(() => store.selection.length > 0);
            const into = ref(true);
            watch(() => store.palette, (open) => open && (into.value = true));
            const goesInto = computed(() => canInto.value && (into.value || !canAfter.value));
            const paletteKinds = computed(() => {
                const kinds = [...(store.format?.kinds ?? []), ...Object.keys(ELEMENTS).filter((one) => store.format?.kinds.includes(ELEMENTS[one].kind))];
                const placed = Object.values(PALETTE).flat();
                return Object.entries(PALETTE).map(([group, list], k, all) => ({ group, kinds: [...list.filter((one) => kinds.includes(one)),
                    ...(k === all.length - 1 ? kinds.filter((one) => !placed.includes(one)) : [])] }));
            });
            const pick = (kind) => store.addChild(ELEMENTS[kind]?.kind ?? kind, goesInto.value ? 'into' : 'after', ELEMENTS[kind]?.keys) && (store.palette = false);
            const onKey = (event) => {
                if (event.key === 'ArrowUp' || event.key === 'ArrowDown') {
                    event.preventDefault();
                    store.selectNext(event.key === 'ArrowUp' ? -1 : 1);
                }
            };
            const isSelected = (item) => item.key === store.selection.join('.');
            const isRefused = (item) => store.refusedPath !== null && item.key === store.refusedPath.join('.');
            // the size of a need changed: the one open, its size as typed
            const sizing = ref(null), sizeTyped = ref({ value: 16, unit: 'px' });
            const sizePlan = computed(() => store.sizePlan(sizeTyped.value));
            const startSizing = (need) => {
                sizing.value = need.name;
                sizeTyped.value = need.percent ? { value: need.percent.value, unit: need.percent.of } : { value: need.size, unit: need.unit === 'pt' ? 'pt' : 'px' };
            };
            const applySize = async (need) => {
                if (!sizePlan.value.wrong && (await store.setFontSize(need, sizePlan.value))) sizing.value = null;
            };
            const sizeSaid = (need) => (need.percent.of === 'width' ? t('{0}% of the width', need.percent.value) : t('{0}% of the height', need.percent.value));
            const stale = computed(() => store.project.fontNeeds.filter((need) => store.sizeHere(need) !== null));
            const { t } = words;
            const fontState = (need) => store.fontsNow[need.name] ?? { state: need.made === 'now' ? 'making' : 'build', said: '' };
            return { ...words, label, selectedItem, canInto, canAfter, into, goesInto, paletteKinds, pick, PALETTE_WORDS, KIND_ICONS, onKey, isSelected, isRefused,
                     fontState, sizing, sizeTyped, sizePlan, startSizing, applySize, sizeSaid, stale, ICONS_FACE: dgxUiBuilderStore.ICONS_FACE };
        },
        template: `
            <nav class="pane tree">
                <details open class="pages">
                    <summary>{{ t('Pages') }} <span class="note">{{ store.project.pages.length }}</span></summary>
                    <button v-for="page in store.project.pages" :key="page.path" class="node" :class="{ here: page.path === store.current }"
                            :title="page.from ? t('made by {0}', page.from) : t('read at run time')" @click="store.choose(page.path)">
                        {{ page.path }}<span v-if="store.dirtyPaths.includes(page.path)" class="dot" :title="t('not saved')"></span>
                    </button>
                    <p v-if="!store.project.pages.length" class="note">{{ t(store.canAddPage ? LONG_TEXTS.noPages : LONG_TEXTS.noComponent) }}</p>
                    <button v-if="store.canAddPage && store.project.pages.length" class="new-page-button" :class="{ here: store.gallery }"
                            @click="store.openGallery()">{{ t('+ New page') }}</button>
                </details>
                <details open class="fonts">
                    <summary>{{ t('Fonts') }} <span class="note">{{ store.project.fontNeeds.length }}</span></summary>
                    <p v-if="!store.project.fontNeeds.length" class="note">{{ t(LONG_TEXTS.noFontsYet) }}</p>
                    <div v-for="need in store.project.fontNeeds" :key="need.name" class="font-need" :title="t('made by {0}', need.from ?? need.implied)">
                        <span class="font-name">{{ need.name }}</span>
                        <span class="note">{{ need.postscript === ICONS_FACE ? 'Material Symbols Rounded, ' + t('icons of dgx-ui') : need.postscript ?? need.dgx ?? '' }}{{ need.size ? ' ' + need.size + (need.unit ?? '') : '' }}{{ need.percent ? ' (' + sizeSaid(need) + ')' : '' }}{{ need.bits > 1 ? ', ' + need.bits + ' ' + t('bits') : '' }}</span>
                        <span :class="fontState(need).state === 'refused' ? 'wrong' : 'note'">{{ fontState(need).state === 'made' ? t('on the panel')
                            : fontState(need).state === 'making' ? t('being made…') : fontState(need).state === 'build' ? t('made by a build')
                            : fontState(need).state === 'empty' ? t('nothing to draw in it yet') : t('not made') }}</span>
                        <button v-if="store.canSizeFont && need.made === 'now' && !need.implied && sizing !== need.name" class="size-button" @click="startSizing(need)">{{ t('Size…') }}</button>
                        <button v-if="store.canAddFont && need.from" class="remove-font" :title="t('its lines taken out of {0}', need.from.split(':')[0])"
                                @click="store.removeFont(need.name)">{{ t('Remove') }}</button>
                        <div v-if="fontState(need).said" class="wrong said-font">{{ fontState(need).said }}</div>
                        <div v-if="store.sizeHere(need) !== null && sizing !== need.name" class="wrong said-font size-here">
                            {{ t('{0} px on this screen, {1}x{2}', store.sizeHere(need), store.screen.width, store.screen.height) }}
                            <button v-if="store.canSizeFont" @click="store.setFontSize(need, { size: store.sizeHere(need), percent: need.percent })">{{ t('Recount') }}</button></div>
                        <div v-if="sizing === need.name" class="new-page new-font sizing">
                            <font-size v-model="sizeTyped"></font-size>
                            <p v-if="sizePlan.wrong" class="wrong">{{ t(sizePlan.wrong[0], ...sizePlan.wrong.slice(1)) }}</p>
                            <button @click="applySize(need)" :disabled="!!sizePlan.wrong">{{ t('Apply') }}</button>
                            <button @click="sizing = null">{{ t('Cancel') }}</button>
                        </div>
                    </div>
                    <button v-if="store.canSizeFont && stale.length > 1" class="new-page-button recount" @click="store.recountFonts()">{{ t('Recount all for {0}x{1}', store.screen.width, store.screen.height) }}</button>
                    <p v-if="store.project.fontNeeds.some((need) => fontState(need).state === 'build')" class="note">{{ t(LONG_TEXTS.fontsByBuild) }}</p>
                    <p v-if="store.project.fontNeeds.length" class="note">{{ t(LONG_TEXTS.styleFonts) }}</p>
                    <button v-if="store.canAddFont" class="new-page-button" :class="{ here: !!store.fontForm }" @click="store.openFontForm()">{{ t('Add a font') }}</button>
                </details>
                <div v-if="store.example" class="start-from">
                    <div class="heading">{{ t('Start from') }}</div>
                    <button v-for="one in store.examples ?? []" :key="one.key" class="node" :class="{ here: one.key === store.example.key }"
                            @click="store.lookAt(one.key)">{{ t(one.name) }}</button>
                    <button class="node" @click="store.allExamples()">{{ t('An empty page') }}</button>
                </div>
                <div v-else-if="store.current" class="widgets" tabindex="0" @keydown="onKey">
                    <div class="heading">{{ t('Widgets') }}</div>
                    <template v-if="store.selected">
                        <button class="add-button" :aria-expanded="store.palette" @click="store.palette = !store.palette">+ {{ t('Add a widget') }}</button>
                        <div v-if="store.palette" class="palette" role="dialog" :aria-label="t('Add a widget')">
                            <div class="where"><span>{{ t('It goes:') }}</span>
                                <span v-if="canInto && canAfter" class="seg">
                                    <button :class="{ here: into }" @click="into = true">{{ t('Into {0}', widgetName(selectedItem)) }}</button>
                                    <button :class="{ here: !into }" @click="into = false">{{ t('After it') }}</button></span>
                                <strong v-else>{{ goesInto ? t('Into {0}', widgetName(selectedItem)) : t('After {0}', widgetName(selectedItem)) }}</strong>
                                <button class="close" :title="t('Close (Esc)')" :aria-label="t('Close (Esc)')" @click="store.palette = false">×</button></div>
                            <template v-for="one in paletteKinds" :key="one.group">
                                <h3>{{ t(PALETTE_WORDS[one.group]) }}</h3>
                                <div class="kinds"><button v-for="kind in one.kinds" :key="kind" :data-kind="kind" @click="pick(kind)">
                                    <svg viewBox="0 0 28 20" aria-hidden="true" v-html="KIND_ICONS[kind] ?? ''"></svg>{{ kindName(kind) }}</button></div>
                            </template>
                        </div>
                        <div class="operations">
                            <button @click="store.move(-1)" :disabled="!store.selection.length" :title="t('Up')" :aria-label="t('Up')">↑</button>
                            <button @click="store.move(1)" :disabled="!store.selection.length" :title="t('Down')" :aria-label="t('Down')">↓</button>
                            <button @click="store.wrap()" :title="t('in a box of its own')">{{ t('Wrap') }}</button>
                            <button @click="store.copy()" :disabled="!store.selection.length" :title="t('a copy after it, with no name for the program') + ' (Ctrl+D)'">{{ t('Copy') }}</button>
                            <button class="delete" @click="store.remove()" :disabled="!store.selection.length" :title="'Delete'">{{ t('Delete') }}</button>
                        </div>
                    </template>
                    <p v-if="store.readError" class="wrong">{{ t(LONG_TEXTS.unread, t(store.readError.why), store.readError.byte) }}
                        <button @click="store.showText('page')">{{ t('Show the text') }}</button></p>
                    <button v-for="item in store.tree" :key="item.key" class="node" :class="{ here: isSelected(item), refused: isRefused(item) }"
                            :style="{ paddingLeft: (6 + 14 * item.depth) + 'px' }" @click="store.select(item.path), store.setTab('properties')">{{ label(item) }}</button>
                </div>
                <p v-if="store.boardsLine && store.project?.boards" class="note boards">{{ store.project.boards.copy
                    ? t(LONG_TEXTS.boardsCopy, store.project.boards.copy) : t(LONG_TEXTS.boards) }}</p>
                <details class="project">
                    <summary>{{ t('The project') }}</summary>
                    <p v-if="store.project.board">{{ t('Board of the preset: {0}', store.project.board) }}<span v-if="store.project.boardScreen">,
                        {{ store.project.boardScreen.width }}x{{ store.project.boardScreen.height }} ({{ store.project.boardScreen.from }})</span></p>
                    <div v-if="store.project.fontDirs.length">
                        <label>{{ t('Fonts of a build') }}
                            <select :value="store.project.fontDir" @change="store.setFontDir($event.target.value)">
                                <option v-for="one in store.project.fontDirs" :key="one.dir" :value="one.dir">{{ one.dir }}</option>
                            </select></label>
                        <ul class="said"><li v-for="one in store.verdicts.fonts" :key="one.name" :class="{ wrong: one.verdict.code }">
                            {{ one.name }}<span v-if="one.verdict.code">: {{ one.verdict.said }}</span></li></ul>
                    </div>
                    <ul class="said">
                        <li v-for="(note, i) in store.project.notes" :key="'n' + i">{{ t(note.text, ...note.values) }}</li>
                    </ul>
                    <div v-if="store.project.notUnderstood.length">
                        <div class="heading">{{ t('Not understood, choose by hand') }}</div>
                        <ul class="said"><li v-for="(one, i) in store.project.notUnderstood" :key="'u' + i">
                            <code>{{ one.file }}:{{ one.line }}</code> <code>{{ one.text }}</code>: {{ t(one.why, ...one.values) }}</li></ul>
                    </div>
                </details>
            </nav>
        `,
    };

    // ---- the panel ----

    const CanvasPane = {
        setup() {
            const words = useWords(), store = words.store;
            const canvas = ref(null), section = ref(null);
            let frame = 0, down = false, watcher = null;
            const draw = () => {
                const image = store.image(), element = canvas.value;
                if (!image || !element) return;
                if (element.width !== image.width || element.height !== image.height) element.width = image.width, element.height = image.height;
                element.getContext('2d').putImageData(image, 0, 0);
            };
            const tick = (now) => {
                if (store.paint(now)) draw();
                frame = requestAnimationFrame(tick);
            };
            // the zoom fitted to the room the panel has, while the person has chosen none
            const fit = () => section.value && store.fitZoom(section.value.clientWidth - 16);
            onMounted(() => {
                frame = requestAnimationFrame(tick);
                if (typeof ResizeObserver === 'function') (watcher = new ResizeObserver(fit)).observe(section.value);
                fit();
            });
            onUnmounted(() => (cancelAnimationFrame(frame), watcher?.disconnect()));
            watch(() => store.screen.width, fit);
            // a page of only its root, drawn and taken: what to do next, said on the panel
            const empty = computed(() => store.tree.length === 1 && store.verdicts.page?.code === 0 && store.shown === '');
            // the fonts being made, said on the panel: a text in one is not drawn until it is
            const making = computed(() => (store.project?.fontNeeds ?? []).filter((need) => store.fontsNow[need.name]?.state === 'making').map((need) => need.name));
            const at = (event) => {
                const box = canvas.value.getBoundingClientRect();
                return [Math.floor((event.clientX - box.left) / store.zoom), Math.floor((event.clientY - box.top) / store.zoom)];
            };
            const pressed = (event) => {
                if (!store.trying) return store.selectAt(...at(event));
                down = true;
                canvas.value.setPointerCapture?.(event.pointerId);
                store.pointer(...at(event), true, performance.now());
            };
            const moved = (event) => down && store.pointer(...at(event), true, performance.now());
            const released = (event) => {
                if (!down) return;
                down = false;
                store.pointer(...at(event), false, performance.now());
            };
            const outline = computed(() => {
                const box = store.box, zoom = store.zoom;
                if (!box) return null;
                const pixels = (value) => value + 'px';
                return { left: pixels(box.x * zoom), top: pixels(box.y * zoom),
                         width: pixels(Math.max(1, box.w * zoom)), height: pixels(Math.max(1, box.h * zoom)) };
            });
            const stale = computed(() => !store.verdicts.page || store.verdicts.page.code !== 0);
            // the widgets that draw nothing yet, each a dashed place on the panel naming its kind and what it lacks
            const standIns = computed(() => (store.trying ? [] : store.standIns).map((one) => ({
                ...one, style: { left: one.x * store.zoom + 'px', top: one.y * store.zoom + 'px', width: Math.max(40, one.width * store.zoom) + 'px' } })));
            const firstStep = (kind) => (store.select([]), store.addChild(kind));
            // a page that cannot be drawn: why in words, where as a line and a column, and the ways out; the loader's own words kept
            const refusal = computed(() => {
                const verdict = store.verdicts.page, place = store.refusedPlace();
                if (!store.readError && !(verdict?.code > 0)) return null;
                const code = store.readError ? null : LOAD_CODES[verdict.code];
                const nearest = code === 'KIND' && verdict.name ? dgxUiNearestWord(verdict.name, store.format?.kinds ?? []) : null;
                const reason = store.readError ? words.t(LONG_TEXTS.unread, words.t(store.readError.why), store.readError.byte)
                    : code === 'KIND' && verdict.name ? words.t('“{0}” is not a kind of widget.', verdict.name) +
                        (nearest ? ' ' + words.t('The nearest kind is “{0}”.', nearest) : '')
                    : words.t(CODE_WORDS[code] ?? 'refused') + (verdict.name ? ` (“${verdict.name}”)` : '');
                return { reason, nearest, place, loader: store.readError ? `${store.readError.why}, byte ${store.readError.byte}` : words.verdictText(verdict) };
            });
            // an event in words: the widget as its row of the tree, and what the program was told
            const eventText = (line) => {
                const told = /^told (\d+) ([A-Z_]+)(?: page (\S+))?(?: (-?\d+))?$/.exec(line);
                if (!told) return line;
                const [, index, what, page, value] = told;
                const item = page ? null : (store.example ? store.example.tree ?? [] : store.tree)[+index];
                const who = item ? words.widgetName(item) + (item.text ? ` “${words.shownText(item.text.split('\n')[0])}”` : '') : words.t('widget {0} of {1}', index, page ?? '?');
                return `${who}: ${EVENT_WORDS[what] ? words.t(EVENT_WORDS[what], value ?? '') : what}`;
            };
            const copied = ref(false);
            const copyLoader = async () => {
                try {
                    await navigator.clipboard.writeText(refusal.value.loader);
                    copied.value = true;
                } catch {
                    copied.value = false;
                }
            };
            // the screen the panel shows and its zoom, in the panel's bar; its fields under its button, over the panel
            const screenOpen = ref(false);
            const screenOf = (key, value) => store.setScreen({ ...store.screen, [key]: +value });
            const chooseScreen = (label) => {
                const screen = SCREENS.find((one) => one.label === label);
                if (screen) store.setScreen({ ...screen, unit: store.screen.unit });
            };
            const screenLabel = computed(() => SCREENS.find((one) => one.width === store.screen.width && one.height === store.screen.height)?.label ?? '');
            return { ...words, canvas, section, pressed, moved, released, outline, stale, empty, making, standIns, firstStep, refusal, copied, copyLoader,
                     eventText, screenOpen, screenOf, chooseScreen, screenLabel, KEY_NAMES, STAND_IN_WORDS, SCREENS, DEPTHS, ZOOMS };
        },
        template: `
            <section class="pane panel" ref="section">
                <div class="toolbar">
                    <template v-if="store.example">
                        <button class="all-examples" @click="store.allExamples()">‹ {{ t('All examples') }}</button>
                        <span class="heading example-name">{{ t(store.example.name ?? store.example.key) }}</span>
                    </template>
                    <template v-else>
                    <label><input type="radio" :checked="!store.trying" @change="store.setTrying(false)"> {{ t('Select') }}</label>
                    <label><input type="radio" :checked="store.trying" @change="store.setTrying(true)"> {{ t('Try') }}</label>
                    </template>
                    <span class="screen">
                        <button class="screen-button" :class="{ here: screenOpen }" :aria-expanded="screenOpen" @click="screenOpen = !screenOpen"
                                :title="t('The screen the panel shows: the board\\'s, read from the project')">
                            {{ store.screen.width }}×{{ store.screen.height }} · {{ store.screen.depth }} {{ t('bits') }} ▾</button>
                        <select class="zoom" :value="store.zoom" @change="store.setZoom($event.target.value)" :aria-label="t('Zoom')" :title="t('Zoom')">
                            <option v-for="zoom in ZOOMS" :key="zoom" :value="zoom">{{ zoom }}×</option></select>
                        <span v-if="screenOpen" class="screen-controls">
                            <select :value="screenLabel" @change="chooseScreen($event.target.value)" :aria-label="t('Screen')">
                                <option value="" disabled>{{ t('a screen of its own') }}</option>
                                <option v-for="one in SCREENS" :key="one.label" :value="one.label">{{ one.label }}</option></select>
                            <span><input type="number" min="1" max="4096" :value="store.screen.width" :aria-label="t('Width')"
                                   @change="screenOf('width', $event.target.value)">
                            ×<input type="number" min="1" max="4096" :value="store.screen.height" :aria-label="t('Height')"
                                    @change="screenOf('height', $event.target.value)"></span>
                            <select :value="store.screen.depth" @change="screenOf('depth', $event.target.value)" :aria-label="t('Depth')">
                                <option v-for="depth in DEPTHS" :key="depth" :value="depth">{{ depth }} {{ t('bits') }}</option></select>
                            <label>{{ t('pixels a point') }}
                                <input type="number" min="1" max="16" :value="store.screen.unit"
                                       @change="screenOf('unit', $event.target.value)"></label>
                        </span>
                    </span>
                </div>
                <div class="keys-row">
                    <span v-if="store.trying" class="keys">
                        <button v-for="(name, k) in KEY_NAMES" :key="name" @click="store.key(k)">{{ t(name) }}</button></span>
                    <span v-else class="note">{{ t('A click on the panel selects the widget under it.') }}</span>
                </div>
                <p v-if="store.shown" class="opened">{{ t(LONG_TEXTS.opened, store.shown) }}
                    <button @click="store.openShown()">{{ t('Open it') }}</button> <button @click="store.back()">{{ t('Back') }}</button></p>
                <div v-if="refusal" class="refusal" role="alert">
                    <div class="refusal-heading">{{ t('This page can’t be drawn') }}</div>
                    <p><span v-if="refusal.place">{{ t('Line {0}, column {1}:', refusal.place.line, refusal.place.column) }} </span>{{ refusal.reason }}</p>
                    <p class="acts">
                        <button v-if="refusal.nearest" class="primary" @click="store.mendKind(refusal.nearest)">{{ t('Change it to {0}', refusal.nearest) }}</button>
                        <button @click="store.showText('page')">{{ t('Show it in the text') }}</button>
                        <button @click="store.undo()" :disabled="!store.canUndo">{{ t('Undo the last change') }}</button></p>
                    <details><summary>{{ t('The loader’s words') }}</summary>
                        <code>{{ refusal.loader }}</code> <button @click="copyLoader">{{ copied ? t('Copied') : t('Copy') }}</button></details>
                </div>
                <div class="stage" :style="{ width: store.screen.width * store.zoom + 'px', height: store.screen.height * store.zoom + 'px' }">
                    <canvas ref="canvas" :class="{ stale }" :width="store.screen.width" :height="store.screen.height"
                            :style="{ width: store.screen.width * store.zoom + 'px', height: store.screen.height * store.zoom + 'px' }"
                            @pointerdown="pressed" @pointermove="moved" @pointerup="released"></canvas>
                    <div v-if="outline && !store.trying" class="outline" :style="outline"></div>
                    <button v-for="one in standIns" :key="one.key" class="stand-in" :class="{ here: one.key === store.selection.join('.') }" :style="one.style"
                            @click="store.select(one.path), store.setTab('properties')">{{ kindName(one.kind) }} · {{ t(STAND_IN_WORDS[one.why]) }}</button>
                    <div v-if="empty" class="on-panel empty-page">
                        <p>{{ t('The page is empty. Its first widget:') }}</p>
                        <button @click="firstStep('label')">{{ t('Add a label') }}</button>
                        <button @click="firstStep('button')">{{ t('Add a button') }}</button>
                        <button @click="store.select([]), (store.palette = true)">{{ t('All kinds…') }}</button>
                    </div>
                    <p v-if="making.length" class="on-panel making">{{ t('the font {0} is being made…', making.join(', ')) }}</p>
                </div>
                <p v-if="store.example" class="caption">{{ t('The example itself, not yet written. It answers a touch as it will on the board.') }}</p>
                <p v-else-if="refusal" class="caption">{{ t('The page as it was last drawn') }}</p>
                <p v-else-if="store.sampling" class="caption sampling">{{ t('The page in {0}, {1} px', store.sampling.face, store.sampling.size) }}</p>
                <div v-if="store.events.length" class="events">
                    <div class="heading">{{ t('Events') }}</div>
                    <div v-for="(line, k) in store.events.slice(-10)" :key="store.events.length + '-' + k" class="event" :title="line">{{ eventText(line) }}</div>
                </div>
            </section>
        `,
    };

    // ---- Add a font, in place of the pane beside the panel ----

    // the choice of an icon of the font dgx-ui brings, under the text of a widget: found by its name, each shown in that
    // font; a click makes it the text. The font that draws it on the board is one of the project whose face is the icons
    const ICONS_SHOWN = 120;
    const ICON_FONTS = `${dgxUiBuilderStore.ICON_FAMILY}, sans-serif`; // a field of icons and letters: each in its font
    const IconPicker = {
        props: ['into'], // where a chosen icon goes; none: the text of the widget selected, made that icon
        setup(props) {
            const words = useWords(), store = words.store;
            const query = ref('');
            onMounted(() => store.loadIcons());
            const shown = computed(() => {
                const parts = query.value.trim().toLowerCase().split(/[\s_-]+/).filter(Boolean);
                return (store.icons ?? []).filter(([name]) => parts.every((part) => name.includes(part))).slice(0, ICONS_SHOWN);
            });
            const glyph = (code) => String.fromCodePoint(code);
            const pick = (code) => (props.into ? props.into(glyph(code)) : store.setKey('text', glyph(code), store.fold('text')));
            return { ...words, query, shown, glyph, pick, family: dgxUiBuilderStore.ICON_FAMILY, ICONS_SHOWN };
        },
        template: `
            <div class="icon-picker">
                <input type="search" v-model="query" :placeholder="t('find an icon: wifi, thermostat…')" spellcheck="false" :aria-label="t('Icon')">
                <p v-if="store.icons === null" class="note">{{ t('the icons are being read…') }}</p>
                <p v-else-if="!store.icons.length" class="note">{{ t('no icons here: the builder\\'s server gives them') }}</p>
                <div class="icons">
                    <button v-for="[name, code] in shown" :key="name" :title="name" @click="pick(code)">
                        <span class="glyph" :style="{ fontFamily: family }">{{ glyph(code) }}</span><span class="name">{{ name }}</span></button>
                </div>
                <p v-if="shown.length === ICONS_SHOWN" class="note">{{ t('the first {0}: type more of the name', ICONS_SHOWN) }}</p>
            </div>`,
    };

    const FontForm = {
        components: { FontSize, IconPicker },
        setup() {
            const words = useWords(), store = words.store;
            const form = computed(() => store.fontForm);
            const plan = computed(() => {
                store.version;
                const one = store.fontFormFont();
                return one ? store.newFontPlan(one) : null;
            });
            const shownFaces = computed(() => {
                const parts = (form.value?.filter ?? '').trim().toLowerCase().split(/\s+/).filter(Boolean);
                return (store.faces ?? []).filter((one) => parts.every((part) => `${one.family} ${one.style} ${one.postscript}`.toLowerCase().includes(part)))
                    .slice(0, 300);
            });
            const add = async () => {
                if (plan.value && !plan.value.wrong) await store.addFont(store.fontFormFont());
            };
            // the panel draws the page in the font as it is chosen
            watch(() => JSON.stringify(store.fontForm), () => store.sampleSoon(), { immediate: true });
            // the icons have no digits: the letters the form begins with are let go when they are chosen
            watch(() => form.value?.postscript, (face) => {
                if (face === dgxUiBuilderStore.ICONS_FACE && form.value.letters === '0123456789') form.value.letters = '';
            });
            // the icons the program writes, chosen into the letters besides; a font of icons takes one at least
            const choosingIcon = ref(false);
            const iconNames = computed(() => store.iconsIn(form.value?.letters ?? ''));
            const addIcon = (icon) => {
                if (!form.value.letters.includes(icon)) form.value.letters += icon;
            };
            return { ...words, form, plan, shownFaces, add, choosingIcon, iconNames, addIcon, ICONS_FACE: dgxUiBuilderStore.ICONS_FACE, ICON_FONTS };
        },
        template: `
            <section class="font-form" :class="{ proposed: store.proposal?.kind === 'font' }" role="dialog" :aria-label="t('Add a font')"
                     @keydown.escape="store.closeFontForm()">
                <header><span class="heading">{{ t('Add a font') }}</span>
                    <button class="close" :title="t('Close (Esc)')" :aria-label="t('Close (Esc)')" @click="store.closeFontForm()">×</button></header>
                <p v-if="store.proposal?.kind === 'font'" class="proposed-note">{{ t('The agent filled this in: look it over and press {0}.', t('Add the font')) }}</p>
                <label>{{ t('Name') }} <input type="text" v-model="form.name" spellcheck="false"></label>
                <p class="note">{{ t('A name of C. A text style names the font by it.') }}</p>
                <label>{{ t('Face') }} <input type="text" v-model="form.filter" :placeholder="t('find: DejaVu, mono, bold…')" spellcheck="false"></label>
                <select v-model="form.postscript" size="8" :aria-label="t('Face')">
                    <option v-for="one in shownFaces" :key="one.postscript" :value="one.postscript">{{ one.family }} · {{ one.style }}{{ one.icons ? ' · ' + t('icons of dgx-ui') : '' }}</option></select>
                <p v-if="store.faces && !store.faces.length" class="note">{{ t('the faces of this computer are not known') }}</p>
                <p v-else-if="store.faces" class="note">{{ t('{0} faces of this computer.', store.faces.length) }}
                    {{ store.canMakeFonts ? t('The panel draws the page in the one chosen.') : t('The sample needs the builder’s server.') }}</p>
                <font-size v-model="form.size"></font-size>
                <label>{{ t('Edges') }} <select v-model="form.bits">
                    <option :value="4">{{ t('soft, 4 bits') }}</option><option :value="2">{{ t('soft, 2 bits') }}</option>
                    <option :value="1">{{ t('sharp, 1 bit') }}</option></select></label>
                <label :title="t('characters the program writes at run time, beside the strings of the pages')">{{ t('Letters besides') }}
                    <input type="text" v-model="form.letters" spellcheck="false" :style="form.postscript === ICONS_FACE ? { fontFamily: ICON_FONTS } : null"></label>
                <p class="note">{{ t('Letters the program writes while it runs. The pages\\' own texts are taken by themselves.') }}</p>
                <p v-if="form.postscript === ICONS_FACE" class="note icon-choice">
                    <button :aria-expanded="choosingIcon" @click="choosingIcon = !choosingIcon">{{ t('Icon…') }}</button>
                    <span v-if="iconNames.length">{{ t('icons: {0}', iconNames.join(', ')) }}</span></p>
                <icon-picker v-if="form.postscript === ICONS_FACE && choosingIcon" :into="addIcon"></icon-picker>
                <p v-if="plan?.wrong" class="wrong">{{ t(plan.wrong[0], ...plan.wrong.slice(1)) }}</p>
                <template v-else-if="plan">
                    <p class="note">{{ t('This writes, at the end of {0}:', plan.lists) }}</p>
                    <pre class="writes">{{ plan.lines.join('\\n') }}</pre>
                </template>
                <footer>
                    <button class="primary" @click="add" :disabled="!plan || !!plan.wrong">{{ t('Add the font') }}</button>
                    <button @click="store.closeFontForm()">{{ t('Cancel') }}</button></footer>
            </section>
        `,
    };

    // ---- the gallery: a new page from an example of the pool, or empty ----

    const Gallery = {
        setup() {
            const words = useWords(), store = words.store;
            const section = ref(null);
            const folders = computed(() => store.project?.components ?? []);
            const folder = computed(() => (folders.value.includes(store.newPageFolder) ? store.newPageFolder : folders.value[0] ?? ''));
            const plan = computed(() => store.newPagePlan(store.newPageName.trim(), folder.value));
            const make = async () => {
                if (!plan.value.wrong) await store.newPage(store.newPageName.trim(), folder.value);
            };
            const reaches = (one) => !Array.isArray(one.least) || (store.screen.width >= one.least[0] && store.screen.height >= one.least[1]);
            // each picture into its canvas as it is drawn
            const paint = () => {
                for (const canvas of section.value?.querySelectorAll('canvas[data-key]') ?? []) {
                    const thumb = store.raw.thumbs?.[canvas.dataset.key];
                    if (thumb && canvas.width === thumb.width && canvas.height === thumb.height)
                        canvas.getContext('2d').putImageData(new ImageData(thumb.data, thumb.width, thumb.height), 0, 0);
                }
            };
            watch(() => store.thumbsDrawn, () => nextTick(paint));
            // drawn when the pool comes, and again for another screen
            watch(() => [store.examples, store.screen.width, store.screen.height, store.screen.depth, store.canMakeFonts], () => store.drawThumbs());
            onMounted(() => (store.drawThumbs(), paint()));
            return { ...words, section, folders, folder, plan, make, reaches };
        },
        template: `
            <section class="pane gallery" ref="section">
                <div class="gallery-head"><span class="heading">{{ t('A new page') }}</span>
                    <span class="note">{{ t('Start from an example that works, or from an empty page.') }}</span>
                    <button v-if="store.project.pages.length" class="close" :title="t('Close (Esc)')" :aria-label="t('Close (Esc)')" @click="store.closeGallery()">×</button></div>
                <p v-if="store.examples === null" class="note">{{ t('Examples need the builder’s server.') }}</p>
                <div class="cards">
                    <div v-for="one in store.examples ?? []" :key="one.key" class="card" :data-key="one.key">
                        <canvas :data-key="one.key" :class="{ smaller: store.screen.width >= 320 }" :width="store.screen.width" :height="store.screen.height" aria-hidden="true"></canvas>
                        <button v-if="reaches(one)" class="card-name" @click="store.lookAt(one.key)">{{ t(one.name) }}</button>
                        <span v-else class="card-name">{{ t(one.name) }}</span>
                        <p class="note">{{ t(one.say) }}</p>
                        <p v-if="one.needs?.includes('sensor')" class="note needs">{{ t('Needs a sensor on the board') }}</p>
                        <p v-if="one.needs?.includes('network')" class="note needs">{{ t('Needs Wi-Fi') }}</p>
                        <p v-if="!reaches(one)" class="note">{{ t('Made for screens of {0} × {1} and more', one.least[0], one.least[1]) }}</p>
                    </div>
                    <div v-if="store.canAddPage" class="card empty">
                        <div class="empty-picture" :style="{ aspectRatio: store.screen.width + ' / ' + store.screen.height }"></div>
                        <span class="card-name">{{ t('An empty page') }}</span>
                        <p class="note">{{ t('A box that takes the whole screen. You add the widgets.') }}</p>
                        <div class="new-page" :class="{ proposed: store.proposal?.kind === 'page' }">
                            <p v-if="store.proposal?.kind === 'page'" class="proposed-note">{{ t('The agent filled this in: look it over and press {0}.', t('Make the page')) }}</p>
                            <label>{{ t('Name') }} <input type="text" v-model="store.newPageName" spellcheck="false" @keydown.enter="make"></label>
                            <label v-if="folders.length > 1">{{ t('Component') }} <select v-model="store.newPageFolder">
                                <option v-for="one in folders" :key="one" :value="one">{{ one }}/</option></select></label>
                            <p v-if="plan.wrong" class="wrong">{{ t(plan.wrong[0], ...plan.wrong.slice(1)) }}</p>
                            <p v-else class="note">{{ t('{0}, and {1} at the end of {2}', plan.path, plan.call, plan.lists) }}</p>
                            <button @click="make" :disabled="!!plan.wrong">{{ t('Make the page') }}</button>
                        </div>
                    </div>
                    <p v-else class="note">{{ t(LONG_TEXTS.noComponent) }}</p>
                </div>
            </section>
        `,
    };

    // ---- the sheet of an example looked at: what it is, what it needs, what starting from it writes ----

    const PLAN_WORDS = { page: 'the page', look: 'its colours, text styles and looks', code: 'what the page asks of the program', file: 'a file of the example',
                         picture: 'a picture', display: 'the display on the computer; the chip\'s is yours to set up', lists: '{0} lines that make all of these' };
    const ExampleSheet = {
        setup() {
            const words = useWords(), store = words.store;
            const one = computed(() => store.example);
            const copied = ref('');
            const copy = async (what, text) => {
                try {
                    await navigator.clipboard.writeText(text);
                    copied.value = what;
                } catch {
                    copied.value = '';
                }
            };
            const BOARDS_LINE = 'idf.py add-dependency "jef-sure/boards"';
            const SETUP_LINE = 'idf.py add-dependency "jef-sure/board-setup^0.2.0"';
            return { ...words, one, copied, copy, PLAN_WORDS, BOARDS_LINE, SETUP_LINE };
        },
        template: `
            <aside class="pane properties sheet" :class="{ proposed: store.proposal?.kind === 'example' }">
                <p v-if="store.proposal?.kind === 'example'" class="proposed-note">{{ t('The agent proposes this example: look it over and press {0}.', t('Start from this example')) }}
                    <span v-if="store.proposal.why" class="note">{{ store.proposal.why }}</span></p>
                <div class="heading">{{ t(one.name ?? one.key) }} <span class="note">{{ t('{0} page(s), {1} widgets', one.pages?.length ?? 1, one.widgets ?? 0) }}</span></div>
                <p>{{ t(one.say ?? '') }}</p>
                <div class="group-heading">{{ t('The program’s part') }}</div>
                <p class="note">{{ t(one.code ?? '') }}</p>
                <template v-if="one.needs?.length || !store.project.boards">
                    <div class="group-heading">{{ t('What it needs') }}</div>
                    <template v-if="!store.project.boards">
                        <p class="note">{{ t('boards gives the display and the touch in one line. Without it the builder writes main/display.c, and the display of the chip is yours to set up.') }}</p>
                        <p class="copy-line"><code>{{ BOARDS_LINE }}</code> <button @click="copy('boards', BOARDS_LINE)">{{ copied === 'boards' ? t('Copied') : t('Copy') }}</button></p>
                    </template>
                    <p v-if="one.needs?.includes('sensor')" class="note">{{ t('A sensor of temperature, humidity or CO₂ on the board. A module with one is added in the editor of boards; without it the page still builds and runs, and says “no sensor”.') }}</p>
                    <template v-if="one.needs?.includes('network')">
                        <p class="note">{{ t('Wi-Fi from a phone and the time from the network, by board-setup: a QR code on the display the first time. The component, and in sdkconfig.defaults the lines of the example’s, are yours to add.') }}</p>
                        <p class="copy-line"><code>{{ SETUP_LINE }}</code> <button @click="copy('setup', SETUP_LINE)">{{ copied === 'setup' ? t('Copied') : t('Copy') }}</button></p>
                    </template>
                </template>
                <div class="group-heading">{{ t('Starting from it writes') }}</div>
                <div class="writes plan">
                    <div v-for="row in store.startPlan" :key="row.path" :data-what="row.what"><code>{{ row.path }}</code>
                        <span v-if="row.what === 'main'" class="note">{{ row.state === 'pristine' ? t('not changed by you: it becomes the example’s, which runs the page')
                            : row.state === 'ours' ? t('runs a page of an earlier start: the builder shows the lines to add')
                            : row.state === 'none' ? t('no one main source: the builder shows the lines to add')
                            : t('yours: the builder shows the lines to add') }}</span>
                        <span v-else class="note">{{ t(PLAN_WORDS[row.what], row.count ?? '') }}</span></div>
                </div>
                <details class="main-then"><summary>{{ t('The whole of main.c then') }}</summary><pre class="writes">{{ one.main }}</pre></details>
                <div v-if="store.startRefused.length" class="refusal" role="alert">
                    <p v-for="path in store.startRefused" :key="path">{{ t('{0} is yours, and nothing is written over it.', path) }}</p></div>
                <p class="acts">
                    <button class="primary" :disabled="!store.canStart" @click="store.startFrom(one.key, store.startFolder())">{{ t('Start from this example') }}</button>
                    <button @click="store.allExamples()">{{ t('All examples') }}</button></p>
                <p class="note">{{ t('All of it is written at once, and one Undo takes it back.') }}</p>
            </aside>
        `,
    };

    // ---- the texts by hand ----

    const TextPane = {
        setup() {
            const words = useWords(), store = words.store;
            const area = ref(null);
            const file = computed(() => (store.textPath ? store.files[store.textPath] : null));
            const verdict = computed(() => (store.text === 'page' && store.readError
                ? words.t(LONG_TEXTS.unread, words.t(store.readError.why), store.readError.byte)
                : words.verdictText(store.verdicts[store.text])));
            const putCursor = async () => {
                await nextTick();
                const cursor = store.cursor, element = area.value;
                if (!cursor || !element || cursor.text !== store.text) return;
                element.focus();
                element.setSelectionRange(cursor.at, cursor.at);
                const line = element.value.slice(0, cursor.at).split('\n').length;
                element.scrollTop = Math.max(0, (line - 4) * parseFloat(getComputedStyle(element).lineHeight || '16'));
            };
            watch(() => store.cursor, putCursor);
            onMounted(putCursor);
            const texts = computed(() => ['page', 'names', 'appearance'].filter((which) => which === 'page' || store.page?.[which]));
            return { ...words, area, file, verdict, texts };
        },
        template: `
            <section class="pane texts">
                <div class="toolbar">
                    <button v-for="which in texts" :key="which" :class="{ here: store.text === which }" @click="store.showText(which)">
                        {{ which === 'page' ? t('Page') : which === 'names' ? t('Names file') : t('Appearance') }}</button>
                    <span class="path">{{ store.textPath }}</span>
                    <button class="close" @click="store.view = 'page'">{{ t('Back to the panel') }}</button>
                </div>
                <p v-if="verdict" class="wrong verdict" @click="store.putCursor()" :title="t('the cursor to it')">{{ verdict }}</p>
                <p v-else class="good verdict">{{ t('Taken') }}</p>
                <textarea v-if="file" ref="area" spellcheck="false" :value="file.text"
                          @input="store.setText(store.text, $event.target.value)"></textarea>
            </section>
        `,
    };

    // ---- the properties ----

    // a control of a key, as the format gives its type
    // ---- a picture of PNG files: chosen or dropped, its depth and its name, taken into the names file and the needs ----

    const ImportForm = {
        props: { widget: { type: Array, default: null } }, // the widget the picture is for, which takes it when it is taken
        setup(props) {
            const words = useWords(), store = words.store;
            // PNG files chosen or dropped, given to the import with their bytes
            const imported = async (list) => {
                store.importFor = props.widget ? [...props.widget] : null;
                const files = [];
                for (const file of list) files.push({ name: file.name, bytes: new Uint8Array(await file.arrayBuffer()) });
                await store.importStart(files);
            };
            const chosen = (event) => imported([...event.target.files]).then(() => (event.target.value = ''));
            const dropped = (event) => imported([...event.dataTransfer.files].filter((file) => /\.png$/i.test(file.name)));
            const weight = computed(() => (store.importing ? store.importWeight() : null));
            // the depths the import offers: a mask 4 or 8 bits, a picture with soft edges 16, else any
            const depths = computed(() => (!store.importing?.soft ? [1, 4, 8, 16] : store.importing.mask ? [4, 8] : [16]));
            const users = computed(() => (store.importing ? (store.version, store.importUsers()) : { all: [], other: [] }));
            return { ...words, chosen, dropped, weight, depths, users };
        },
        template: `
            <div class="import-form">
                <p v-if="!store.canImport()" class="note">{{ t('DGX\\'s writer of the project makes a picture: open the project through dgx_ui_serve.py or dgx_ui_mcp.py.') }}</p>
                <p v-else-if="!store.importing" class="import" @dragover.prevent @drop.prevent="dropped($event)">
                    <label class="file">{{ t('Choose PNG files, or drop them here') }}
                        <input type="file" accept="image/png" multiple @change="chosen($event)"></label></p>
                <div v-else class="importing">
                    <p>{{ store.importing.files.map((file) => file.name).join(', ') }}: {{ t('{0} colours', store.importing.colors) }}<span
                       v-if="store.importing.transparent">, {{ t('with holes') }}</span></p>
                    <p><label>{{ t('Its name') }} <input type="text" :value="store.importing.name"
                              @change="store.importSet('name', $event.target.value.trim())"></label>
                       <label>{{ t('Bits a pixel') }} <select :value="store.importing.bits" @change="store.importSet('bits', +$event.target.value)">
                           <option v-for="bits in depths" :key="bits" :value="bits">{{ bits }}</option></select></label></p>
                    <p v-if="store.importing.partly"><label><input type="checkbox" :checked="store.importing.soft"
                              @change="store.importSet('soft', $event.target.checked)"> {{ t('soft edges, as the PNG has them') }}</label></p>
                    <p v-if="store.importing.soft && store.importing.mask" class="note">{{ t('A mask: drawn in the ink of the look soft_picture, its edges soft. 8 bits give smoother edges at twice the bytes.') }}</p>
                    <p v-else-if="store.importing.soft" class="note">{{ t('16 bits with the opacity of every pixel: the look soft_picture draws its edges soft.') }}</p>
                    <p v-if="store.importing.soft && users.other.length" class="note">{{ t('{0} of its widgets on this page are drawn by another look.', users.other.length) }}
                       <button @click="store.importDrawSoft()">{{ t('Draw them by soft_picture') }}</button></p>
                    <p><label v-if="(store.importing.bits === 4 || store.importing.bits === 8) && !store.importing.soft"><input type="checkbox" :checked="store.importing.reduce"
                              @change="store.importSet('reduce', $event.target.checked)"> {{ t('fewer colours where they do not fit') }}</label>
                       <label><input type="checkbox" :checked="store.importing.dither" @change="store.importSet('dither', $event.target.checked)">
                           {{ t('dithered') }}</label>
                       <label v-if="store.importing.bits === 1">{{ t('lit pixels') }} <select :value="store.importing.ink ?? ''"
                              @change="store.importSet('ink', $event.target.value || null)">
                           <option value="">{{ t('the light') }}</option><option value="dark">{{ t('the dark') }}</option></select></label>
                       <label v-if="store.importing.bits === 16 && store.importing.transparent && !store.importing.soft">{{ t('the holes in the colour') }} #<input type="text"
                              class="hex" :value="store.importing.background" @change="store.importSet('background', $event.target.value.trim())"></label></p>
                    <p v-if="store.importing.said" class="wrong">{{ store.importing.said }}</p>
                    <p v-else-if="weight" class="note">{{ t('{0} bytes of flash and {1} of RAM; the panel draws the bytes the board reads', weight.flash, weight.ram) }}</p>
                    <p><button @click="store.importAccept()" :disabled="!store.importing.made">{{ t('Take it') }}</button>
                       <button @click="store.importCancel()">{{ t('Cancel') }}</button></p>
                </div>
            </div>
        `,
    };

    let fieldCount = 0;
    const Field = {
        components: { ImportForm, IconPicker },
        props: ['field'],
        setup(props) {
            const words = useWords(), store = words.store;
            const entry = computed(() => props.field.entry);
            const rawText = (node) => (node && node.t === 'number' ? node.raw : node && node.t === 'string' ? node.value : '');
            const pairText = (k) => (props.field.raw?.t === 'array' ? rawText(props.field.raw.items[k]) : '');
            // a number of points or a percent: its unit by its value, else the one chosen before a value is typed; the field
            // shows the number alone, the unit by its switch; a pair given one number takes 0 for the other
            const units = ref([null, null]);
            const nodeOf = (k) => (k === null ? props.field.raw : props.field.raw?.t === 'array' ? props.field.raw.items[k] : null);
            const unitOf = (k) => {
                const node = nodeOf(k);
                if (node?.t === 'string' && node.value.endsWith('%')) return '%';
                return node?.t === 'number' ? 'pt' : units.value[k ?? 0] ?? 'pt';
            };
            const numberText = (k) => rawText(nodeOf(k)).replace(/%$/, '');
            const withUnit = (text, k) => {
                const typed = String(text).trim();
                return typed === '' || typed.endsWith('%') || unitOf(k) !== '%' ? typed : `${typed}%`;
            };
            const typeNumber = (text) => store.setNumber(props.field.key, withUnit(text, null), fold());
            const typePair = (k, text) => {
                const mine = withUnit(text, k), other = 1 - k;
                let theirs = rawText(nodeOf(other));
                if (mine !== '' && theirs === '') theirs = unitOf(other) === '%' ? '0%' : '0';
                return k === 0 ? store.setPair(props.field.key, mine, theirs, fold()) : store.setPair(props.field.key, theirs, mine, fold());
            };
            const setUnit = (k, unit) => {
                if (unitOf(k) === unit) return;
                if (nodeOf(k)) store.togglePercent(props.field.key, k ?? undefined);
                else units.value[k ?? 0] = unit;
            };
            const fold = () => store.fold(props.field.key);
            const names = computed(() => store.tables[entry.value?.table] ?? []);
            // the looks offered a widget: those whose draw draws its kind, by their names, then the others; a look of the
            // appearance by its name and its draw's
            const looks = computed(() => {
                if (props.field.key !== 'look') return null;
                const kinds = (draw) => store.drawKinds[draw] ?? [];
                const all = names.value.map((name) => {
                    const draw = store.drawOf(name), library = LOOK_WORDS[name] && draw === name;
                    return { name, draw, shown: library ? words.lookName(name) : draw && LOOK_WORDS[draw] ? `${name} — ${words.lookName(draw)}` : name };
                }).sort((a, b) => a.shown.localeCompare(b.shown));
                return { fit: all.filter((one) => kinds(one.draw).includes(props.field.kind)), other: all.filter((one) => !kinds(one.draw).includes(props.field.kind)) };
            });
            // the bytes the widget's text takes in a buffer, its 0 among them, beside text_size
            const textBytes = computed(() => {
                if (props.field.key !== 'text_size') return null;
                const text = store.fields.find((one) => one.key === 'text')?.value;
                return typeof text === 'string' ? new TextEncoder().encode(text).length + 1 : null;
            });
            // a key said that does nothing as the widget stands: a ctx with no on_event to be given it
            const unused = computed(() => {
                if (!props.field.present) return null;
                const present = (key) => !!store.fields.find((one) => one.key === key)?.present;
                if (props.field.key === 'ctx' && !present('on_event')) return 'ctxNoHandler';
                if (props.field.key === 'mark' && !store.drawsMark) return 'markNoRing';
                return null;
            });
            // a text the program would write and could not: a buffer and no id, or an id and no buffer
            const idNote = computed(() => {
                if (props.field.key !== 'id') return null;
                const size = store.fields.find((one) => one.key === 'text_size');
                if (!size) return null;
                const handled = ['on_event', 'take'].some((key) => store.fields.find((one) => one.key === key)?.present);
                if (size.present && !props.field.present && !handled) return 'sizeNoId';
                if (props.field.present && !size.present) return 'idNoSize';
                return null;
            });
            // what tick_ms says: what a tick does, or what keeps it from doing it (no handler; a text it cannot change)
            const tickNote = computed(() => {
                if (props.field.key !== 'tick_ms' || !props.field.present) return 'tickMs';
                const present = (key) => !!store.fields.find((one) => one.key === key)?.present;
                if (!present('on_event')) return 'tickNoHandler';
                if (store.fields.some((one) => one.key === 'text_size') && present('text') && !present('text_size')) return 'tickConstant';
                return 'tickMs';
            });
            const absentText = computed(() => {
                if (props.field.key === 'look') {
                    const word = DEFAULT_LOOKS[props.field.kind] ?? props.field.kind;
                    return '— ' + words.t('by default: {0}', LOOK_WORDS[word] ? words.lookName(word) : word);
                }
                return ABSENT_WORDS[props.field.key] ? '— ' + words.t(ABSENT_WORDS[props.field.key]) : '—';
            });
            const typingNew = ref(false);
            const shownWrong = ref(false); // the value typed for the panel is no whole number
            // the choice of a name field: absent, null, a name of its table, or one typed
            const choice = computed(() => {
                const value = props.field.value;
                if (typingNew.value) return NEW_NAME;
                if (!props.field.present) return ABSENT;
                if (value === null) return NULL_NAME;
                return typeof value === 'string' && names.value.includes(value) ? value : NEW_NAME;
            });
            const choose = (value) => {
                if (value === IMPORT_PNG) return void (store.importFor = [...store.selection]);
                typingNew.value = value === NEW_NAME;
                if (value === NEW_NAME) return;
                if (value === ABSENT) store.removeKey(props.field.key);
                else store.setKey(props.field.key, value === NULL_NAME ? null : value);
            };
            // a name typed: a number for a field that takes one, as typed; empty, the key removed
            const typeName = (text) => {
                if (entry.value?.min !== undefined && /^-?[0-9]/.test(text.trim())) return store.setNumber(props.field.key, text, fold());
                return text === '' ? store.removeKey(props.field.key) : store.setKey(props.field.key, text, fold());
            };
            const one = (value) => JSON.stringify(value);
            // a chart's series: the list as the page has it, each changed as a whole list written again
            const seriesList = computed(() => (Array.isArray(props.field.value) ? props.field.value : []));
            const setSeries = (k, key, value) => {
                const list = seriesList.value.map((series) => ({ ...series }));
                if (value === '' || value === false) delete list[k][key];
                else list[k][key] = value;
                store.setKey('series', list, fold());
            };
            const setDecimals = (k, typed) => (typed === '' ? setSeries(k, 'decimals', '') : /^[0-9]$/.test(typed) && setSeries(k, 'decimals', Number(typed)));
            const addSeries = () => store.setKey('series', [...seriesList.value, { name: '', kind: 'line' }]);
            const removeSeries = (k) => store.setKey('series', seriesList.value.filter((_, at) => at !== k));
            const hint = computed(() => (entry.value ? `${entry.value.min} … ${entry.value.max}` + (entry.value.percent
                ? words.t(', or {0}% … {1}%', entry.value.percent.min, entry.value.percent.max) : '') : ''));
            // the flags that work on the widget as it stands: a box's laying of what it holds, a slider's, a button's, its
            // share of its column or row; one of them said already is offered as well, marked as working nowhere here
            const works = (word, field) => {
                if (word === 'column' || word === 'row') return store.holding.includes(field.kind);
                if (word === 'relative') return field.kind === 'slider';
                if (word === 'drag' || word === 'repeat') return field.kind === 'button';
                if (word === 'stretch' || word === 'rest') return store.parentFlags.includes('column') || store.parentFlags.includes('row');
                return true;
            };
            const said = (field, word) => Array.isArray(field.value) && field.value.includes(word);
            const offered = (entry, field) => entry.words.filter((word) => said(field, word) ||
                (field.key !== 'flags' || works(word, field)) && (!entry.word_kinds?.[word] || entry.word_kinds[word].kinds.includes(field.kind)));
            const idle = (field, word) => field.key === 'flags' && said(field, word) && !works(word, field);
            // stretch across a row is to the row's height: the word says which way it goes here
            const acrossRow = () => store.parentFlags.includes('row') && !store.parentFlags.includes('column');
            const flagWord = (field, word) => (field.key === 'flags' && word === 'stretch' && acrossRow() ? words.t('to the full height') : words.flagName(word));
            const wordHint = (field, word) => words.flagHint(word) + (idle(field, word) ? ` (${words.t('works nowhere here')})` : '');
            // the name of the row is the label of its field: a click on it puts the caret there
            const control = `dgx-ui-field-${++fieldCount}`;
            const pairWord = (k) => (PAIR_WORDS[props.field.key] ? words.t(PAIR_WORDS[props.field.key][k]) : String(k + 1));
            // a picture's row: a PNG imported where the picture is chosen; what is missing first, with the button that makes it
            const importing = computed(() => props.field.key === 'picture' && store.canImport());
            const namesName = computed(() => {
                const folder = store.page?.from?.split('/CMakeLists.txt:')[0], page = store.page?.path.split('/').pop().replace(/\.json$/, '');
                return folder && !store.files[`${folder}/names.txt`] ? 'names' : `${page}_names`;
            });
            // the icons of a text: its characters of the private area read as the names of the icons; the choice opened by
            // its button
            const choosingIcon = ref(false);
            const iconNames = computed(() => {
                const text = props.field.key === 'text' ? props.field.value : null;
                if (typeof text !== 'string' || !/[\ue000-\uf8ff]/u.test(text)) return [];
                if (store.icons === null) store.loadIcons();
                return store.iconsIn(text);
            });
            return { ...words, entry, rawText, pairText, fold, unitOf, numberText, typeNumber, typePair, setUnit, names, choice, choose, typeName, one, hint, offered, flagWord, wordHint, idle,
                     NEW_NAME, NULL_NAME, ABSENT, NULL_WORDS, IMPORT_PNG, looks, absentText, textBytes, idNote, tickNote, unused, shownWrong, control, pairWord,
                     importing, namesName, choosingIcon, iconNames, ICON_FONTS, seriesList, setSeries, setDecimals, addSeries, removeSeries,
                     SERIES_KIND_WORDS, SERIES_FLAG_WORDS, SERIES_FLAG_HINTS };
        },
        template: `
            <div class="field" :data-key="field.key" :class="{ foreign: !entry, absent: !field.present, unused: !!unused }">
                <label class="key" :id="control + '-key'" :for="control" :title="entry ? field.key + ': ' + fieldHint(field.key) : t('a key its kind takes not: the loader refuses it')">{{ entry ? fieldName(field.key) : field.key }}</label>
                <template v-if="!entry">
                    <code class="value">{{ one(field.value) }}</code>
                </template>
                <select v-else-if="entry.type === 'kind'" :id="control" :value="field.value" :class="{ wrong: !store.format.kinds.includes(field.value) }"
                        @change="store.setKey('kind', $event.target.value)">
                    <option v-if="!store.format.kinds.includes(field.value)" :value="field.value">{{ t('{0} — not a kind', String(field.value)) }}</option>
                    <option v-for="kind in store.format.kinds" :key="kind" :value="kind" :title="kind">{{ kindName(kind) }}</option>
                </select>
                <span v-else-if="entry.type === 'words'" class="words">
                    <label v-for="word in offered(entry, field)" :key="word" :data-word="word" :title="wordHint(field, word)" :class="{ idle: idle(field, word) }">
                        <input type="checkbox" :checked="Array.isArray(field.value) && field.value.includes(word)"
                               @change="store.toggleWord(field.key, word)">
                        {{ flagWord(field, word) }}</label>
                </span>
                <span v-else-if="entry.type === 'int'" class="pair">
                    <input type="text" :id="control" :value="entry.percent ? numberText(null) : rawText(field.raw)" :placeholder="t('not set')" :title="hint"
                           @input="entry.percent ? typeNumber($event.target.value) : store.setNumber(field.key, $event.target.value, fold())">
                    <span v-if="entry.percent" class="units">
                        <button :class="{ here: unitOf(null) === 'pt' }" :title="t('in points')" @click="setUnit(null, 'pt')">{{ t('pt') }}</button>
                        <button :class="{ here: unitOf(null) === '%' }" :title="t('in percent')" @click="setUnit(null, '%')">%</button></span>
                </span>
                <span v-else-if="entry.type === 'pair'" class="pair">
                    <label v-for="k in [0, 1]" :key="k" class="one"><span class="axis">{{ pairWord(k) }}</span>
                        <input type="text" :id="k === 0 ? control : undefined" :value="entry.percent ? numberText(k) : pairText(k)" :title="hint"
                               @input="entry.percent ? typePair(k, $event.target.value)
                                       : k === 0 ? store.setPair(field.key, $event.target.value, pairText(1), fold())
                                       : store.setPair(field.key, pairText(0), $event.target.value, fold())">
                        <span v-if="entry.percent" class="units">
                            <button :class="{ here: unitOf(k) === 'pt' }" :title="t('in points')" @click.prevent="setUnit(k, 'pt')">{{ t('pt') }}</button>
                            <button :class="{ here: unitOf(k) === '%' }" :title="t('in percent')" @click.prevent="setUnit(k, '%')">%</button></span>
                    </label>
                </span>
                <span v-else-if="entry.type === 'name'" class="name">
                    <select :id="control" :value="choice" @change="choose($event.target.value)">
                        <option :value="ABSENT">{{ absentText }}</option>
                        <template v-if="looks">
                            <option v-for="one in looks.fit" :key="one.name" :value="one.name" :title="one.name">{{ one.shown }}</option>
                            <option v-if="entry.null" :value="NULL_NAME" title="null">{{ t(NULL_WORDS.look) }}</option>
                            <optgroup v-if="looks.other.length" :label="t('Other looks')">
                                <option v-for="one in looks.other" :key="one.name" :value="one.name" :title="one.name">{{ one.shown }}</option></optgroup>
                        </template>
                        <template v-else>
                            <option v-if="entry.null" :value="NULL_NAME">null</option>
                            <option v-for="name in names" :key="name" :value="name">{{ name }}</option>
                        </template>
                        <option :value="NEW_NAME">{{ entry.min !== undefined ? t('a new name or a number…') : t('a new name…') }}</option>
                        <option v-if="importing" :value="IMPORT_PNG">{{ t('Import a PNG…') }}</option>
                    </select>
                    <input v-if="choice === NEW_NAME" type="text" :aria-labelledby="control + '-key'" @input="typeName($event.target.value)"
                           :value="field.value === null || field.value === undefined ? '' : String(field.value)">
                </span>
                <input v-else-if="entry.type === 'text'" type="text" :id="control" :value="typeof field.value === 'string' ? field.value : ''"
                       :style="iconNames.length ? { fontFamily: ICON_FONTS } : null" @input="store.setKey(field.key, $event.target.value, fold())">
                <span v-else-if="entry.type === 'id'" class="name">
                    <input type="text" :id="control" :value="typeof field.value === 'string' ? field.value : ''" :list="'dgx-ui-builder-ids'"
                           @input="$event.target.value === '' ? store.removeKey('id') : store.setKey('id', $event.target.value, fold())">
                    <datalist id="dgx-ui-builder-ids"><option v-for="name in store.tables.id ?? []" :key="name" :value="name"></option></datalist>
                </span>
                <span v-else-if="entry.type === 'series'" class="series">
                    <span v-for="(series, k) in seriesList" :key="k" class="one-series">
                        <input type="text" :id="k === 0 ? control : undefined" :value="series.name ?? ''" :placeholder="t('its name in the legend')"
                               @input="setSeries(k, 'name', $event.target.value)">
                        <select :value="series.kind ?? 'line'" @change="setSeries(k, 'kind', $event.target.value)">
                            <option v-for="word in entry.series.kinds" :key="word" :value="word">{{ t(SERIES_KIND_WORDS[word] ?? word) }}</option></select>
                        <label v-for="word in ['area', 'right', 'hidden']" :key="word" :title="t(SERIES_FLAG_HINTS[word])">
                            <input type="checkbox" :checked="series[word] === true" @change="setSeries(k, word, $event.target.checked)">{{ t(SERIES_FLAG_WORDS[word]) }}</label>
                        <input type="text" class="decimals" :value="series.decimals ?? ''" :placeholder="t('decimals')"
                               :title="t('digits after the point of the labels of its scale: 254 with 1 is 25.4')" @input="setDecimals(k, $event.target.value)">
                        <input type="text" class="unit" :value="series.unit ?? ''" :placeholder="t('unit')" :title="t('written after every label of its scale')"
                               @input="setSeries(k, 'unit', $event.target.value)">
                        <button class="remove" :disabled="seriesList.length < 2" :title="t('the series removed')" @click="removeSeries(k)">×</button>
                    </span>
                    <button v-if="seriesList.length < entry.series.most" @click="addSeries()">+ {{ t('a series') }}</button>
                </span>
                <code v-else class="value">{{ field.present ? one(field.value) : '' }}</code>
                <button v-if="field.present && field.key !== 'kind'" class="remove" :title="t('the key removed')"
                        @click="store.removeKey(field.key)">×</button>
                <p v-if="field.key === 'text' && entry?.type === 'text'" class="note icon-choice">
                    <button :aria-expanded="choosingIcon" @click="choosingIcon = !choosingIcon">{{ t('Icon…') }}</button>
                    <span v-if="iconNames.length">{{ t('icons: {0}', iconNames.join(', ')) }}</span></p>
                <icon-picker v-if="choosingIcon && field.key === 'text'"></icon-picker>
                <div v-if="importing" class="drop">
                    <template v-if="store.importNeeds().length">
                        <p class="note">{{ t('A PNG is imported once the page has these:') }}</p>
                        <p v-if="store.importNeeds().includes('names')" class="note"><button @click="store.addNames(namesName, true)">{{ t('Begin a names file') }}</button>
                            {{ t('the page names its pictures there') }}</p>
                        <p v-if="store.importNeeds().includes('images')" class="note"><button @click="store.addImages()">{{ t('Begin a file of pictures') }}</button>
                            {{ t('the build makes the pictures it lists') }}</p>
                    </template>
                    <import-form v-else :widget="store.selection"></import-form>
                </div>
                <p v-if="entry && fieldHint(field.key) && !['text_size', 'tick_ms'].includes(field.key)" class="note field-hint">{{ fieldHint(field.key) }}</p>
                <p v-if="unused" class="note wrong unused-note" :title="t(LONG_TEXTS[unused])">{{ t(LONG_TEXTS[unused + 'Short']) }}</p>
                <p v-if="field.key === 'id' && idNote" class="note wrong id-note" :title="t(LONG_TEXTS[idNote])">{{ t(LONG_TEXTS[idNote + 'Short']) }}</p>
                <p v-if="field.key === 'tick_ms'" class="note tick-note" :class="{ wrong: tickNote !== 'tickMs' }" :title="t(LONG_TEXTS[tickNote])">
                    {{ t(LONG_TEXTS[tickNote + 'Short']) }}</p>
                <p v-if="['value', 'mark'].includes(field.key) && field.present && typeof field.value === 'string' && field.value" class="note shown-value"
                   :title="t(LONG_TEXTS.shownValue)">
                    <label>{{ t('On the panel:') }}
                        <input type="text" inputmode="numeric" :value="store.shownValues[field.value] ?? ''" placeholder="0"
                               :class="{ wrong: shownWrong }"
                               @input="shownWrong = !store.setShownValue(field.value, $event.target.value) && $event.target.value.trim() !== ''"></label></p>
                <p v-if="field.key === 'text_size'" class="note text-size-note" :title="t(LONG_TEXTS.textSize)">{{ t(LONG_TEXTS.textSizeShort) }}
                    <span v-if="textBytes !== null" :class="{ wrong: field.present && typeof field.value === 'number' && textBytes > field.value }">
                        {{ t('The text now takes {0} bytes with its 0.', textBytes) }}</span></p>
                <p v-if="field.key === 'at' && store.parentFlags.includes('column')" class="note at-note" :title="t(LONG_TEXTS.atColumn)">
                    {{ t(LONG_TEXTS.atColumnShort) }}</p>
                <p v-else-if="field.key === 'at' && store.parentFlags.includes('row')" class="note at-note" :title="t(LONG_TEXTS.atRow)">
                    {{ t(LONG_TEXTS.atRowShort) }}</p>
            </div>
        `,
    };

    // ---- the appearance by its forms ----

    // a field of the appearance at a path, as the module describes its kind: a colour of the appearance's, null where it
    // may be, a number in its bounds, a word, flags, a list of bands; one the format does not describe is shown as text
    const LookField = {
        props: ['path', 'field', 'node', 'hint'],
        setup(props) {
            const words = useWords(), store = words.store;
            const value = computed(() => (props.node === undefined ? undefined : window.DgxUiDescription.shown(props.node)));
            const colors = computed(() => (store.look ? window.DgxUiAppearance.namesOf(store.look, 'colors') : []));
            const fold = () => store.lookFold(props.path);
            const choose = (choice) => store.setLook(props.path, choice === ABSENT ? undefined : choice === NULL_NAME ? null : choice);
            const numberText = (node) => (node && node.t === 'number' ? node.raw : node && node.t === 'string' ? node.value : '');
            const flag = (word, on) => {
                const now = Array.isArray(value.value) ? value.value.filter((one) => typeof one === 'string' && one !== word) : [];
                const next = on ? [...now, word] : now;
                store.setLook(props.path, next.length ? next : undefined);
            };
            const bands = computed(() => (props.node && props.node.t === 'array' ? props.node.items : []));
            const choice = computed(() => (props.node === undefined ? ABSENT : value.value === null ? NULL_NAME : String(value.value)));
            return { ...words, value, colors, fold, choose, numberText, flag, bands, choice, ABSENT, NULL_NAME,
                     one: (node) => JSON.stringify(window.DgxUiDescription.shown(node)) };
        },
        template: `
            <div class="field" :class="{ absent: node === undefined }">
                <span class="key" :title="hint || field.type">{{ field.name }}</span>
                <select v-if="field.type === 'color' || field.type === 'color_or_under'" :value="choice" @change="choose($event.target.value)">
                    <option :value="ABSENT">{{ colors[field.unsaid] ? t('by default: {0}', colors[field.unsaid]) : '—' }}</option>
                    <option v-if="field.type === 'color_or_under'" :value="NULL_NAME">{{ t('null, what lies under') }}</option>
                    <option v-for="name in colors" :key="name" :value="name">{{ name }}</option>
                    <option v-if="typeof value === 'string' && !colors.includes(value)" :value="value">{{ value }}</option>
                </select>
                <input v-else-if="field.type === 'number'" type="text" :value="numberText(node)" :placeholder="field.min + ' … ' + field.max"
                       @input="store.setLookNumber(path, $event.target.value, fold())">
                <input v-else-if="field.type === 'bool' || field.type === 'bit' || field.type === 'part'" type="checkbox" :checked="value === true"
                       @change="store.setLook(path, $event.target.checked ? true : undefined)">
                <select v-else-if="field.type === 'word'" :value="choice" @change="choose($event.target.value)">
                    <option :value="ABSENT">—</option>
                    <option v-for="word in field.words" :key="word" :value="word">{{ word }}</option>
                </select>
                <span v-else-if="field.type === 'flags'" class="words">
                    <label v-for="word in field.words" :key="word">
                        <input type="checkbox" :checked="Array.isArray(value) && value.includes(word)" @change="flag(word, $event.target.checked)">
                        {{ word }}</label>
                </span>
                <span v-else-if="field.type === 'picture'" class="name">
                    <select v-if="!store.lookFormat?.by_rule" :value="choice" @change="choose($event.target.value)">
                        <option :value="ABSENT">—</option>
                        <option v-for="one in store.lookFormat?.pictures ?? []" :key="one.name" :value="one.name">
                            {{ one.name }} ({{ one.count }}{{ one.count < field.min ? ', ' + t('fewer than {0}', field.min) : '' }})</option>
                        <option v-if="typeof value === 'string' && !(store.lookFormat?.pictures ?? []).some((one) => one.name === value)" :value="value">
                            {{ value }}</option>
                    </select>
                    <input v-else type="text" :value="typeof value === 'string' ? value : ''" :placeholder="t('a picture of the program\\'s, {0} at least', field.min)"
                           @input="store.setLook(path, $event.target.value === '' ? undefined : $event.target.value, fold())">
                </span>
                <span v-else-if="field.type === 'font'" class="name">
                    <input type="text" :value="typeof value === 'string' ? value : ''" list="dgx-ui-builder-fonts"
                           @input="store.setLook(path, $event.target.value === '' ? (field.null ? null : undefined) : $event.target.value, fold())">
                </span>
                <select v-else-if="field.type === 'hand'" :value="choice" @change="choose($event.target.value)">
                    <option :value="ABSENT">—</option>
                    <option v-for="hand in store.lookFormat?.hands ?? []" :key="hand" :value="hand">{{ hand }}</option>
                    <option v-if="typeof value === 'string' && !(store.lookFormat?.hands ?? []).includes(value)" :value="value">{{ value }}</option>
                </select>
                <span v-else-if="field.type === 'bands'" class="bands">
                    <span v-for="(band, k) in bands" :key="k" class="band">
                        <input type="text" :value="band.t === 'array' ? numberText(band.items[0]) : ''" :title="t('the values below it')"
                               @input="store.setLookNumber([...path, k, 0], $event.target.value, store.lookFold([...path, k, 0]))">
                        <select :value="band.t === 'array' && band.items[1]?.t === 'string' ? band.items[1].value : ABSENT"
                                @change="store.setLook([...path, k, 1], $event.target.value)">
                            <option v-for="name in colors" :key="name" :value="name">{{ name }}</option></select>
                        <button @click="store.moveLookItem(path, k, -1)" :disabled="k === 0">↑</button>
                        <button @click="store.moveLookItem(path, k, 1)" :disabled="k + 1 === bands.length">↓</button>
                        <button class="remove" @click="store.removeLookItem(path, k)">×</button>
                    </span>
                    <button @click="store.insertLookItem(path, bands.length, [0, colors[0] ?? 'ink'])">{{ t('Add a band') }}</button>
                </span>
                <code v-else class="value">{{ node === undefined ? '' : one(node) }}</code>
                <button v-if="node !== undefined && field.type !== 'bands'" class="remove" :title="t('the key removed')"
                        @click="store.setLook(path, undefined)">×</button>
            </div>
        `,
    };

    const AppearancePane = {
        components: { LookField },
        setup() {
            const words = useWords(), store = words.store;
            const appearance = window.DgxUiAppearance, describe = window.DgxUiDescription;
            const colorNames = window.DgxUiPreview.colorNames();
            const made = computed(() => store.project?.appearances.find((one) => one.path === store.page?.appearance)?.from ?? null);
            const verdict = computed(() => {
                const short = store.appearanceShort;
                if (short) return words.t('{0}: {1} pictures needed, the table\'s "{2}" has {3}', short.field, short.need, short.name, short.count);
                return words.verdictText(store.verdicts.appearance);
            });
            const entriesOf = (section) => {
                const object = store.look ? describe.valueOf(store.look, section) : null;
                return object && object.t === 'object' ? object.entries : [];
            };
            const twice = (node) => node && node.t === 'object' && new Set(node.entries.map(([key]) => key.value)).size !== node.entries.length;
            const colors = computed(() => entriesOf('colors').map(([key, node]) => {
                const text = node.t === 'string' ? node.value : '';
                const hex = appearance.HEX.test(text.toLowerCase()) ? text.toLowerCase() : '#000000';
                return { name: key.value, text, hex, painter: appearance.PAINTERS.includes(key.value),
                         named: appearance.namesOfColor(hex, colorNames), bad: node.t !== 'string' };
            }));
            const styles = computed(() => entriesOf('styles').map(([key]) => key.value));
            const looks = computed(() => entriesOf('looks').map(([key]) => key.value));
            const picked = (section) => (store.pick[0] === section ? store.pick[1] : null);
            const pickedNode = (section) => {
                const name = picked(section);
                return name === null ? null : appearance.nodeAt(store.look, [section, name]) ?? null;
            };
            const style = computed(() => (store.look ? pickedNode('styles') : null));
            const look = computed(() => (store.look ? pickedNode('looks') : null));
            const variants = computed(() => {
                const fonts = style.value && style.value.t === 'object' ? describe.valueOf(style.value, 'fonts') : null;
                return fonts && fonts.t === 'array' ? fonts.items : [];
            });
            const styleFields = computed(() => (store.lookFormat?.style ?? []).filter((field) => field.name !== 'fonts'));
            const draw = computed(() => {
                const node = look.value && look.value.t === 'object' ? describe.valueOf(look.value, 'draw') : null;
                return node && node.t === 'string' ? node.value : null;
            });
            const described = computed(() => store.lookFormat?.draws.find((one) => one.draw === draw.value) ?? null);
            const params = computed(() => (look.value && look.value.t === 'object' ? describe.valueOf(look.value, 'params') : undefined));
            const paramOf = (name) => (params.value && params.value.t === 'object' ? describe.valueOf(params.value, name) : undefined);
            const lookKeysAsText = computed(() => (look.value && look.value.t === 'object'
                ? look.value.entries.map(([key]) => key.value).filter((key) => !['draw', 'fill', 'params'].includes(key)) : []));
            const isAt = (section, name) => store.appearanceAt && store.appearanceAt[0] === section && store.appearanceAt[1] === name;
            const atDepth = (hex) => appearance.colorAtDepth(hex, store.screen.depth);
            // the browser's picker gives a colour at every move: taken once a frame, the last one
            let pending = null;
            const pickColor = (name, hex) => {
                const first = pending === null;
                pending = { name, hex };
                if (!first) return;
                (window.requestAnimationFrame ?? ((call) => setTimeout(call, 16)))(() => {
                    const { name: at, hex: value } = pending;
                    pending = null;
                    store.setColor(at, value, store.lookFold(['colors', at]));
                });
            };
            const fresh = ref(0); // the names typed shown anew after a rename not done
            const plan = ref(null);
            const rename = (section, from, to) => {
                to = to.trim();
                if (!to || to === from) return void ++fresh.value;
                if (section === 'colors') return void (store.renameEntry(section, from, to) || ++fresh.value);
                const said = store.renamePlan(section, from, to);
                if (!said.taken && !said.refused.length && (said.pages.length || said.warnings.length)) plan.value = { section, from, to, ...said };
                else if (!store.renameEntry(section, from, to)) ++fresh.value;
            };
            const confirmRename = () => {
                const { section, from, to } = plan.value;
                plan.value = null;
                if (!store.renameEntry(section, from, to)) ++fresh.value;
            };
            const cancelRename = () => {
                plan.value = null;
                ++fresh.value;
            };
            const widgetCount = (pages) => pages.reduce((sum, page) => sum + page.widgets.length, 0);
            const newColor = ref(''), newStyle = ref(''), newLook = ref(''), newDraw = ref('');
            const addColor = () => {
                if (store.addEntry('colors', newColor.value.trim(), '#808080')) newColor.value = '';
            };
            const addStyle = () => {
                const font = store.lookFormat?.fonts[0] ?? 'body';
                if (store.addEntry('styles', newStyle.value.trim(), { fonts: [font] })) newStyle.value = '';
            };
            const addLook = () => {
                const name = newLook.value.trim() || newDraw.value;
                if (newDraw.value && store.addLook(name, newDraw.value)) newLook.value = '';
            };
            const variantText = (node) => (node.t === 'string' ? node.value : '');
            // a variant's font chosen of the project's, or Add a font opened for it
            const chooseFont = (k, select, now) => {
                if (select.value !== ADD_FONT) return store.setLook(['styles', picked('styles'), 'fonts', k], select.value);
                select.value = now; // the list shows the font it has until one is added
                store.askFont(picked('styles'), k);
            };
            const fontShown = (name) => {
                const need = store.project?.fontNeeds.find((one) => one.name === name);
                return need ? `${name} — ${need.postscript ?? need.dgx ?? ''}${need.size ? ' ' + need.size + (need.unit ?? '') : ''}` : name;
            };
            // the fields of a scrolling box's look, in words
            const fieldHint = (draw, name) => draw === 'scroll'
                ? ({ track: () => words.t('the track of the scroll bar'), knob: () => words.t('the knob of the scroll bar'),
                     focused: () => words.t('the knob while the box has the focus'),
                     arrows: () => words.t('the arrows at the ends of the scroll bar'),
                     bar: () => words.t('the width of the scroll bar, in points') })[name]?.() ?? ''
                : draw === 'input' && name === 'blink_ms' ? words.t('half a period of the caret, in milliseconds; 0 steady') : '';
            return { ...words, colorNames, made, verdict, twice, colors, styles, looks, picked, style, look, variants, styleFields, draw, fieldHint,
                     described, params, paramOf, lookKeysAsText, isAt, atDepth, pickColor, fresh, plan, rename, confirmRename, cancelRename,
                     widgetCount, newColor, newStyle, newLook, newDraw, addColor, addStyle, addLook, variantText, chooseFont, fontShown, ADD_FONT,
                     valueOf: describe.valueOf, one: (node) => JSON.stringify(describe.shown(node)) };
        },
        template: `
            <div class="appearance">
                <p class="path">{{ store.page.appearance }}<span v-if="made"> · {{ t('made by {0}', made) }}</span></p>
                <p v-if="store.appearanceError" class="wrong">
                    {{ t(LONG_TEXTS.unread, t(store.appearanceError.why), store.appearanceError.byte) }}
                    <button @click="store.showText('appearance')">{{ t('Show the text') }}</button></p>
                <p v-else-if="verdict" class="wrong verdict" @click="store.showText('appearance')" :title="t('the cursor to it')">{{ verdict }}</p>
                <template v-if="store.look">
                    <div class="heading">{{ t('Colours') }}</div>
                    <div v-for="row in colors" :key="row.name + '/' + fresh" class="color" :class="{ refused: isAt('colors', row.name) }">
                        <input type="text" class="entry-name" :value="row.name" :disabled="row.painter"
                               :title="row.painter ? t('one of the painter\\'s four: its name is the format\\'s') : t('the name: renamed when you leave it')"
                               @change="rename('colors', row.name, $event.target.value)">
                        <span class="swatch" :style="{ background: row.hex }" :title="t('as written')"></span>
                        <span class="swatch" :style="{ background: atDepth(row.hex) }"
                              :title="t('as the panel shows it at {0} bits', store.screen.depth)"></span>
                        <input type="text" class="hex" :value="row.text" list="dgx-ui-builder-colors" :aria-label="t('the colour of {0}', row.name)"
                               @input="store.setColor(row.name, $event.target.value, store.lookFold(['colors', row.name]))">
                        <input type="color" :value="row.hex" :aria-label="t('the colour of {0}', row.name)" @input="pickColor(row.name, $event.target.value)">
                        <span class="named note">{{ row.named }}</span>
                        <button v-if="!row.painter" class="remove" :title="t('Delete')" @click="store.removeEntry('colors', row.name)">×</button>
                    </div>
                    <datalist id="dgx-ui-builder-colors"><option v-for="one in colorNames" :key="one[0]" :value="one[0]">{{ one[1] }}</option></datalist>
                    <datalist id="dgx-ui-builder-fonts"><option v-for="font in store.fontNames" :key="font" :value="font"></option></datalist>
                    <p class="add"><input type="text" v-model="newColor" :placeholder="t('a new colour\\'s name')">
                        <button @click="addColor" :disabled="!newColor.trim()">{{ t('Add') }}</button></p>

                    <div class="heading">{{ t('Styles') }}</div>
                    <p class="entries">
                        <button v-for="name in styles" :key="name" class="node" :class="{ here: picked('styles') === name, refused: isAt('styles', name) }"
                                @click="store.choosePick(['styles', name])">{{ name }}</button></p>
                    <div v-if="style" class="form">
                        <div class="field"><span class="key">{{ t('name') }}</span>
                            <input type="text" class="entry-name" :key="'s' + fresh" :value="picked('styles')"
                                   @change="rename('styles', picked('styles'), $event.target.value)">
                            <button class="remove" :title="t('Delete')" @click="store.removeEntry('styles', picked('styles'))">×</button></div>
                        <p v-if="style.t !== 'object' || twice(style)" class="note">{{ t('edited as text: not an object of keys said once') }}</p>
                        <template v-else>
                            <div class="field"><span class="key">fonts</span><span class="note">{{ t('the best first') }}</span></div>
                            <div v-for="(variant, k) in variants" :key="k" class="variant">
                                <div class="field">
                                    <span class="key">{{ k + 1 }}</span>
                                    <select v-if="variant.t === 'string'" :value="variant.value" :aria-label="t('the font')"
                                            @change="chooseFont(k, $event.target, variant.value)">
                                        <option v-for="name in store.fontNames" :key="name" :value="name">{{ fontShown(name) }}</option>
                                        <option v-if="!store.fontNames.includes(variant.value)" :value="variant.value">
                                            {{ variant.value }} — {{ t('not a font of the project') }}</option>
                                        <option :value="ADD_FONT">{{ t('Add a font…') }}</option>
                                    </select>
                                    <span v-else-if="variant.t === 'object'" class="note">{{ t('a variant of its own') }}</span>
                                    <code v-else>{{ one(variant) }}</code>
                                    <button v-if="variant.t === 'string'" :title="t('a variant of its own: a handwritten font, or a font\\'s pixels as points')"
                                            @click="store.setLook(['styles', picked('styles'), 'fonts', k], { font: variant.value })">…</button>
                                    <button @click="store.moveLookItem(['styles', picked('styles'), 'fonts'], k, -1)" :disabled="k === 0">↑</button>
                                    <button @click="store.moveLookItem(['styles', picked('styles'), 'fonts'], k, 1)"
                                            :disabled="k + 1 === variants.length">↓</button>
                                    <button class="remove" @click="store.removeLookItem(['styles', picked('styles'), 'fonts'], k)">×</button>
                                </div>
                                <div v-if="variant.t === 'object'" class="sub">
                                    <look-field v-for="field in store.lookFormat?.variant ?? []" :key="field.name" :field="field"
                                                :path="['styles', picked('styles'), 'fonts', k, field.name]"
                                                :node="valueOf(variant, field.name)"></look-field>
                                </div>
                            </div>
                            <p v-if="!store.fontNames.length" class="note">{{ t(LONG_TEXTS.noStyleFont) }}</p>
                            <p><button @click="store.fontNames.length ? store.insertLookItem(['styles', picked('styles'), 'fonts'], variants.length, store.fontNames[0])
                                                                      : store.askFont(picked('styles'), variants.length, true)">{{ t('Add a font') }}</button></p>
                            <look-field v-for="field in styleFields" :key="field.name" :field="field" :path="['styles', picked('styles'), field.name]"
                                        :node="valueOf(style, field.name)"></look-field>
                        </template>
                    </div>
                    <p class="add"><input type="text" v-model="newStyle" :placeholder="t('a new style\\'s name')">
                        <button @click="addStyle" :disabled="!newStyle.trim()">{{ t('Add') }}</button></p>

                    <div class="heading">{{ t('Looks') }}</div>
                    <p class="entries">
                        <button v-for="name in looks" :key="name" class="node" :class="{ here: picked('looks') === name, refused: isAt('looks', name) }"
                                @click="store.choosePick(['looks', name])">{{ name }}</button></p>
                    <div v-if="look" class="form">
                        <div class="field"><span class="key">{{ t('name') }}</span>
                            <input type="text" class="entry-name" :key="'l' + fresh" :value="picked('looks')"
                                   @change="rename('looks', picked('looks'), $event.target.value)">
                            <button class="remove" :title="t('Delete')" @click="store.removeEntry('looks', picked('looks'))">×</button></div>
                        <p v-if="look.t !== 'object' || twice(look)" class="note">{{ t('edited as text: not an object of keys said once') }}</p>
                        <template v-else>
                            <div class="field"><span class="key">draw</span>
                                <select :value="draw ?? ''" @change="store.setDraw(picked('looks'), $event.target.value)">
                                    <option v-if="!described" :value="draw ?? ''">{{ draw ?? '—' }}</option>
                                    <option v-for="one in store.lookFormat?.draws ?? []" :key="one.draw" :value="one.draw">
                                        {{ one.draw }}{{ one.kinds.length ? ' (' + one.kinds.join(', ') + ')' : one.own ? ' · ' + t('the program\\'s own') : '' }}</option>
                                </select></div>
                            <look-field :field="{ name: 'fill', type: 'color_or_under' }" :path="['looks', picked('looks'), 'fill']"
                                        :node="valueOf(look, 'fill')"></look-field>
                            <template v-if="described && !described.own && (!params || (params.t === 'object' && !twice(params)))">
                                <div v-if="described.fields.length" class="field"><span class="key">params</span>
                                    <span class="note">{{ t('of the draw {0}', draw) }}</span></div>
                                <div class="sub">
                                    <look-field v-for="field in described.fields" :key="field.name" :field="field" :hint="fieldHint(draw, field.name)"
                                                :path="['looks', picked('looks'), 'params', field.name]" :node="paramOf(field.name)"></look-field>
                                </div>
                            </template>
                            <p v-else-if="params !== undefined" class="note">{{ t('params edited as text: a draw of the program\\'s own, or not an object of keys said once') }}
                                <code>{{ one(params) }}</code></p>
                            <p v-if="lookKeysAsText.length" class="note">{{ t('edited as text: {0}', lookKeysAsText.join(', ')) }}</p>
                        </template>
                    </div>
                    <p class="add"><input type="text" v-model="newLook" :placeholder="t('a new look\\'s name')">
                        <select v-model="newDraw" :aria-label="t('its draw')"><option value="" disabled>{{ t('its draw') }}</option>
                            <option v-for="one in [...(store.lookFormat?.draws ?? [])].sort((a, b) => lookName(a.draw).localeCompare(lookName(b.draw)))"
                                    :key="one.draw" :value="one.draw" :title="one.draw">{{ lookName(one.draw) }}</option></select>
                        <button @click="addLook" :disabled="!newDraw">{{ t('Add') }}</button></p>
                </template>
                <div v-if="plan" class="asking">
                    <div class="dialog">
                        <p>{{ t('Renaming "{0}" to "{1}" changes {2} widget(s) of the pages on this appearance:', plan.from, plan.to, widgetCount(plan.pages)) }}</p>
                        <ul><li v-for="page in plan.pages" :key="page.path"><code>{{ page.path }}</code>: {{ page.widgets.length }}</li></ul>
                        <p v-for="(one, i) in plan.warnings" :key="i" class="note">{{ t(one.text, ...one.values) }}</p>
                        <button @click="confirmRename">{{ t('Rename') }}</button>
                        <button @click="cancelRename">{{ t('Cancel') }}</button>
                    </div>
                </div>
            </div>
        `,
    };

    // ---- the names file by its forms ----

    // a line of the names file: its name, its expression, and the word its table takes; the parts of its words, and its
    // words of the parts
    const partsOf = (row) => {
        const [table, name, ...rest] = row.words;
        if (table === 'font') {
            const handwritten = rest[rest.length - 1] === 'handwritten';
            const given = handwritten ? rest.slice(0, -1) : rest;
            return { table, name, expr: given[0] ?? '', extra: handwritten, more: given.slice(1) };
        }
        if (table === 'draw') return { table, name, expr: rest[0] ?? '', extra: rest[1] ?? '', more: rest.slice(2) };
        return { table, name, expr: rest[0] ?? '', extra: rest[1] ?? '', more: rest.slice(2) };
    };
    const wordsOf = (parts) => {
        const words = [parts.table, parts.name];
        if (parts.table === 'font') {
            if (parts.expr) words.push(parts.expr);
            if (parts.extra) words.push('handwritten');
        } else {
            if (parts.expr) words.push(parts.expr);
            if (parts.extra !== '' && parts.extra !== false) words.push(String(parts.extra));
        }
        return [...words, ...parts.more];
    };

    const NamesPane = {
        components: { ImportForm },
        setup() {
            const words = useWords(), store = words.store;
            const path = computed(() => store.page?.names);
            const missingFile = computed(() => !!(path.value && store.files[path.value]?.missing));
            const verdict = computed(() => words.verdictText(store.verdicts.names));
            const tables = computed(() => [...(store.namesFormat?.tables ?? []), ...(store.namesFormat?.appearance ?? [])]);
            const rowsOf = (table) => store.namesRows.filter((row) => row.known && row.table === table);
            const unknown = computed(() => store.namesRows.filter((row) => !row.known));
            const unused = computed(() => store.namesUnused);
            const bare = (table, name) => (store.namesFormat?.bare?.[table] ?? []).includes(name);
            const setPart = (row, part, value, fold = null) => {
                const parts = { ...partsOf(row), [part]: value };
                return store.setNamesLine(row.number, wordsOf(parts), fold);
            };
            const fresh = ref(0);
            const plan = ref(null);
            const rename = (row, to) => {
                to = to.trim();
                const from = row.words[1];
                if (!to || to === from) return void ++fresh.value;
                const said = store.namesPlan(row.table, from, to);
                if (!said.taken && !said.refused.length && said.files.length) plan.value = { table: row.table, from, to, ...said };
                else if (!store.renameName(row.table, from, to)) ++fresh.value;
            };
            const confirmRename = () => {
                const { table, from, to } = plan.value;
                plan.value = null;
                if (!store.renameName(table, from, to)) ++fresh.value;
            };
            const cancelRename = () => {
                plan.value = null;
                ++fresh.value;
            };
            const adding = ref({ table: 'value', name: '', expr: '' }); // the line the form adds
            const add = () => {
                const { table } = adding.value, name = adding.value.name.trim(), expr = adding.value.expr.trim();
                if (store.addNamesLine(expr && table !== 'hand' ? [table, name, expr] : [table, name])) adding.value = { table, name: '', expr: '' };
            };
            const typed = (part, value) => {
                adding.value = { ...adding.value, [part]: value };
            };
            return { ...words, path, missingFile, verdict, tables, rowsOf, unknown, unused, bare, partsOf, setPart, fresh, plan, rename,
                     confirmRename, cancelRename, adding, add, typed };
        },
        template: `
            <div class="names">
                <p class="path">{{ path }}<span v-if="missingFile"> · {{ t('not on the disk yet: written at a save') }}</span></p>
                <p v-if="verdict" class="wrong verdict" @click="store.showText('names')" :title="t('the cursor to it')">{{ verdict }}</p>
                <template v-if="store.namesMissing.length">
                    <div class="heading">{{ t('Named by the page, not in the file') }}</div>
                    <div v-for="entry in store.namesMissing" :key="entry.table + ' ' + entry.name" class="field missing">
                        <span class="key">{{ entry.table }}</span><code>{{ entry.name }}</code>
                        <code class="note">{{ entry.bare ? t('the library\\'s') : entry.c ?? t('no C by the rule: one of the program\\'s') }}</code>
                        <button @click="store.addMissing(entry)" :disabled="!entry.bare && !entry.c">{{ t('Add') }}</button>
                    </div>
                    <p><button @click="store.addAllMissing()">{{ t('Add all') }}</button></p>
                </template>
                <template v-for="table in tables.filter((one) => rowsOf(one).length)" :key="table">
                    <div class="heading">{{ table }}</div>
                    <div v-for="row in rowsOf(table)" :key="row.number + '/' + fresh" class="name-row"
                         :class="{ refused: store.namesAt === row.number, here: store.namesPick[0] === table && store.namesPick[1] === row.words[1] }">
                        <input type="text" class="entry-name" :value="row.words[1]" :title="t('the name: renamed when you leave it')"
                               @change="rename(row, $event.target.value)">
                        <input type="text" class="expr" :value="partsOf(row).expr" :aria-label="t('its C expression')"
                               :placeholder="bare(table, row.words[1]) ? t('the library\\'s') : t('the program\\'s C')"
                               @input="setPart(row, 'expr', $event.target.value.trim(), store.namesFold(table, row.words[1], 'expr'))">
                        <input v-if="table === 'picture'" type="text" class="count" :value="partsOf(row).extra" :placeholder="'1'"
                               :aria-label="t('its count of pictures')"
                               @input="setPart(row, 'extra', $event.target.value.trim(), store.namesFold(table, row.words[1], 'count'))">
                        <label v-else-if="table === 'on_event' || table === 'ctx' || table === 'font'" class="word">
                            <input type="checkbox" :checked="table === 'font' ? partsOf(row).extra : partsOf(row).extra === store.namesFormat.words[table]"
                                   @change="setPart(row, 'extra', table === 'font' ? $event.target.checked : $event.target.checked ? store.namesFormat.words[table] : '')">
                            {{ store.namesFormat.words[table] }}</label>
                        <input v-else-if="table === 'draw'" type="text" class="expr" :value="partsOf(row).extra" :aria-label="t('its description')"
                               :placeholder="t('its description')"
                               @input="setPart(row, 'extra', $event.target.value.trim(), store.namesFold(table, row.words[1], 'described'))">
                        <button class="remove" :title="t('Delete')" @click="store.removeName(table, row.words[1])">×</button>
                        <span v-if="row.comment" class="note comment">{{ row.comment }}</span>
                        <span v-if="unused.has(table + ' ' + row.words[1])" class="note">{{ t('used by no page on this file') }}</span>
                    </div>
                </template>
                <p class="add"><select :value="adding.table" @change="typed('table', $event.target.value)" :aria-label="t('its table')">
                        <option v-for="table in tables" :key="table" :value="table">{{ table }}</option></select>
                    <input type="text" :value="adding.name" :placeholder="t('a new name')" @input="typed('name', $event.target.value)">
                    <input v-if="adding.table !== 'hand'" type="text" :value="adding.expr" :placeholder="t('the program\\'s C')"
                           @input="typed('expr', $event.target.value)">
                    <button @click="add()" :disabled="!adding.name.trim()">{{ t('Add') }}</button></p>
                <template v-if="unknown.length">
                    <div class="heading">{{ t('Edited as text') }}</div>
                    <p v-for="row in unknown" :key="row.number" class="note"><code>{{ row.number }}: {{ row.words.join(' ') }}</code></p>
                    <button @click="store.showText('names')">{{ t('Show the text') }}</button>
                </template>
                <p class="note">{{ t('The C expressions are the program\\'s: dgx_ui_c checks them when the program is built.') }}</p>
                <div class="heading">{{ t('A picture of PNG files') }}</div>
                <import-form></import-form>
                <div v-if="plan" class="asking">
                    <div class="dialog">
                        <p>{{ t('Renaming "{0}" to "{1}" changes it in these files on the names file ({2}):', plan.from, plan.to,
                                plan.files.reduce((sum, one) => sum + one.places.length, 0)) }}</p>
                        <ul><li v-for="one in plan.files" :key="one.path"><code>{{ one.path }}</code>: {{ one.places.length }}</li></ul>
                        <p v-for="(one, i) in plan.warnings" :key="i" class="note">{{ t(one.text, ...one.values) }}</p>
                        <button @click="confirmRename">{{ t('Rename') }}</button>
                        <button @click="cancelRename">{{ t('Cancel') }}</button>
                    </div>
                </div>
            </div>
        `,
    };

    // ---- the dialog with an agent beside the builder ----

    const AgentPane = {
        setup() {
            const words = useWords(), store = words.store;
            const typed = ref(''), list = ref(null);
            const send = () => {
                if (store.agentSay(typed.value)) typed.value = '';
            };
            watch(() => store.agentMessages.length, async () => {
                await nextTick();
                if (list.value) list.value.scrollTop = list.value.scrollHeight;
            });
            return { ...words, typed, list, send };
        },
        template: `
            <div class="agent">
                <div class="heading">{{ t('The agent') }}</div>
                <div class="messages" ref="list">
                    <p v-if="!store.agentMessages.length" class="note">{{ t('Write to the agent here; it edits in the builder, and you save.') }}</p>
                    <p v-for="(one, i) in store.agentMessages" :key="i" :class="one.from">{{ one.text }}</p>
                </div>
                <textarea v-model="typed" rows="3" :placeholder="t('a message to the agent')"
                          @keydown.enter.exact.prevent="send()"></textarea>
                <button @click="send()" :disabled="!typed.trim()">{{ t('Send') }}</button>
            </div>
        `,
    };

    const PropertiesPane = {
        components: { Field, AppearancePane, NamesPane, AgentPane, FontForm },
        setup() {
            const words = useWords(), store = words.store;
            const lookName = ref('look');
            const lookPlan = computed(() => store.newAppearancePlan(lookName.value.trim()));
            // an appearance the agent proposed: its name in the form, the person presses its button
            watch(() => store.proposal?.n, () => {
                if (store.proposal?.kind === 'appearance') lookName.value = store.proposal.values.name;
            });
            // the widget selected, named as its row of the tree
            const selectedName = computed(() => {
                const item = store.tree.find((one) => one.key === store.selection.join('.'));
                return item ? words.widgetName(item) + (item.text ? ` “${words.shownText(item.text.split('\n')[0])}”` : '') : '';
            });
            // a names file begun: names.txt where the folder has none, else one of the page's name
            const namesName = ref('names');
            watch(() => store.current, () => {
                const folder = store.page?.from?.split('/CMakeLists.txt:')[0];
                const page = store.page?.path.split('/').pop().replace(/\.json$/, '');
                namesName.value = folder && !store.files[`${folder}/names.txt`] && !store.project.namesFiles.some((one) => one.path === `${folder}/names.txt`)
                    ? 'names' : `${page}_names`;
            }, { immediate: true });
            const namesPlan = computed(() => store.newNamesPlan(namesName.value.trim()));
            // the rows of the widget: its kind first, then the groups in their order, Other last; the code's folded, saying what is set
            const groups = computed(() => {
                const fields = store.fields.filter((one) => one.present || (one.key !== 'editor' && (one.key !== 'mark' || store.drawsMark)));
                const groupOf = (key) => Object.keys(FIELD_GROUPS).find((group) => FIELD_GROUPS[group].includes(key)) ?? 'other';
                const list = [...Object.keys(FIELD_GROUPS), 'other'].map((key) => ({ key, fields: fields.filter((one) => one.key !== 'kind' && groupOf(one.key) === key)
                    .sort((a, b) => (FIELD_GROUPS[key]?.indexOf(a.key) ?? 0) - (FIELD_GROUPS[key]?.indexOf(b.key) ?? 0)) }));
                return { first: fields.filter((one) => one.key === 'kind'), list: list.filter((group) => group.fields.length) };
            });
            const codeOpen = ref(false);
            const codeSaid = computed(() => {
                const set = (groups.value.list.find((group) => group.key === 'code')?.fields ?? []).filter((one) => one.present && one.value !== null && one.value !== undefined);
                return set.length ? set.map((one) => words.t(CODE_SAID_WORDS[one.key] ?? one.key + ' {0}', typeof one.value === 'object' ? JSON.stringify(one.value) : one.value)).join(', ')
                                  : words.t('nothing set');
            });
            const copied = ref('');
            const copy = async (what, text) => {
                try {
                    await navigator.clipboard.writeText(text);
                    copied.value = what;
                } catch {
                    copied.value = '';
                }
            };
            return { ...words, lookName, lookPlan, selectedName, TAB_WORDS, namesName, namesPlan, groups, codeOpen, codeSaid, GROUP_WORDS, copied, copy };
        },
        template: `
            <aside class="pane properties">
                <font-form v-if="store.fontForm"></font-form>
                <template v-else>
                <p v-if="store.page" class="tabs" role="tablist">
                    <button v-for="(word, tab) in TAB_WORDS" :key="tab" role="tab" :class="{ here: store.tab === tab }" :aria-selected="store.tab === tab"
                            @click="store.setTab(tab)">{{ t(word) }}</button></p>
                <div v-if="store.page && store.tab === 'page'" class="files page-tab">
                    <p class="as-text"><button @click="store.showText('page')">{{ t('Edit as text') }}</button></p>
                    <p class="path">{{ store.page.path }}</p>
                    <template v-if="store.page.from">
                        <p class="note">{{ t('made by {0}', store.page.from) }}</p>
                        <p>{{ t('Names file') }}: <code>{{ store.page.names ?? t('none, by the rule') }}</code></p>
                        <p>{{ t('Appearance') }}: <code>{{ store.page.appearance ?? t('none') }}</code></p>
                    </template>
                    <template v-if="store.page.script">
                        <div class="group-heading">{{ t('The program’s code') }}</div>
                        <div class="code-file">
                            <code>{{ store.page.script }}</code> <span class="whose">{{ t('Yours') }}</span>
                            <template v-if="store.lacks.length">
                                <p class="note" :title="t(LONG_TEXTS.scriptAwaits)">{{ t('The script awaits:') }}</p>
                                <pre class="writes lacks">{{ store.lacksText }}</pre>
                                <p class="note"><button v-if="store.canAddToScript" @click="store.addToScript()">{{ t('Add what is missing') }}</button>
                                    {{ t('Before the line that loads the page.') }}</p>
                            </template>
                            <p v-else class="note">{{ t('The script has every procedure and variable the page names.') }}</p>
                        </div>
                    </template>
                    <template v-else-if="store.code && store.page.from">
                        <div class="group-heading">{{ t('The program’s code') }}</div>
                        <div v-if="store.code.main.path" class="code-file">
                            <code>{{ store.code.main.path }}</code> <span class="whose">{{ store.code.main.state === 'ours' ? t('The builder’s') : store.code.main.state === 'pristine' ? t('As the project was made') : t('Yours') }}</span>
                            <p class="note">{{ t('The main source: app_main runs the page.') }}</p>
                            <template v-if="store.pasteText">
                                <pre class="writes paste">{{ store.pasteText }}</pre>
                                <p class="note"><button @click="copy('main', store.pasteText)">{{ copied === 'main' ? t('Copied') : t('Copy') }}</button>
                                    {{ t('The #include lines and a function declared go to the top, the call to the end of app_main.') }}</p>
                            </template>
                        </div>
                        <div v-for="one in store.code.sources" :key="one.path" class="code-file">
                            <code>{{ one.path }}</code> <span class="whose">{{ one.whose === 'ours' ? t('The builder’s') : t('Yours') }}</span>
                            <p class="note">{{ one.whose === 'ours' ? t('Kept in step with the page while nobody changes it.') : t('Changed by you: the builder never writes it again.') }}</p>
                            <template v-if="one.path === store.pageSource?.path && one.whose !== 'ours' && store.lacks.length">
                                <pre class="writes lacks">{{ store.lacksText }}</pre>
                                <p class="note"><button @click="copy(one.path, store.lacksText)">{{ copied === one.path ? t('Copied') : t('Copy') }}</button> {{ t('Anywhere in the file.') }}</p>
                            </template>
                        </div>
                        <div v-if="!store.pageSource?.whose && store.programNames.length" class="code-file">
                            <p class="note">{{ t('The page names what the program defines; a source of its own holds it:') }}</p>
                            <pre class="writes">{{ store.programText }}</pre>
                            <button @click="store.makeProgram()">{{ t('Make {0}', store.pageSource.path) }}</button>
                        </div>
                    </template>
                    <template v-if="!store.page.from">
                        <label>{{ t('Names file') }}
                            <select :value="store.page.names ?? ''" @change="store.setPageFiles($event.target.value, store.page.appearance)">
                            <option value="">{{ t('none, by the rule') }}</option>
                            <option v-for="one in store.project.namesFiles" :key="one.from" :value="one.path">{{ one.path }}</option></select></label>
                        <label>{{ t('Appearance') }}
                            <select :value="store.page.appearance ?? ''" @change="store.setPageFiles(store.page.names, $event.target.value)">
                            <option value="">{{ t('none') }}</option>
                            <option v-for="one in store.project.appearances" :key="one.path" :value="one.path">{{ one.path }}</option>
                            </select></label>
                    </template>
                </div>
                <template v-else-if="store.page && store.tab === 'appearance'">
                    <div v-if="store.page.appearance && store.lookBrought" class="files">
                        <p class="note" :title="t(LONG_TEXTS.lookBrought)">{{ t('The appearance dgx-ui brings: it is read, not edited.') }}</p>
                        <button @click="store.makeOwnLook()">{{ t('Make it this program’s') }}</button>
                    </div>
                    <template v-if="store.page.appearance">
                        <p class="as-text"><button @click="store.showText('appearance')">{{ t('Edit as text') }}</button></p>
                        <appearance-pane></appearance-pane>
                    </template>
                    <div v-else-if="store.canAddAppearance" class="files">
                        <div class="new-page" :class="{ proposed: store.proposal?.kind === 'appearance' }">
                            <p v-if="store.proposal?.kind === 'appearance'" class="proposed-note">{{ t('The agent filled this in: look it over and press {0}.', t('Make an appearance')) }}</p>
                            <p class="note" :title="t(LONG_TEXTS.noAppearance)">{{ t(LONG_TEXTS.noAppearanceShort) }}</p>
                            <p v-if="!store.project.fontNeeds.length && store.canAddFont" class="note font-first">{{ t(LONG_TEXTS.fontFirst) }}
                                <button @click="store.askFont(null, 0)">{{ t('Add a font') }}</button></p>
                            <label>{{ t('Name') }} <input type="text" v-model="lookName" spellcheck="false"></label>
                            <p v-if="lookPlan.wrong" class="wrong">{{ t(lookPlan.wrong[0], ...lookPlan.wrong.slice(1)) }}</p>
                            <p v-else class="note">{{ t('{0}, {1} before the page\\'s line, and APPEARANCE {2} in it', lookPlan.path, lookPlan.call, lookName + '.json') }}</p>
                            <button @click="store.addAppearance(lookName.trim())" :disabled="!!lookPlan.wrong">{{ t('Make an appearance') }}</button>
                        </div>
                    </div>
                    <p v-else class="note">{{ t(store.page.from ? LONG_TEXTS.appearanceByHand : LONG_TEXTS.appearanceAtRunTime) }}</p>
                </template>
                <template v-else-if="store.page && store.tab === 'names'">
                    <template v-if="store.page.names">
                        <p class="as-text"><button @click="store.showText('names')">{{ t('Edit as text') }}</button></p>
                        <names-pane></names-pane>
                    </template>
                    <div v-else class="files names-none">
                        <p class="note">{{ t(LONG_TEXTS.namesNone) }}</p>
                        <template v-if="store.canAddNames">
                            <label>{{ t('Name') }} <input type="text" v-model="namesName" spellcheck="false"></label>
                            <p v-if="namesPlan.wrong" class="wrong">{{ t(namesPlan.wrong[0], ...namesPlan.wrong.slice(1)) }}</p>
                            <template v-else>
                                <p class="note">{{ t('This writes:') }}</p>
                                <pre class="writes">{{ namesPlan.path }}{{ namesPlan.lines.map((line) => '\\n  ' + line).join('') }}\n{{ namesPlan.lists }}\n  {{ namesPlan.call }}</pre>
                            </template>
                            <button @click="store.addNames(namesName.trim())" :disabled="!!namesPlan.wrong">{{ t('Begin a names file') }}</button>
                        </template>
                    </div>
                </template>
                <div v-else-if="store.selected" class="widget-tab">
                    <div class="heading">{{ selectedName }}</div>
                    <field v-for="field in groups.first" :key="store.selection.join('.') + '/' + field.key" :field="field"></field>
                    <template v-for="group in groups.list" :key="group.key">
                        <details v-if="group.key === 'code'" class="group code" :open="codeOpen" @toggle="codeOpen = $event.target.open">
                            <summary>{{ t(GROUP_WORDS.code) }} <span class="note">· {{ codeSaid }}</span></summary>
                            <field v-for="field in group.fields" :key="store.selection.join('.') + '/' + field.key" :field="field"></field></details>
                        <div v-else class="group" :data-group="group.key">
                            <div class="group-heading">{{ t(GROUP_WORDS[group.key]) }}</div>
                            <field v-for="field in group.fields" :key="store.selection.join('.') + '/' + field.key" :field="field"></field></div>
                    </template>
                </div>
                <p v-else-if="store.page" class="note">{{ t('Select a widget on the panel or in the tree.') }}</p>
                </template>
                <agent-pane v-if="store.agent && store.dialog"></agent-pane>
            </aside>
        `,
    };

    // ---- the whole ----

    const DgxUiBuilder = {
        components: { TreePane, CanvasPane, TextPane, PropertiesPane, Gallery, ExampleSheet },
        props: { host: { type: Object, default: null } },
        setup(props) {
            const words = useWords(), store = words.store;
            const root = ref(null), picker = ref(null);
            const opening = ref(false);
            const open = async (getHost) => {
                opening.value = true;
                try {
                    const host = await getHost();
                    if (host) await store.open(host);
                } catch (error) {
                    if (error?.name !== 'AbortError') store.openError = String(error?.message ?? error), store.say('{0}', [store.openError], true);
                } finally {
                    opening.value = false;
                }
            };
            const openFolder = () => open(() => props.host.openFolder());
            const openPicked = (event) => open(() => props.host.fromPicked(event.target.files));
            const onKey = (event) => {
                if (root.value && event.target !== document.body && !root.value.contains(event.target)) return;
                const key = event.key.toLowerCase(), command = event.ctrlKey || event.metaKey;
                if (command && key === 's') {
                    event.preventDefault();
                    store.save(true);
                    return;
                }
                if (event.key === 'Escape' && store.palette) {
                    store.palette = false;
                    return;
                }
                if (event.key === 'Escape' && store.example) return void store.leaveExample();
                if (event.key === 'Escape' && store.choosing && store.project?.pages.length) return void store.closeGallery();
                if (/^(INPUT|TEXTAREA|SELECT)$/.test(event.target.tagName)) return;
                if (command && key === 'd' && store.view === 'page' && store.current) event.preventDefault(), store.copy();
                else if (command && key === 'z' && !event.shiftKey) event.preventDefault(), store.undo();
                else if (command && (key === 'y' || (key === 'z' && event.shiftKey))) event.preventDefault(), store.redo();
                else if (event.key === 'Delete' && store.view === 'page' && store.current) event.preventDefault(), store.remove();
            };
            const onLeave = (event) => dgxUiLeaveAsk(store, event);
            onMounted(() => (document.addEventListener('keydown', onKey), window.addEventListener('beforeunload', onLeave)));
            onUnmounted(() => (document.removeEventListener('keydown', onKey), window.removeEventListener('beforeunload', onLeave)));
            const pageVerdict = computed(() => (store.readError ? null : words.verdictText(store.verdicts.page)));
            const languages = Object.entries(DGX_UI_LANGUAGES).map(([code, language]) => ({ code, title: language.title }));
            return { ...words, root, picker, opening, openFolder, openPicked, pageVerdict, languages };
        },
        template: `
            <div class="dgx-ui-builder" ref="root">
                <header>
                    <h1>{{ t('dgx-ui builder') }}</h1>
                    <button v-if="host && host.canOpenFolder" @click="openFolder" :disabled="opening">{{ t('Open a project') }}</button>
                    <label v-if="host" class="button">{{ host.canOpenFolder ? t('or choose its files') : t('Choose a project\\'s directory') }}
                        <input ref="picker" type="file" webkitdirectory multiple hidden @change="openPicked"></label>
                    <span v-if="store.project" class="path">{{ store.project.name }}</span>
                    <span class="top">
                        <template v-if="store.current">
                            <button @click="store.undo()" :disabled="!store.canUndo" :title="t('Undo') + ' (Ctrl+Z)'">↶</button>
                            <button @click="store.redo()" :disabled="!store.canRedo" :title="t('Redo') + ' (Ctrl+Y)'">↷</button>
                            <button class="save" @click="store.save(true)" :disabled="!store.dirtyPaths.length" :title="store.dirtyPaths.join('\\n') + '\\nCtrl+S'">
                                {{ store.dirtyPaths.length === 1 ? t('Save {0} file', 1) : store.dirtyPaths.length ? t('Save {0} files', store.dirtyPaths.length)
                                   : t('Save') }}</button>
                        </template>
                        <select v-if="store.languageSelector" :value="store.language" @change="store.setLanguage($event.target.value)" :aria-label="t('Language')">
                            <option v-for="one in languages" :key="one.code" :value="one.code">{{ one.title }}</option></select>
                    </span>
                </header>
                <p v-if="store.failed" class="banner">{{ t('The preview did not start: {0}', store.failed) }}</p>
                <p v-if="store.openError && !store.project" class="banner open-error">{{ t('The project did not open: {0}', store.openError) }}</p>
                <div v-else-if="!store.project" class="start">
                    <p>{{ t(LONG_TEXTS.start) }}</p>
                    <p>{{ t(LONG_TEXTS.local) }}</p>
                </div>
                <main v-else :class="{ choosing: store.gallery }">
                    <tree-pane></tree-pane>
                    <gallery v-if="store.gallery"></gallery>
                    <template v-else>
                        <text-pane v-if="store.view === 'text'"></text-pane>
                        <canvas-pane v-else-if="store.current || store.example"></canvas-pane>
                        <section v-else class="pane"></section>
                        <example-sheet v-if="store.example"></example-sheet>
                        <properties-pane v-else></properties-pane>
                    </template>
                </main>
                <footer v-if="store.project">
                    <span v-if="store.readError" class="wrong" :title="t(LONG_TEXTS.unread, t(store.readError.why), store.readError.byte)">{{ t('This page can’t be drawn') }}</span>
                    <span v-else-if="pageVerdict" class="wrong" :title="pageVerdict">{{ t('This page can’t be drawn') }}</span>
                    <span v-else-if="store.current" class="good">{{ t('Page taken') }}</span>
                    <span v-if="verdictText(store.verdicts.names)" class="wrong">{{ t('Names file') }}: {{ verdictText(store.verdicts.names) }}</span>
                    <span v-if="verdictText(store.verdicts.appearance)" class="wrong">
                        {{ t('Appearance') }}: {{ verdictText(store.verdicts.appearance) }}</span>
                    <span v-for="(note, i) in store.notes" :key="'n' + i" class="note" :title="note">{{ noteText(note) }}</span>
                    <span v-if="store.agentWhys.length && !store.dialog" class="agent-why" :title="store.agentWhys.join('\\n')">
                        {{ t('the agent: {0}', store.agentWhys.at(-1)) }}</span>
                    <span v-if="store.handWork" class="hand-work">{{ t('{0} to add by hand.', store.handWork) }}
                        <button @click="store.setTab('page')">{{ t('Show them') }}</button></span>
                    <span v-if="store.canUndoWrite" class="last-write">
                        <span>{{ t(store.lastWrite.said.text, ...store.lastWrite.said.values) }}</span>
                        <button @click="store.undoWrite()" :title="t('Takes back what this wrote to the disk')">{{ t('Undo') }}</button></span>
                    <span v-if="store.said.length && !(store.canUndoWrite && store.said.at(-1) === store.lastWrite.said)" class="said-last"
                          :class="store.said.at(-1).wrong ? 'wrong' : 'note'"
                          :title="store.said.map((one) => t(one.text, ...one.values)).join('\\n')">{{ t(store.said.at(-1).text, ...store.said.at(-1).values) }}</span>
                </footer>
                <div v-if="store.asking" class="asking">
                    <div class="dialog">
                        <template v-if="store.asking.paths.length">
                            <p>{{ t(LONG_TEXTS.asking) }}</p>
                            <ul><li v-for="path in store.asking.paths" :key="path"><code>{{ path }}</code></li></ul>
                        </template>
                        <template v-if="store.asking.broken?.length">
                            <p>{{ t(LONG_TEXTS.broken) }}</p>
                            <ul><li v-for="one in store.asking.broken" :key="one.path"><code>{{ one.path }}</code>: {{ verdictText(one.verdict) }}</li></ul>
                        </template>
                        <button @click="store.save(store.asking.all, true)">{{ t('Save') }}</button>
                        <button @click="store.cancelSave()">{{ t('Cancel') }}</button>
                    </div>
                </div>
            </div>
        `,
    };

    // the builder on an element of a page: options.host, the files' host whose folder the person opens
    // (dgxUiBrowserHost), or a project's host opened already (the server's, dgxUiServerHost()), opened at once;
    // options.open, a function that gives such a project's host; options.start, what the store's start() takes;
    // options.agent true: the agent of the opened host started (a server's host, whose agent() gives it), false: none
    // ever started, nothing polls /agent/*; options.dialog false: the agent's dialog is the page's own, the builder's
    // not shown; options.boardsLine false: the line that points to boards' page not shown, for its own page;
    // options.languageSelector false: the language is the page's, given by the setLanguage() of what this resolves to.
    // dialog, boardsLine and languageSelector are true by default; agent starts nothing unless true
    return async function mount(element, options = {}) {
        const opened = options.host && typeof options.host.read === 'function' ? options.host : null; // a project's, not a picker's
        const app = Vue.createApp({ components: { DgxUiBuilder }, data: () => ({ host: opened ? null : options.host ?? null }),
                                    template: '<dgx-ui-builder :host="host"></dgx-ui-builder>' });
        const pinia = Pinia.createPinia();
        app.use(pinia);
        app.mount(element);
        const store = dgxUiBuilderStore(pinia);
        store.agentAllowed = options.agent !== false;
        store.boardsLine = options.boardsLine !== false;
        store.dialog = options.dialog !== false;
        store.languageSelector = options.languageSelector !== false;
        await store.start(options.start ?? {});
        if (!store.languageSelector && options.start?.language) store.setLanguage(options.start.language); // the page's own
        if (opened || options.open) {
            try {
                const host = opened ?? (await options.open());
                await store.open(host);
                if (options.agent === true && typeof host.agent === 'function') store.startAgent(host.agent(store));
            } catch (error) {
                store.openError = String(error?.message ?? error);
                store.say('{0}', [store.openError], true);
            }
        }
        return { app, store, setLanguage: (code) => store.setLanguage(code) };
    };
})();
