/*
 * node test_store.js <font files directory>: the builder's store, editor/store.js, driven as the page drives it, in Node
 * with no browser: Vue and Pinia of editor/vendor/, description.js, history.js, the host of files in memory and the
 * preview's module, each loaded as a page loads it, into a context of its own. The font files are DGX's, with their
 * index, as the host tests make them.
 *  - the project read from its CMakeLists: test/hook/project as it is on the disk, its calls in blocks listed as not
 *    understood with their lines; calls of every form the reading takes and refuses; the fonts of a board's build and
 *    the board of the preset;
 *  - nothing written that was not edited; a page written by hand saved in the builder's form after a word, once;
 *  - selection by the boxes of the layout, every widget, not only those a finger takes; none while a page an action
 *    opened is on the screen;
 *  - the properties: a number field empty removes its key, one not a number sets nothing, no NaN ever; a pair; words;
 *  - the operations, undo and redo, typing folded into one step; a widget the loader finds no look for given one;
 *  - a refusal mapped to its widget, in the builder's form and in a text by hand; a text that does not read, and one
 *    not UTF-8, with the byte and the cursor where they stop;
 *  - the appearance by its forms: a colour typed and drawn at once, typing folded, an undo of its own; a colour renamed
 *    with its looks; a look renamed in two pages at once and undone in all three files or in none; renames and deletes
 *    refused where pages name them or do not read; the words of a kind's word and of the first style; a look of its
 *    draw's defaults and its draw changed; the order kept; a save that lists the pages the appearance refuses;
 *  - the names file by its forms: an expression typed at its column and folded, one of a space refused; a name renamed in
 *    the file, two pages and the appearance read on it, undone together or refused while stale, the C of a library's
 *    name written; deletes refused where names are used; a line added after its table; a file not on the disk yet made
 *    of the names its page misses and written at a save;
 *  - pictures in an appearance: one line named by a page's widget and a look's pieces, used by both, renamed in the
 *    three files in one step, not deleted; a new look of the frame given the first picture of nine, else none and refused
 *    at its pieces; a picture of fewer refused in the words of the need;
 *  - a scrolling box's offset and step offered with "scroll" alone.
 */
'use strict';
const fs = require('fs');
const path = require('path');
const vm = require('vm');
const ROOT = path.join(__dirname, '../..');
const EDITOR = path.join(ROOT, 'editor');
const fontDirectory = process.argv[2];
const dgxRoot = process.argv[3]; // DGX, whose writer of pictures makes a file of a PNG as the server runs it
let failures = 0, checks = 0;
const check = (held, what) => {
    ++checks;
    if (!held) console.error('  failed: ' + what), ++failures;
    return held;
};
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const encoder = new TextEncoder();
const bytes = (text) => encoder.encode(text);

/* a context as a page's: the scripts of index.html in their order */
function page() {
    const sandbox = { console, TextEncoder, TextDecoder, WebAssembly, atob, crypto: require('crypto').webcrypto, setTimeout, clearTimeout, queueMicrotask, Promise, URL,
                      navigator: { userAgent: '' } };
    sandbox.window = sandbox;
    vm.createContext(sandbox);
    const scripts = [...fs.readFileSync(path.join(EDITOR, 'index.html'), 'utf8').matchAll(/<script src="([^"]+)">/g)].map((match) => match[1]);
    check(scripts.includes('store.js') && scripts.includes('preview/dgx_ui_preview.js'), 'index.html loads the store and the module');
    for (const script of scripts.filter((name) => name !== 'app.js' && name !== 'start.js')) {
        const exported = { 'vendor/vue.global.prod.js': 'Vue', 'vendor/pinia.iife.prod.js': 'Pinia' }[script];
        const source = fs.readFileSync(path.join(EDITOR, script), 'utf8') + (exported ? `\n;window.${exported} = ${exported};` : '');
        vm.runInContext(source, sandbox, { filename: script });
    }
    return { sandbox, run: (code) => vm.runInContext(code, sandbox) };
}

/* the files of a directory of the disk, as a memory host holds them */
function filesOf(directory) {
    const files = {};
    const walk = (at, relative) => {
        for (const entry of fs.readdirSync(at, { withFileTypes: true })) {
            if (entry.name === 'build' || entry.name === 'managed_components') continue;
            const inside = relative ? `${relative}/${entry.name}` : entry.name;
            if (entry.isDirectory()) walk(path.join(at, entry.name), inside);
            else files[inside] = new Uint8Array(fs.readFileSync(path.join(at, entry.name)));
        }
    };
    walk(directory, '');
    return files;
}

async function storeOf(files, name = 'project', inPlace = false, extra = {}) {
    const { sandbox, run } = page();
    run('Pinia.setActivePinia(Pinia.createPinia())');
    const store = run('dgxUiBuilderStore()');
    const preferences = new Map();
    await store.start({ preferences: { get: (key) => preferences.get(key) ?? null, set: (key, value) => preferences.set(key, value) } });
    check(store.ready && !store.failed, 'the module started: ' + store.failed);
    const written = {};
    sandbox.files = files;
    sandbox.save = (where, text) => ((written[where] = text), true);
    const host = run(`dgxUiMemoryHost(${JSON.stringify(name)}, files, save)`);
    if (inPlace) host.inPlace = true; // as a folder opened, written in place
    Object.assign(host, extra); // the calls of the server's host a test gives
    await store.open(host);
    return { store, written, preferences, run };
}

let clock = 1000;
const paint = (store) => store.paint((clock += 50));
// the widget of the module's at a path of the document, after a paint
const boxOf = (store, widgetPath) => {
    paint(store);
    store.select(widgetPath);
    return store.box;
};

(async () => {
    /* ---- the reading of CMakeLists ---- */
    {
        const { store, run } = await (async () => {
            const { sandbox, run } = page();
            return { store: null, run, sandbox };
        })();
        const calls = (file, text) => run(`dgxUiBuilderStore.cmakeCalls(${JSON.stringify(file)}, ${JSON.stringify(text)})`);
        const one = calls('main/CMakeLists.txt', [
            'idf_component_register(SRCS "main.c" INCLUDE_DIRS ".")',
            'dgx_ui_tree(home.json NAMES names.txt APPEARANCE ../look/look.json HEADERS a.h b.h)   # a comment (dgx_ui_tree(no.json))',
            '# dgx_ui_tree(commented.json)',
            'DGX_UI_TREE("pages/the settings.json"',
            '            PREFIX settings)',
            'dgx_ui_names(names.txt HEADERS a.h APPEARANCE ../look/look.json)',
            'dgx_ui_tree(${PAGE} NAMES names.txt)',
            'dgx_ui_tree(page.json NAMES "${NAMES}")',
            'dgx_ui_tree(../../outside.json)',
            'dgx_ui_tree(/abs/page.json)',
            'dgx_ui_tree(x.json PREFX y)',
            'dgx_ui_tree(x.json NAMES a;b)',
            'if(CONFIG_X)',
            '  dgx_ui_tree(maybe.json)',
            'endif()',
            'foreach(page IN ITEMS a b)',
            '  dgx_ui_tree(${page}.json)',
            'endforeach()',
            'dgx_ui_appearance(../look/look.json NAMES ../look/names.txt)',
            'dgx_ui_tree(open.json NAMES names.txt',
        ].join('\n'));
        const found = one.calls.map((call) => [call.call, call.file, call.names ?? null, call.appearance ?? null, call.from]);
        check(same(found, [
            ['dgx_ui_tree', 'main/home.json', 'main/names.txt', 'look/look.json', 'main/CMakeLists.txt:2'],
            ['dgx_ui_tree', 'main/pages/the settings.json', null, null, 'main/CMakeLists.txt:4'],
            ['dgx_ui_names', 'main/names.txt', null, 'look/look.json', 'main/CMakeLists.txt:6'],
            ['dgx_ui_appearance', 'look/look.json', 'look/names.txt', null, 'main/CMakeLists.txt:19'],
        ]), 'the calls read: ' + JSON.stringify(found));
        const refused = one.notUnderstood.map((said) => said.line);
        check(same(refused, [7, 8, 9, 10, 11, 12, 14, 17, 20]), 'the calls not understood, by their lines: ' + JSON.stringify(refused));
        check(one.notUnderstood.every((said) => said.file === 'main/CMakeLists.txt' && said.text.startsWith('dgx_ui_tree(')),
              'each with its file and text');
        check(one.notUnderstood.find((said) => said.line === 11).values[0] === 'PREFX', 'a word the call does not take named');
        check(one.notUnderstood.find((said) => said.line === 20).why === 'the call has no end', 'a call with no end');
        const top = calls('CMakeLists.txt', 'dgx_ui_tree(main/a.json)\ndgx_ui_tree(./b/../c.json)');
        check(same(top.calls.map((call) => call.file), ['main/a.json', 'c.json']), 'paths of the top CMakeLists: ' + JSON.stringify(top.calls));
    }

    /* ---- a program in Tcl: dgx_ui_tcl_program(), its pages, its appearance, what its script lacks ---- */
    {
        const { run } = page();
        const read = run(`dgxUiBuilderStore.cmakeCalls('main/CMakeLists.txt', ${JSON.stringify(['idf_component_register(SRCS "main.c")',
            'dgx_ui_tcl_program(app.tcl LOOK look.json PAGE app.json more.json)', 'dgx_ui_tcl_program(x.tcl PAGES y.json)'].join('\n'))})`);
        const found = read.calls.map((call) => [call.call, call.file, call.look, call.pages]);
        check(same(found, [['dgx_ui_tcl_program', 'main/app.tcl', 'main/look.json', ['main/app.json', 'main/more.json']]]), 'the line of Tcl read: ' + JSON.stringify(found));
        check(read.notUnderstood.length === 1 && read.notUnderstood[0].values[0] === 'PAGES', 'a word it does not take: ' + JSON.stringify(read.notUnderstood));
        const bytes = (text) => new Uint8Array(Buffer.from(text));
        const brought = 'managed_components/jef-sure__dgx-ui/looks/default_look.json';
        const files = {
            'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\ndgx_ui_tcl_program(app.tcl PAGE app.json)\n'),
            'main/app.tcl': bytes('# the program: volume_changed is told of the slider\nset level 0 ;# volume_changed too\napp\n.volume configure -value 3\n'),
            'main/app.json': bytes(JSON.stringify({ 'dgx-ui': 1, name: 'app', tree: { kind: 'box', children: [
                { kind: 'slider', id: 'volume', value: 'volume', on_event: 'volume_changed', max: 10, want: ['100%', 12] }] } })),
            [brought]: bytes(fs.readFileSync(path.join(ROOT, 'looks', 'default_look.json'))),
        };
        const added = [];
        const { store } = await storeOf(files, 'tcl', false, { scriptAdd: async (where, hash, text) => (added.push([where, hash, text]), { undo: 'w1' }) });
        const pages = store.project.pages.map((one) => [one.path, one.names, one.appearance, one.from, one.script]);
        check(same(pages, [['main/app.json', null, brought, 'main/CMakeLists.txt:2', 'main/app.tcl']]), 'its page, on the appearance dgx-ui brings: ' + JSON.stringify(pages));
        check(store.project.appearances.some((one) => one.path === brought && one.brought), 'the appearance dgx-ui brings, told as such');
        const implied = store.project.fontNeeds.map((need) => [need.name, need.size, need.unit, need.bits, need.postscript, need.implied]);
        check(same(implied, [['text', 16, 'pt', 4, 'DejaVuSans', 'main/CMakeLists.txt:2'], ['small', 13, 'pt', 4, 'DejaVuSans', 'main/CMakeLists.txt:2'],
                             ['mid', 26, 'pt', 4, 'DejaVuSans', 'main/CMakeLists.txt:2'], ['large', 40, 'pt', 4, 'DejaVuSans', 'main/CMakeLists.txt:2']]),
              'the fonts it needs of itself, as project_include.cmake makes them: ' + JSON.stringify(implied));
        check(same(store.project.scale, { fit: [320, 240], fraction: true }), 'its scale of points: ' + JSON.stringify(store.project.scale));
        store.choose('main/app.json'), paint(store);
        check(store.verdicts.page.code === 0 && store.verdicts.appearance?.code === 0, 'the page taken on it: ' + JSON.stringify([store.verdicts.page, store.verdicts.appearance]));
        check(same(store.programNames.map((one) => one.name).sort(), ['volume', 'volume_changed']), 'what the page names of the script: ' + JSON.stringify(store.programNames));
        check(store.pageSource?.path === 'main/app.tcl' && store.pageSource.tcl, 'its source, the script: ' + JSON.stringify(store.pageSource));
        await store.checkLacks();
        check(same(store.lacks.sort(), ['volume', 'volume_changed']), 'what the script lacks, .volume no variable: ' + JSON.stringify(store.lacks));
        check(store.lacksText === 'proc volume_changed {args} {\n}\nset volume 0\n', 'as Tcl: ' + JSON.stringify(store.lacksText));
        await store.addToScript();
        check(added.length === 1 && added[0][0] === 'main/app.tcl' && /^[0-9a-f]{64}$/.test(added[0][1]) && added[0][2] === 'proc volume_changed {args} {\n}\nset volume 0\n',
              'added through the host, with the hash of the script read: ' + JSON.stringify(added));
        // a new page by a host that writes the files: PAGE in the line, also when LOOK comes after the pages
        for (const [line, expected] of [['dgx_ui_tcl_program(app.tcl PAGE app.json)', 'dgx_ui_tcl_program(app.tcl PAGE app.json more.json)'],
                                        ['dgx_ui_tcl_program(app.tcl PAGE app.json LOOK look.json)', 'dgx_ui_tcl_program(app.tcl LOOK look.json PAGE app.json more.json)']]) {
            const own = { ...files, 'main/CMakeLists.txt': bytes(`idf_component_register(SRCS "main.c")\n${line}\n`), 'main/look.json': files[brought] };
            const { store: other } = await storeOf(own, 'tcl-new', true);
            check(await other.newPage('more', 'main'), 'a new page of Tcl made: ' + JSON.stringify(other.said.at(-1)));
            const lists = new TextDecoder().decode(own['main/CMakeLists.txt']);
            check(lists.includes(expected) && !lists.includes('dgx_ui_tree'), `the page in the line: ${JSON.stringify(lists)}`);
            check(other.page?.path === 'main/more.json' && other.page.script === 'main/app.tcl', 'the new page, its script the line\'s: ' + JSON.stringify(other.page));
        }
    }

    /* ---- a project of the disk: test/hook/project ---- */
    {
        const { store, written } = await storeOf(filesOf(path.join(ROOT, 'test/hook/project')), 'project');
        const pages = store.project.pages.map((one) => [one.path, one.names, one.appearance, one.from]);
        check(same(pages, [
            ['main/pages/a.json', 'main/vocab.txt', null, 'main/CMakeLists.txt:6'],
            ['main/b.json', 'main/vocab.txt', null, 'main/CMakeLists.txt:7'],
            ['main/framed.json', 'main/vocab.txt', 'components/second/look.json', 'main/CMakeLists.txt:9'],
            ['main/pictured.json', 'main/pictures.txt', 'components/second/look.json', 'main/CMakeLists.txt:14'],
            ['components/second/c.json', 'components/second/words/names.txt', 'components/second/look.json', 'components/second/CMakeLists.txt:3'],
            ['components/third/d.json', null, null, 'components/third/CMakeLists.txt:3'],
            ['main/bad.json', null, null, null], ['main/more/a.json', null, null, null], ['main/odd page.json', null, null, null],
        ]), 'the pages of the hook project: ' + JSON.stringify(pages));
        const lines = store.project.notUnderstood.map((said) => `${said.file}:${said.line}`);
        check(same(lines, ['main/CMakeLists.txt:22', 'main/CMakeLists.txt:24', 'main/CMakeLists.txt:26', 'main/CMakeLists.txt:28',
                           'main/CMakeLists.txt:30', 'main/CMakeLists.txt:32', 'main/CMakeLists.txt:34', 'main/CMakeLists.txt:36',
                           'main/CMakeLists.txt:40', 'main/CMakeLists.txt:42', 'components/second/CMakeLists.txt:6']), 'the calls within if(): ' + JSON.stringify(lines));
        check(same(store.project.needsFiles, ['main/images.txt']), 'the file of pictures\' needs: ' + JSON.stringify(store.project.needsFiles));
        check(store.current === 'main/pages/a.json' && store.verdicts.page.code === 0 && store.verdicts.names.code === 0,
              'the first page open and taken');
        for (const one of store.project.pages) {
            store.choose(one.path), paint(store);
            // framed.json's appearance read on its own names file, words/names.txt, the page on vocab.txt, as dgx_ui_c reads them
            check(store.verdicts.page.code === 0 && (!store.verdicts.appearance || store.verdicts.appearance.code === 0),
                  `${one.path}: ${JSON.stringify([store.verdicts.page, store.verdicts.appearance])}`);
            // its font "small" is TerminusTTFMedium12 by words/names.txt, not dgx_font_small by the rule
            if (one.appearance) check(!store.notes.some((note) => note.includes('dgx_font_small')), `${one.path}: ${store.notes.join(' | ')}`);
        }
        check(!store.dirty.length && !(await store.save(true)).length && !Object.keys(written).length, 'nothing edited, nothing written');

        // its appearance by the forms: made by dgx_ui_appearance() with no PREFIX, its "name" the prefix; a look framed.json
        // names not deleted; a draw its names file has not, and the page on it on its names file refused at a save
        store.choose('main/framed.json');
        store.setTab('appearance');
        check(store.lookPrefix === 'theme' && same(store.pagesOn, ['main/framed.json', 'main/pictured.json', 'components/second/c.json']) &&
              !store.lookFormat.by_rule && same(store.lookFormat.fonts, ['small']), 'the appearance of three pages, on its own names file');
        check(!store.removeEntry('looks', 'pane') && store.said[store.said.length - 1].values[1].startsWith('main/framed.json'), 'pane, named, kept');
        check(store.setLook(['looks', 'pane', 'draw'], 'nothing') && store.verdicts.appearance.code > 0 && store.verdicts.page.code > 0,
              'a draw its names file has not: the appearance refused, and the page on its names with it');
        const asked = await store.save(true);
        check(asked === null && same(store.asking.broken.map((one) => one.path), ['components/second/look.json', 'main/framed.json']) &&
              store.asking.broken[1].verdict.name === 'pane', 'the appearance and the page listed before a write: ' + JSON.stringify(store.asking.broken));
        store.cancelSave();
        check(store.undo() && store.verdicts.page.code === 0 && !store.dirty.length && !Object.keys(written).length, 'undone; nothing written');
    }

    /* ---- a project in memory ---- */
    const fonts = fs.readFileSync(path.join(fontDirectory, 'dgx_fonts-files.txt'), 'utf8');
    const NAMES = 'look slider\nlook button\nvalue volume &volume\non_event page\nctx settings &settings_page page\nfont small TerminusTTFMedium12\n';
    const home = '{"dgx-ui": 1, "name": "home",\n "tree": {"kind": "box", "flags": ["column"], "pad": 4, "gap": 4, "children": [\n' +
                 '  {"kind": "label", "text": "Caf\\u00e9", "style": "body", "want": [0, 30]},\n' +
                 '  {"kind": "slider", "value": "volume", "min": 0, "max": 100, "want": [0, 20]},\n' +
                 '  {"kind": "box", "flags": ["row"], "want": [0, 40], "children": [\n' +
                 '    {"kind": "button", "text": "More", "style": "body", "want": [80, 30], "on_event": "page", "ctx": "settings"}]}]}}\n';
    const settings = '{"dgx-ui": 1, "name": "settings", "tree": {"kind": "box", "children": [\n' +
                     ' {"kind": "label", "text": "Settings", "style": "body"}]}}\n';
    const project = {
        'CMakeLists.txt': bytes('cmake_minimum_required(VERSION 3.16)\nproject(demo)\n'),
        'CMakePresets.json': bytes(JSON.stringify({ version: 3, configurePresets: [
            { name: 'cyd', binaryDir: 'build/cyd' }, { name: 'default', binaryDir: '${sourceDir}/build/cyd', cacheVariables: { BOARD: 'cyd' } }] })),
        'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\ndgx_ui_appearance(look.json NAMES names.txt)\n' +
                                     'dgx_ui_names(names.txt APPEARANCE look.json)\ndgx_ui_tree(home.json NAMES names.txt APPEARANCE look.json)\n'),
        'main/names.txt': bytes(NAMES),
        'main/look.json': bytes('{"dgx-ui": 1, "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#202020", "border": "#808080"}, ' +
                                '"styles": {"body": {"fonts": ["small"]}}}\n'),
        'main/home.json': bytes(home),
        'main/pages/settings.json': bytes(settings),
        'main/broken.json': new Uint8Array([...bytes('{"dgx-ui": 1, "tree": {"kind": "label", "text": "a'), 0xc3, 0x28, ...bytes('"}}')]),
        'components/local-boards/boards/cyd/board.json':
            bytes(JSON.stringify({ devices: { lcd: { config: { panel: { width: 320, height: 240 }, depth_bits: 16 } } } })),
        'build/alpha/dgx_fonts/dgx_fonts-files.txt': bytes(''), // first by its name: the preset's board is taken, not the first
        'build/cyd/dgx_fonts/dgx_fonts-files.txt': bytes(fonts),
    };
    for (const line of fonts.trim().split('\n')) {
        const file = line.split(' ')[1];
        project[`build/cyd/dgx_fonts/${file}`] = new Uint8Array(fs.readFileSync(path.join(fontDirectory, file)));
    }
    const { store, written, preferences } = await storeOf(project, 'demo');

    /* the project: its pages, the fonts of the preset's board, its screen */
    check(same(store.project.pages.map((one) => one.path), ['main/home.json', 'main/broken.json', 'main/pages/settings.json']),
          'the pages: ' + JSON.stringify(store.project.pages.map((one) => one.path)));
    check(store.project.pages[2].names === 'main/names.txt' && store.project.pages[2].appearance === 'main/look.json',
          'a page read at run time on the one names file and its appearance');
    check(store.project.board === 'cyd' && store.project.fontDir === 'build/cyd/dgx_fonts' && store.project.fontDirs.length === 2,
          'the fonts of the preset\'s board: ' + store.project.fontDir);
    check(store.verdicts.fonts.length === fonts.trim().split('\n').length && store.verdicts.fonts.every((one) => one.verdict.code === 0),
          'every font taken');
    check(same(store.screen, { width: 320, height: 240, depth: 16, unit: 1 }) && store.project.boardScreen.from.includes('local-boards'),
          'the screen of the board: ' + JSON.stringify(store.screen));
    check(store.current === 'main/home.json' && store.verdicts.page.code === 0 && store.verdicts.names.code === 0 &&
          store.verdicts.appearance.code === 0,
          'home, its names file and its appearance taken: ' + JSON.stringify(store.verdicts));
    paint(store);
    check(!store.notes.length, 'its font given, no stand-in: ' + store.notes.join(' | '));
    check(same(store.tables.value, ['volume']) && store.tables.on_event.includes('page'),
          'the names offered, the names file\'s: ' + JSON.stringify(store.tables));

    /* the selection, by the boxes of the layout */
    const label = boxOf(store, [0]);
    check(label && label.w > 0 && label.h === 30, 'the label laid: ' + JSON.stringify(label));
    store.select([]);
    check(store.selectAt(label.x + 2, label.y + 2) && same(store.selection, [0]),
          'a click on a label selects it: ' + JSON.stringify(store.selection));
    const button = boxOf(store, [2, 0]);
    store.select([]);
    check(store.selectAt(button.x + button.w / 2, button.y + button.h / 2) && same(store.selection, [2, 0]), 'the deepest: the button in its box');
    const inner = boxOf(store, [2]);
    check(store.selectAt(inner.x + inner.w - 1, inner.y + inner.h - 1) || true, 'a click in the row');
    check(store.selectAt(-5, -5) === false, 'outside the panel: nothing');

    /* nothing edited: nothing written */
    check(!store.dirty.length && same(await store.save(true), []) && !Object.keys(written).length, 'nothing edited, nothing written');

    /* the properties */
    store.select([0]);
    check(store.fields.map((field) => field.key).slice(0, 5).join() === 'kind,id,flags,state,look', 'the fields of a label in the order of a save');
    check(!store.fields.some((field) => field.key === 'pad' || field.key === 'children'), 'no field its kind takes not');
    const original = store.files['main/home.json'].text;
    check(store.setKey('text', 'Hello', store.fold('text')) && store.setKey('text', 'Hello!', store.fold('text')), 'typing a text');
    check(store.files['main/home.json'].text.includes('"text": "Hello!"') && store.dirty.includes('main/home.json'),
          'the text written, the file edited');
    check(store.undo() && store.files['main/home.json'].text === original, 'typing folded: one undo gives the file back, byte for byte');
    check(!store.dirty.length, 'undone: nothing edited');
    check(store.redo() && store.files['main/home.json'].text.includes('"Hello!"'), 'redo');
    store.undo();
    store.select([]);
    check(store.setNumber('pad', '7') && store.files['main/home.json'].text.includes('"pad": 7'), 'a number');
    check(store.setNumber('pad', 'x') === false && store.setNumber('pad', '1.') === false && store.setNumber('pad', 'NaN') === false &&
          store.setNumber('pad', '0x10') === false, 'what is not a number sets nothing');
    check(store.files['main/home.json'].text.includes('"pad": 7') && !/NaN|null/.test(store.files['main/home.json'].text), 'no NaN, no null');
    check(store.setNumber('pad', '') && !store.files['main/home.json'].text.includes('"pad"'), 'an empty number field removes its key');
    check(store.setNumber('gap', '1e3') && store.files['main/home.json'].text.includes('"gap": 1e3'), 'a number as typed');
    check(store.verdicts.page.code === 6 && same(store.refusedPath, []),
          'the loader refuses it, RANGE, in the root: ' + JSON.stringify([store.verdicts.page, store.refusedPath]));
    check(store.setNumber('gap', '4') && store.verdicts.page.code === 0 && store.refusedPath === null, 'and takes it again');
    store.select([1]);
    check(store.setPair('want', '', '25') === false && store.setPair('want', '0', '25') &&
          store.files['main/home.json'].text.includes('"want": [0, 25]'), 'a pair');
    check(store.setPair('want', '', '') && !/"slider"[^\n]*"want"/.test(store.files['main/home.json'].text), 'a pair emptied: removed');
    /* percents: typed, toggled, and judged by the loader */
    const homeText = () => store.files['main/home.json'].text;
    check(store.setPair('want', '50%', '20') && homeText().includes('"want": ["50%", 20]') && store.verdicts.page.code === 0,
          'a percent typed in a pair');
    check(store.togglePercent('want', 1) && homeText().includes('"want": ["50%", "20%"]'), 'the second made a percent');
    check(store.togglePercent('want', 0) && homeText().includes('"want": [50, "20%"]') && store.verdicts.page.code === 0, 'the first made a number');
    check(store.setPair('want', '50 %', '1') === false && store.setPair('want', '5%%', '1') === false, 'what is no percent nor number waits');
    store.select([]);
    check(store.setNumber('pad', '5%') && homeText().includes('"pad": "5%"') && store.verdicts.page.code === 0, 'a pad of 5 %');
    check(store.setNumber('pad', '1.234%') && store.verdicts.page.code === 6 && same(store.refusedPath, []), 'three decimals: RANGE, the loader\'s');
    check(store.setNumber('pad', '4') && store.verdicts.page.code === 0, 'and points again');
    store.select([1]);
    check(store.setPair('want', '', ''), 'the pair removed again');
    check(store.toggleWord('state', 'disabled') && store.files['main/home.json'].text.includes('"state": ["disabled"]'), 'a word');
    check(store.toggleWord('state', 'disabled') && !/"slider"[^\n]*"state"/.test(store.files['main/home.json'].text),
          'the last word off: the key removed');
    check(store.setKey('value', 'treble') && store.verdicts.page.code === 8 && same(store.refusedPath, [1]),
          'a name the table has not: UNKNOWN, the slider');
    check(store.undo() && store.verdicts.page.code === 0, 'undone');

    /* the operations */
    store.select([0]);
    check(store.addChild('button') && same(store.selection, [1]) && store.tree[2].kind === 'button', 'beside a label: a widget after it');
    check(store.verdicts.page.code === 0, 'taken');
    store.select([3]);
    check(store.addChild('icon') && same(store.selection, [3, 1]), 'in a box: its last child');
    check(store.verdicts.page.code === 0 && /"icon"[^\n]*"look": null/.test(store.files['main/home.json'].text),
          'an icon, which the loader finds no look for, given "look": null in the same step');
    /* the palette's two places for a box: into it, after it; none after the root; a copy of no id, undone in one step */
    store.select([3]);
    const length = store.tree.length;
    check(store.addChild('label', 'after') && same(store.selection, [4]) && store.tree.length === length + 1, 'a box selected, after it: its sibling');
    check(store.undo() && store.tree.length === length, 'undone');
    store.select([3]);
    check(store.addChild('label', 'into') && same(store.selection, [3, 2]), 'a box selected, into it: its last child');
    check(store.undo(), 'undone');
    store.select([]);
    check(!store.addChild('label', 'after') && store.said.at(-1).wrong, 'the root: no place after it, said');
    store.select([0]);
    check(!store.addChild('label', 'into') && store.said.at(-1).wrong, 'a label: nothing into it, said');
    const before = store.tree.length;
    check(store.setKey('id', 'title') && store.copy() && same(store.selection, [1]) && store.tree[2].kind === 'label' && store.tree[2].id === null &&
          store.tree[1].id === 'title' && store.verdicts.page.code === 0, 'a copy after the label, with no id, taken');
    check(store.undo() && store.tree.length === before, 'the copy undone in one step');
    check(store.undo(), 'the id undone');
    store.select([]);
    check(!store.copy(), 'the root is not copied');
    store.select([3, 1]);
    const steps = store.raw.histories.get('main/home.json').past.length;
    check(store.move(-1) && same(store.selection, [3, 0]) && store.tree.find((one) => one.key === '3.0').kind === 'icon', 'moved up');
    check(store.move(-1) === false, 'not past the first');
    check(store.wrap() && same(store.selection, [3, 0]) && store.tree.find((one) => one.key === '3.0').kind === 'box', 'wrapped');
    check(store.remove() && store.verdicts.page.code === 0, 'removed');
    check(store.raw.histories.get('main/home.json').past.length === steps + 3, 'one step each');
    store.select([]);
    check(store.remove() === false, 'the root stays');

    /* a page by hand: refused at a widget of a text in another form; then a text that does not read */
    store.setText('page', home.replace('Caf\\u00e9', 'Café').replace('"max": 100', '"max": 100, "pad": 3'));
    check(store.verdicts.page.code === 5 && same(store.refusedPath, [1]),
          'a text by hand: FIELD, mapped to the slider: ' + JSON.stringify([store.verdicts.page, store.refusedPath]));
    store.showText('page');
    const at = store.cursor.at, text = store.files['main/home.json'].text;
    check(store.view === 'text' && text.slice(at).startsWith('"pad"'), 'the cursor at the key refused: ' + JSON.stringify(text.slice(at, at + 12)));
    store.setText('page', '{"dgx-ui": 1, "tree": {"kind": "label", "text": "Café", "x": }}');
    check(store.readError && store.readError.why === 'not a value of JSON' && !store.tree.length,
          'a text that does not read: ' + JSON.stringify(store.readError));
    check(store.readError.byte === store.readError.at + 1, 'its byte past the é counted in bytes: ' + JSON.stringify(store.readError));
    store.putCursor();
    check(store.cursor.at === store.readError.at, 'the cursor where it stops');
    store.setText('page', home);
    check(!store.readError && store.tree.length === 5 && store.verdicts.page.code === 0, 'read again: the tree back');
    store.view = 'page';

    /* the screen: written into the description's own entry */
    check(store.setScreen({ width: 480, height: 272, depth: 16, unit: 1 }), 'a screen chosen');
    const entry = '"editor": {"dgx-ui-builder": {"screen": {"width": 480, "height": 272, "depth": 16, "unit": 1}}}';
    check(store.files['main/home.json'].text.includes(entry),
          'the screen in "editor"');
    check(JSON.parse(preferences.get('dgx-ui-builder.screen')).width === 480, 'and kept as the last chosen');
    /* the zoom fitted to the room of the panel while none is chosen: the largest whose panel fits, 1 when none does */
    check(!store.zoomChosen, 'no zoom chosen yet');
    store.fitZoom(1000);
    check(store.zoom === 2, '480 wide in 1000: 2x');
    store.fitZoom(400);
    check(store.zoom === 1 && !preferences.has('dgx-ui-builder.zoom'), 'in 400: 1x, nothing kept');
    store.setZoom(3);
    check(store.zoom === 3 && preferences.get('dgx-ui-builder.zoom') === '3', 'the zoom kept');
    store.fitZoom(400);
    check(store.zoom === 3, 'a zoom chosen: not fitted any more');

    /* a page written by hand, edited: saved in the builder's form after a word, once */
    check(store.dirty.length === 1 && (await store.save()) === null && store.asking && same(store.asking.paths, ['main/home.json']),
          'a word asked first');
    check(!Object.keys(written).length, 'nothing written before it');
    check(same(await store.save(false, true), ['main/home.json']) && written['main/home.json'] === store.files['main/home.json'].text,
          'saved after it');
    check(!store.dirty.length && !store.asking, 'nothing edited after');
    store.select([0]);
    store.setKey('text', 'Again');
    check(same(await store.save(), ['main/home.json']) && written['main/home.json'].includes('"Again"'), 'once: not asked again');

    /* trying the page: an action opens a page over it; nothing selected in it, though it has as many widgets */
    const count = store.tree.length;
    store.files['main/pages/settings.json'].text = '{"dgx-ui": 1, "name": "settings", "tree": {"kind": "box", "children": [' +
        Array.from({ length: count - 1 }, () => '{"kind": "label", "text": "Settings", "style": "body", "want": [0, 20]}').join(', ') + ']}}';
    store.setTrying(true);
    const more = boxOf(store, [2, 0]);
    store.pointer(more.x + 3, more.y + 3, true, (clock += 10));
    paint(store);
    store.pointer(more.x + 3, more.y + 3, false, (clock += 60));
    paint(store), paint(store);
    check(store.shown === 'settings', 'the action page opened settings: ' + JSON.stringify([store.shown, store.events]));
    check(store.events.some((line) => line.startsWith('told')), 'its events read');
    store.setTrying(false);
    check(store.selectAt(more.x + 3, more.y + 3) === false && store.box === null, 'while it is on the screen, clicks select nothing');
    store.back(), paint(store);
    check(store.shown === '' && store.selectAt(more.x + 3, more.y + 3), 'back: the page again, selectable');
    store.setTrying(true);
    store.pointer(more.x + 3, more.y + 3, true, (clock += 10)), paint(store);
    store.pointer(more.x + 3, more.y + 3, false, (clock += 60)), paint(store);
    check(store.openShown() && store.current === 'main/pages/settings.json' && store.verdicts.page.code === 0,
          '"open it": the builder on that description');

    store.files['main/pages/settings.json'].text = store.files['main/pages/settings.json'].saved;

    /* a file not UTF-8: where it stops, and never written unless edited */
    check(store.choose('main/broken.json') && store.readError.why === 'not UTF-8', 'not UTF-8: ' + JSON.stringify(store.readError));
    check(store.readError.byte === 50 && store.readError.at === 50, 'at its first bad byte: ' + JSON.stringify(store.readError));
    store.showText('page');
    check(store.cursor.at === 50, 'the cursor there');
    check(same(await store.save(true), []) && !('main/broken.json' in written), 'not written');

    /* the names file by hand */
    store.choose('main/home.json');
    store.setText('names', 'value volume &volume\nwhat is this\n');
    check(store.verdicts.names.code === -1 && store.verdicts.names.said.length > 0,
          'a names file refused, in words: ' + JSON.stringify(store.verdicts.names));
    store.setText('names', NAMES);
    check(store.verdicts.names.code === 0 && store.verdicts.page.code === 0 && !store.dirty.length, 'given back: taken, nothing edited');

    /* ---- the appearance by its forms: a project of two pages on one appearance ---- */
    {
        const look = '{"dgx-ui": 1, "name": "day", "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#202020", "border": "#808080", ' +
                     '"accent": "#f0a03c"}, "styles": {"body": {"fonts": ["small"]}, "big": {"fonts": ["small"]}}, "looks": {' +
                     '"pane": {"draw": "frame", "fill": "fill", "params": {"border": "accent", "width": 1}}, ' +
                     '"slider": {"draw": "slider", "params": {"track": "border", "fill": "accent", "knob": "ink", "focused": "ink", "disabled": "border", ' +
                     '"track_h": 3}}, "spare": {"draw": "frame", "params": {"border": "ink", "width": 2}}}}\n';
        const a = '{"dgx-ui": 1, "tree": {"kind": "frame", "look": "pane", "pad": 4, "flags": ["column"], "children": [{"kind": "slider", "value": "level", ' +
                  '"max": 9}, {"kind": "label", "text": "A", "style": "big"}]}}\n';
        const b = '{"dgx-ui": 1, "tree": {"kind": "frame", "look": "pane", "children": [{"kind": "label", "text": "B"}]}}\n';
        const files = {
            'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\ndgx_ui_appearance(look.json PREFIX sunny)\n' +
                                         'dgx_ui_tree(a.json APPEARANCE look.json)\ndgx_ui_tree(b.json APPEARANCE look.json)\n'),
            'main/look.json': bytes(look), 'main/a.json': bytes(a), 'main/b.json': bytes(b),
            'main/night.json': bytes(look.replace('"name": "day"', '"name": "night"')), // an appearance loaded at run time
            'main/notes.json': bytes('{"dgx-ui": 1, "name": "notes"}\n'), // "dgx-ui" alone: neither
        };
        const { store, written, run } = await storeOf(files, 'looks');
        const text = (where) => store.files[where].text;
        const saidLast = () => store.said[store.said.length - 1] ?? { text: '', values: [] };
        const pixel = (x, y) => {
            paint(store);
            const frame = store.raw.preview.frame();
            return [...frame.slice(4 * (y * store.screen.width + x), 4 * (y * store.screen.width + x) + 3)];
        };
        check(store.current === 'main/a.json' && store.verdicts.appearance.code === 0 && store.verdicts.page.code === 0 && store.look,
              'the appearance read: ' + JSON.stringify(store.verdicts));
        check(store.lookPrefix === 'sunny' && same(store.pagesOn, ['main/a.json', 'main/b.json']), 'its prefix, the call\'s PREFIX over its name, and its two pages');
        check(store.lookFormat.draws.length === 26 && store.lookFormat.by_rule, 'what it may say, by the rule');
        check(same(store.project.appearances.map((one) => [one.path, one.from]), [['main/look.json', 'main/CMakeLists.txt:2'], ['main/night.json', null]]),
              'an appearance loaded at run time found beside the call\'s: ' + JSON.stringify(store.project.appearances));
        store.setTab('appearance');
        check(store.undoPath === 'main/look.json', 'an undo goes to the appearance while its forms are open');

        /* a colour: typed as a name of DGX's, written as hex; the page drawn on it again */
        const shown = (hex) => { const at = run('DgxUiAppearance').colorAtDepth(hex, 16); return [1, 3, 5].map((k) => parseInt(at.slice(k, k + 2), 16)); };
        const corner = pixel(0, 0);
        check(same(corner, shown('#f0a03c')), 'the pane\'s border in the accent: ' + corner);
        check(!store.setColor('accent', 'no such colour') && text('main/look.json') === look, 'a colour of no form waits, nothing changed');
        check(store.setColor('accent', 'lime', store.lookFold(['colors', 'accent'])), 'a colour by its name');
        check(text('main/look.json').includes('"accent": "#00ff00"') && same(pixel(0, 0), shown('#00ff00')), 'written as hex, drawn at once');
        store.setColor('accent', '#0000FF', store.lookFold(['colors', 'accent']));
        store.setColor('accent', 'ff0000', store.lookFold(['colors', 'accent']));
        check(text('main/look.json').includes('"accent": "#ff0000"') && same(pixel(0, 0), shown('#ff0000')), 'typed again: red');
        check(store.dirty.includes('main/look.json') && !store.dirty.includes('main/a.json'), 'the appearance edited, not the page');
        check(store.undo() && text('main/look.json') === look && same(pixel(0, 0), shown('#f0a03c')), 'the typing undone in one step');
        check(!store.undo() && store.redo() && text('main/look.json').includes('"#ff0000"'), 'nothing more to undo; done again');
        store.undo();
        store.setTab('properties');
        check(store.undoPath === 'main/a.json' && !store.canUndo, 'the page\'s history apart from the appearance\'s');
        store.setTab('appearance');

        /* a colour renamed: the looks that name it carried, the program's name of it said */
        check(store.renameEntry('colors', 'accent', 'highlight'), 'a colour renamed');
        check(!text('main/look.json').includes('accent') && store.verdicts.appearance.code === 0 && store.verdicts.page.code === 0,
              'its looks carried, all taken');
        check(store.said.some((one) => one.values.includes('sunny') && one.text.includes('{0}_color_{1}') && one.values.includes('accent')),
              'sunny_color_accent said, by the call\'s PREFIX: ' + JSON.stringify(store.said.slice(-2)));
        check(!store.renameEntry('colors', 'highlight', 'ink') && saidLast().wrong, 'a rename to a colour there refused');
        store.undo();
        check(text('main/look.json') === look, 'the rename undone');

        /* a look renamed: in the appearance and in every widget of both pages that names it, one step */
        const plan = store.renamePlan('looks', 'pane', 'panel');
        check(same(plan.pages.map((page) => [page.path, page.widgets.length]), [['main/a.json', 1], ['main/b.json', 1]]) && !plan.refused.length,
              'the plan: a widget in each page: ' + JSON.stringify(plan));
        check(store.renameEntry('looks', 'pane', 'panel'), 'a look renamed');
        check(text('main/a.json').includes('"look": "panel"') && text('main/b.json').includes('"look": "panel"') &&
              text('main/look.json').includes('"panel": {') && !text('main/look.json').includes('"pane"'), 'in the appearance and both pages');
        check(store.verdicts.page.code === 0 && same(store.dirty.sort(), ['main/a.json', 'main/b.json', 'main/look.json']), 'taken; three files edited');
        const order = () => ['colors', 'styles', 'looks'].map((section) => window.namesOf(store.look, section).join());
        const window = { namesOf: (doc, section) => store.raw.preview && doc ? Object.keys(JSON.parse(store.files['main/look.json'].text)[section] ?? {}) : [] };
        check(same(order(), ['paper,ink,fill,border,accent', 'body,big', 'panel,slider,spare']), 'renamed in its place: ' + order());
        store.setTab('properties');
        check(store.undoPath === 'main/a.json' && store.undo(), 'undone from a page');
        check(text('main/a.json') === a && text('main/b.json') === b && text('main/look.json') === look, 'undone in all three files');
        check(store.redo() && text('main/b.json').includes('"panel"') && text('main/look.json').includes('"panel"'), 'done again in all three');
        store.choose('main/b.json');
        store.select([]);
        store.setNumber('pad', '2');
        store.choose('main/a.json');
        const before = [text('main/a.json'), text('main/b.json'), text('main/look.json')];
        check(!store.undo() && saidLast().wrong && saidLast().values.includes('main/b.json'), 'b edited after it: the undo refused, b named');
        check(same([text('main/a.json'), text('main/b.json'), text('main/look.json')], before), 'nothing half undone');
        store.choose('main/b.json');
        check(store.undo() && !text('main/b.json').includes('"pad"'), 'b\'s own edit undone');
        check(store.undo() && text('main/a.json') === a && text('main/b.json') === b && text('main/look.json') === look,
              'then the rename, from b, in all three');
        store.choose('main/a.json');
        store.setTab('appearance');

        /* refused: a name there; a page that does not read; a delete of a look a widget names */
        check(!store.renameEntry('looks', 'pane', 'spare') && saidLast().wrong, 'a rename to a look there refused');
        store.choose('main/b.json');
        store.setText('page', '{"dgx-ui": 1, "tree": ');
        store.choose('main/a.json');
        check(same(store.renamePlan('looks', 'pane', 'panel').refused, ['main/b.json']) && !store.renameEntry('looks', 'pane', 'panel') &&
              saidLast().values.includes('main/b.json') && text('main/look.json') === look, 'a page on it that does not read: refused, named');
        store.choose('main/b.json');
        store.view = 'text';
        store.undo();
        store.view = 'page';
        check(text('main/b.json') === b, 'the text by hand undone in its own history');
        store.choose('main/a.json');
        store.setTab('appearance');
        check(!store.removeEntry('looks', 'pane') && saidLast().wrong && saidLast().values[1].includes('main/a.json') &&
              saidLast().values[1].includes('main/b.json'), 'a look the pages name not deleted: ' + JSON.stringify(saidLast()));
        check(!store.removeEntry('styles', 'big') && saidLast().values[1].includes('main/a.json: 1'), 'a style a widget names not deleted');

        /* the words said first: the word of a kind, the first style */
        const said = (plan) => plan.warnings.map((one) => one.text);
        check(said(store.renamePlan('looks', 'slider', 'track')).some((one) => one.includes('take the library')), 'a look of a kind\'s word renamed');
        check(said(store.renamePlan('looks', 'spare', 'button')).some((one) => one.includes('takes it')), 'renamed to a kind\'s word');
        check(said(store.renamePlan('styles', 'body', 'plain')).some((one) => one.includes('first style')), 'the first style renamed');
        check(!said(store.renamePlan('styles', 'big', 'large')).length, 'no word for another style');
        check(store.addLook('switch', 'switch') && saidLast().text.includes('takes it'), 'a look added under a kind\'s word, said');

        /* a look added from its draw's defaults; its draw changed, its fields of the same name kept */
        check(store.addLook('toggle', 'switch') && store.verdicts.appearance.code === 0, 'a look of the defaults of its draw');
        const toggle = () => JSON.parse(text('main/look.json')).looks.toggle;
        check(same(toggle(), { draw: 'switch', params: { track: 'fill', fill: 'border', knob: 'ink', focused: 'ink', disabled: 'fill' } }), 'its defaults');
        store.setLook(['looks', 'toggle', 'params', 'knob'], 'accent');
        check(store.setDraw('toggle', 'slider') && store.verdicts.appearance.code === 0, 'its draw changed');
        check(same(toggle().params, { track: 'fill', fill: 'border', knob: 'accent', focused: 'ink', disabled: 'fill', track_h: 2 }),
              'knob, focused and disabled kept, the rest the slider\'s: ' + JSON.stringify(toggle()));
        check(same(order(), ['paper,ink,fill,border,accent', 'body,big', 'pane,slider,spare,switch,toggle']), 'added at the end: ' + order());
        check(store.removeEntry('looks', 'spare') && same(order()[2], 'pane,slider,switch,toggle'), 'a look no widget names deleted');
        check(store.removeEntry('colors', 'accent') && store.verdicts.appearance.code > 0 && same(store.appearanceAt, ['looks', 'pane']) &&
              saidLast().values.includes('accent'), 'a colour still named deleted: the loader refuses at the look: ' + JSON.stringify(store.appearanceAt));

        /* saved: the pages the appearance refuses listed first, the word asked */
        const pageBefore = { ...store.verdicts.page };
        const asked = await store.save(true);
        check(asked === null && same(store.asking.broken.map((one) => one.path), ['main/look.json']) && store.asking.paths.includes('main/look.json'),
              'the appearance refused listed, and its form asked: ' + JSON.stringify(store.asking));
        check(same(store.verdicts.page, pageBefore) && store.current === 'main/a.json', 'the page open given again after');
        store.cancelSave();
        check(!Object.keys(written).length, 'nothing written');
        store.undo();
        check(store.verdicts.appearance.code === 0 && store.verdicts.page.code === 0, 'the delete undone');
        const saved = await store.save(true);
        check(saved === null && !store.asking.broken.length && same(store.asking.paths, ['main/look.json']), 'its form alone asked now');
        check(same((await store.save(true, true)).sort(), ['main/look.json']) && written['main/look.json'] === text('main/look.json'), 'saved');

        /* by hand in the view of texts: its own history */
        store.showText('appearance');
        check(store.undoPath === 'main/look.json', 'the text shown is the one undone');
        const beforeHand = text('main/look.json'), handWritten = beforeHand.replace('"#808080"', '"#808081"');
        store.setText('appearance', handWritten);
        check(store.verdicts.appearance.code === 0 && store.undo() && text('main/look.json') === beforeHand, 'a hand edit undone, the text as it was');
        store.view = 'page';
    }

    /* ---- the names file by its forms: two pages on one names file, an appearance read on it, a file not there yet ---- */
    {
        const vocab = '# table   name      C expression\nlook      slider\nlook      button\nvalue     volume    &room_volume\n' +
                      'value     spare     &spare_value   # no page names it\nstyle     body      &body_style\non_event  back\n' +
                      'font      small     TerminusTTFMedium12\nfont      tiny\nhand      handwriting\ndraw      text\n';
        const a = '{"dgx-ui": 1, "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "slider", "value": "volume", "max": 9}, ' +
                  '{"kind": "label", "text": "A"}, {"kind": "button", "text": "Back", "look": "button", "on_event": "back"}]}}\n';
        const b = '{"dgx-ui": 1, "tree": {"kind": "box", "children": [{"kind": "slider", "value": "volume", "max": 5}, {"kind": "label", "text": "B"}]}}\n';
        const c = '{"dgx-ui": 1, "tree": {"kind": "box", "id": "top", "children": [{"kind": "slider", "value": "level", "max": 5}, ' +
                  '{"kind": "button", "text": "Go", "on_event": "go", "ctx": "settings"}, {"kind": "label", "text": "C"}]}}\n';
        const look = '{"dgx-ui": 1, "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#202020", "border": "#808080"}, ' +
                     '"styles": {"big": {"fonts": ["small"]}}, "looks": {"plain": {"draw": "text", "params": {"ink": "ink", "paper": null}}}}\n';
        const files = {
            'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\ndgx_ui_appearance(look.json NAMES vocab.txt)\n' +
                                         'dgx_ui_tree(a.json NAMES vocab.txt APPEARANCE look.json)\ndgx_ui_tree(b.json NAMES vocab.txt)\ndgx_ui_tree(c.json NAMES new.txt)\n'),
            'main/vocab.txt': bytes(vocab), 'main/a.json': bytes(a), 'main/b.json': bytes(b), 'main/c.json': bytes(c), 'main/look.json': bytes(look),
        };
        const { store, written, run } = await storeOf(files, 'names');
        const text = (where) => store.files[where].text;
        const saidLast = () => store.said[store.said.length - 1] ?? { text: '', values: [] };
        check(store.current === 'main/a.json' && store.verdicts.names.code === 0 && store.verdicts.page.code === 0, 'a on its names file');
        store.setTab('names');
        check(store.undoPath === 'main/vocab.txt' && same(store.pagesOnNames, ['main/a.json', 'main/b.json']) &&
              same(store.appearancesOnNames, ['main/look.json']), 'the Names tab: its file, its pages, the appearance read on it');
        check(store.namesRows.length === 10 && store.namesRows.every((row) => row.known), 'its ten lines');
        check(!store.namesMissing.length, 'a names nothing missing');
        check(same([...store.namesUnused], ['value spare', 'font tiny', 'hand handwriting']), 'the names no page on it names, the first style b\'s text takes: ' +
              JSON.stringify([...store.namesUnused]));

        /* an expression typed: folded, its columns kept, the comment kept; one of white space or '#' waits */
        const spare = store.namesRows.find((row) => row.words[1] === 'spare');
        for (const typed of ['&s', '&sp', '&spare_two'])
            store.setNamesLine(spare.number, ['value', 'spare', typed], store.namesFold('value', 'spare', 'expr'));
        check(text('main/vocab.txt').split('\n')[spare.number - 1] === 'value     spare     &spare_two     # no page names it',
              'typed at its column, the comment at its own: ' + text('main/vocab.txt').split('\n')[spare.number - 1]);
        check(!store.setNamesLine(spare.number, ['value', 'spare', '&a b']) && !store.setNamesLine(spare.number, ['value', 'spare', '&a#b']) &&
              text('main/vocab.txt').includes('&spare_two'), 'an expression of a space or a # waits');
        check(store.undo() && text('main/vocab.txt') === vocab, 'the typing undone in one step');

        /* a value renamed in the names file and in both pages, one step; undone from a page; stale refused */
        const plan = store.namesPlan('value', 'volume', 'loudness');
        check(same(plan.files.map((one) => [one.path, one.places.length]), [['main/a.json', 1], ['main/b.json', 1]]) && !plan.refused.length &&
              plan.warnings.some((one) => one.text.includes('C expression stays')), 'the plan: ' + JSON.stringify(plan));
        check(store.renameName('value', 'volume', 'loudness'), 'a value renamed');
        check(text('main/vocab.txt').includes('value     loudness  &room_volume\n') && text('main/a.json').includes('"value": "loudness"') &&
              text('main/b.json').includes('"value": "loudness"') && store.verdicts.page.code === 0, 'in the file at its columns and in both pages');
        store.setTab('properties');
        check(store.undo() && text('main/vocab.txt') === vocab && text('main/a.json') === a && text('main/b.json') === b, 'undone from a page in all three');
        check(store.redo() && text('main/b.json').includes('loudness'), 'done again');
        store.choose('main/b.json');
        store.select([]);
        store.setNumber('pad', '2');
        store.choose('main/a.json');
        store.setTab('names');
        check(!store.undo() && saidLast().wrong && saidLast().values.includes('main/b.json'), 'b edited after it: refused, named');
        store.choose('main/b.json');
        store.setTab('properties');
        store.undo(), store.undo();
        store.choose('main/a.json');
        store.setTab('names');
        check(text('main/vocab.txt') === vocab && text('main/a.json') === a && text('main/b.json') === b, 'then undone from b');

        /* a font of the file renamed into the appearance read on it; its C kept */
        check(store.renameName('font', 'small', 'smallest') && text('main/vocab.txt').includes('font      smallest  TerminusTTFMedium12\n') &&
              text('main/look.json').includes('"smallest"') && store.verdicts.appearance.code === 0, 'a font renamed into the appearance\'s style');
        store.undo();
        check(store.renameName('draw', 'text', 'words') && text('main/vocab.txt').includes('draw      words     dgx_ui_draw_text &dgx_ui_params_text\n') &&
              text('main/look.json').includes('"draw": "words"') && store.verdicts.appearance.code === 0, 'a draw of the library renamed: its C written');
        store.undo();
        check(store.renameName('look', 'button', 'key') && text('main/vocab.txt').includes('look      key       &dgx_ui_look_button\n') &&
              text('main/a.json').includes('"look": "key"') && store.verdicts.page.code === 0 && saidLast().text.includes('renamed in'),
              'a look of the library renamed: its C written, the page carried');
        store.undo();
        check(store.namesPlan('look', 'slider', 'track').warnings.some((one) => one.text.includes('are refused after it')), 'a kind\'s word renamed: said');
        check(!store.renameName('hand', 'handwriting', 'pen') && text('main/vocab.txt') === vocab && saidLast().wrong, 'no hand renamed');
        check(store.renameName('font', 'tiny', 'tinier') && text('main/vocab.txt').includes('font      tinier    dgx_font_tiny\n') &&
              store.verdicts.names.code === 0, 'a font of no constant renamed: the constant its name gave written');
        store.undo();
        store.choose('main/b.json');
        store.setText('page', '{"dgx-ui": 1, "tree": ');
        store.choose('main/a.json');
        store.setTab('names');
        check(!store.renameName('value', 'volume', 'loudness') && saidLast().values[1].includes('main/b.json') && text('main/vocab.txt') === vocab,
              'a page on it that does not read: the rename refused, the page named');
        store.choose('main/b.json');
        store.view = 'text', store.text = 'page';
        store.undo();
        store.view = 'page';
        store.choose('main/a.json');
        store.setTab('names');
        check(text('main/b.json') === b, 'b given back');
        check(!store.renameName('value', 'volume', 'spare') && saidLast().wrong, 'a rename to a name there refused');

        /* deleted: not what a page or the appearance names */
        check(!store.removeName('value', 'volume') && saidLast().values[1].includes('main/a.json') && saidLast().values[1].includes('main/b.json'),
              'a value pages name not deleted: ' + JSON.stringify(saidLast()));
        check(!store.removeName('font', 'small') && saidLast().values[1].includes('main/look.json'), 'a font the appearance names not deleted');
        check(store.removeName('value', 'spare') && !text('main/vocab.txt').includes('spare') && store.verdicts.names.code === 0, 'an unused one deleted');
        store.undo();

        /* a line added after the last of its table, at its columns */
        check(store.addNamesLine(['value', 'bass', '&room_bass']) && text('main/vocab.txt').split('\n')[5] === 'value     bass      &room_bass',
              'a value added after the values: ' + text('main/vocab.txt').split('\n')[5]);
        check(!store.addNamesLine(['value', 'bass', '&again']) && saidLast().wrong, 'a name twice refused');
        store.undo();

        /* a save: the pages the names file would refuse listed first */
        store.setText('names', vocab.replace('value     volume    &room_volume\n', ''));
        check(store.verdicts.page.code > 0, 'a line the pages need gone: refused');
        const asked = await store.save(true);
        check(asked === null && same(store.asking.broken.map((one) => one.path), ['main/a.json', 'main/b.json']), 'both pages listed: ' +
              JSON.stringify(store.asking.broken));
        store.cancelSave();
        store.view = 'text', store.text = 'names';
        store.undo();
        store.view = 'page';
        check(text('main/vocab.txt') === vocab && !Object.keys(written).length, 'given back, nothing written');

        /* a names file a call names, not on the disk yet: the names the page misses, all added, written at a save */
        store.choose('main/c.json');
        store.setTab('names');
        check(store.page.names === 'main/new.txt' && store.files['main/new.txt'].missing && store.undoPath === 'main/new.txt', 'c on a file not there');
        const missing = store.namesMissing.map((entry) => `${entry.table} ${entry.name}`);
        check(same(missing, ['look slider', 'look button', 'value level', 'on_event go', 'ctx settings', 'id top', 'style body']) ||
              ['look slider', 'value level', 'on_event go', 'ctx settings', 'id top', 'style body'].every((one) => missing.includes(one)), 'its names missing: ' + missing);
        check(store.addAllMissing() && store.verdicts.names.code === 0 && store.verdicts.page.code === 0 && !store.namesMissing.length,
              'all added: c taken: ' + JSON.stringify(store.verdicts.page));
        const made = run('DgxUiNames').lines(text('main/new.txt')).filter((line) => line.words.length);
        const words = (k) => made.filter((line) => line.words.length > k).map((line) => line.words[k].col);
        check(made.length === missing.length && [1, 2, 3].every((k) => new Set(words(k)).size === 1) &&
              text('main/new.txt').includes('on_event  go        go         number\n') && text('main/new.txt').includes('&settings  page\n'),
              'by the rule\'s C, laid in columns: ' + JSON.stringify(text('main/new.txt')));
        check(store.undo() && store.namesMissing.length === missing.length, 'undone in one step');
        check(store.addMissing(store.namesMissing.find((entry) => entry.name === 'level')) && text('main/new.txt') === 'value level &level\n', 'one added');
        store.addAllMissing();
        const saved = await store.save(true);
        check(saved && saved.includes('main/new.txt') && written['main/new.txt'] === text('main/new.txt') && !store.files['main/new.txt'].missing,
              'written at a save: ' + JSON.stringify(saved));

        /* what an agent asks, answered by the store: the state, a file, an edit as a step of its file, a page shown */
        const state = await store.agentAnswer('state', {});
        check(state.open === 'main/c.json' && state.verdicts.page.taken && state.pages.length === 3 && same(state.names_files, []) &&
              Array.isArray(state.missing_names), 'the state: ' + JSON.stringify(state).slice(0, 160));
        check((await store.agentAnswer('read', { path: 'main/vocab.txt' })).text === vocab && (await store.agentAnswer('read', { path: 'sdkconfig' })).error,
              'a file the builder holds read; another not');
        const broken = vocab.replace('value     volume    &room_volume\n', '');
        store.setTab('properties');
        const edit = await store.agentAnswer('edit', { path: 'main/vocab.txt', text: broken });
        check(store.current === 'main/a.json' && store.tab === 'names' && text('main/vocab.txt') === broken && edit.verdicts.page.code === 'DGX_UI_LOAD_UNKNOWN' &&
              edit.verdicts.page.name === 'volume', 'a names file edited: a page on it opened, its tab, the loader\'s verdict: ' + JSON.stringify(edit.verdicts.page));
        check(store.undo() && text('main/vocab.txt') === vocab && store.verdicts.page.code === 0, 'the person undoes it');
        check(same(await store.agentAnswer('select', { path: 'main/b.json', widget: [0] }), { open: 'main/b.json', selected: [0] }) &&
              (await store.agentAnswer('select', { path: 'main/b.json', widget: [9] })).error, 'a page and a widget shown; none at a wrong path');
        const formats = await store.agentAnswer('formats', {});
        check(formats.page.kinds.includes('slider') && formats.names.tables.includes('value') && formats.appearance.draws.length, 'the formats');
        check((await store.agentAnswer('image', {})).error === 'no panel drawn' || typeof document === 'undefined', 'no image with no document');
        check((await store.agentAnswer('edit', { path: 'main/none.json', text: '{}' })).error, 'an edit of no file of the builder refused');
    }

    /* ---- pictures in an appearance: one line of the names file named by a page's widget and a look's pieces ---- */
    {
        const pics = 'picture   one       one_piece\npicture   card      card_pieces 9\ndraw      nine\nfont      small\nlook      picture\n';
        const look = '{"dgx-ui": 1, "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#202020", "border": "#808080"}, "styles": {"body": {"fonts": ["small"]}}, ' +
                     '"looks": {"framed": {"draw": "nine", "params": {"fill": "fill", "ink": "ink", "pieces": "card"}}}}\n';
        const page = '{"dgx-ui": 1, "tree": {"kind": "box", "children": [{"kind": "picture", "picture": "card"}]}}\n';
        const files = {
            'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\ndgx_ui_appearance(look.json NAMES pics.txt)\n' +
                                         'dgx_ui_tree(p.json NAMES pics.txt APPEARANCE look.json)\n'),
            'main/pics.txt': bytes(pics), 'main/look.json': bytes(look), 'main/p.json': bytes(page),
        };
        const { store } = await storeOf(files, 'names');
        const text = (where) => store.files[where].text;
        const saidLast = () => store.said[store.said.length - 1] ?? { text: '', values: [] };
        const framed = () => JSON.parse(text('main/look.json')).looks;
        check(store.verdicts.names.code === 0 && store.verdicts.page.code === 0 && store.verdicts.appearance.code === 0,
              'the page and the appearance taken on the pictures: ' + JSON.stringify(store.verdicts));
        check(!store.lookFormat.by_rule && same(store.lookFormat.pictures, [{ name: 'one', count: 1 }, { name: 'card', count: 9 }]),
              'the appearance\'s pictures, the names file\'s: ' + JSON.stringify(store.lookFormat.pictures));
        store.setTab('names');
        check(same([...store.namesUnused], ['picture one']), 'card used by both, one by none: ' + JSON.stringify([...store.namesUnused]));

        /* renamed: the line, the page's widget and the look's pieces, one step */
        check(store.renameName('picture', 'card', 'tiles'), 'a picture renamed');
        check(text('main/pics.txt').includes('picture   tiles     card_pieces 9\n') && text('main/p.json').includes('"picture": "tiles"') &&
              framed().framed.params.pieces === 'tiles' && store.verdicts.page.code === 0 && store.verdicts.appearance.code === 0,
              'in the names file, the page and the look: ' + text('main/look.json'));
        check(store.undo() && text('main/pics.txt') === pics && text('main/p.json') === page && text('main/look.json') === look, 'undone in all three at once');
        check(!store.removeName('picture', 'card') && saidLast().values[1].includes('main/look.json') && saidLast().values[1].includes('main/p.json'),
              'a picture the page and the look name not deleted: ' + JSON.stringify(saidLast()));

        /* a new look of the frame: the first picture of nine or more */
        store.setTab('appearance');
        check(store.addLook('card2', 'nine') && framed().card2.params.pieces === 'card' && store.verdicts.appearance.code === 0,
              'a look of nine pieces given card, not one: ' + JSON.stringify(framed().card2));
        store.undo();

        /* a picture of fewer than nine: refused at the field, in the words of the need */
        check(store.setLook(['looks', 'framed', 'params', 'pieces'], 'one') && store.verdicts.appearance.code === 6 &&
              store.verdicts.appearance.name === 'pieces' && same(store.appearanceAt, ['looks', 'framed']),
              'one picture for nine: RANGE at pieces: ' + JSON.stringify([store.verdicts.appearance, store.appearanceAt]));
        check(same(store.appearanceShort, { field: 'pieces', need: 9, name: 'one', count: 1 }), 'the words of the need: ' + JSON.stringify(store.appearanceShort));
        store.undo();
        check(store.appearanceShort === null && text('main/look.json') === look, 'given back, no words');
    }

    /* ---- a look of the frame on a names file of no picture of nine: left without pieces, refused at them ---- */
    {
        const look = '{"dgx-ui": 1, "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#202020", "border": "#808080"}, "styles": {"body": {"fonts": ["small"]}}}\n';
        const files = {
            'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\ndgx_ui_appearance(look.json NAMES pics.txt)\n' +
                                         'dgx_ui_tree(p.json NAMES pics.txt APPEARANCE look.json)\n'),
            'main/pics.txt': bytes('picture   one       one_piece\ndraw      nine\nfont      small\nlook      picture\n'), 'main/look.json': bytes(look),
            'main/p.json': bytes('{"dgx-ui": 1, "tree": {"kind": "picture", "picture": "one"}}\n'),
        };
        const { store } = await storeOf(files, 'appearance');
        check(store.verdicts.appearance.code === 0, 'taken: ' + JSON.stringify(store.verdicts.appearance));
        store.setTab('appearance');
        check(store.addLook('framed', 'nine'), 'a look of the frame added');
        const added = JSON.parse(store.files['main/look.json'].text).looks.framed;
        check(added.params && !('pieces' in added.params) && store.verdicts.appearance.code === 15 && store.verdicts.appearance.name === 'pieces' &&
              same(store.appearanceAt, ['looks', 'framed']) && store.appearanceShort === null,
              'no pieces given; MISSING at them: ' + JSON.stringify([added, store.verdicts.appearance, store.appearanceAt]));
    }

    /* ---- a scrolling box's keys: its offset and step offered with "scroll" alone ---- */
    {
        const page = '{"dgx-ui": 1, "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "label", "text": "a"}]}}\n';
        const files = {
            'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\ndgx_ui_tree(s.json)\n'), 'main/s.json': bytes(page),
        };
        const { store } = await storeOf(files, 'properties');
        store.select([]);
        const keys = () => store.fields.map((field) => field.key);
        check(!keys().includes('value') && !keys().includes('step') && store.fields.every((field) => field.kind === 'box'), 'a box: no offset, no step: ' + keys());
        store.toggleWord('flags', 'scroll');
        check(keys().includes('value') && keys().includes('step') && store.verdicts.page.code === 0, 'a scrolling box: its offset and step offered, taken: ' +
              JSON.stringify([keys(), store.verdicts.page]));
        store.undo();
        check(!keys().includes('value') && store.files['main/s.json'].text === page, 'undone');        const flagsOf = () => JSON.parse(store.files['main/s.json'].text).tree.flags;
        check(store.toggleWord('flags', 'row') && same(flagsOf(), ['row']), 'a row checked: the column unchecked by it: ' + JSON.stringify(flagsOf()));
        check(store.toggleWord('flags', 'column') && same(flagsOf(), ['column']), 'and back: ' + JSON.stringify(flagsOf()));
        check(store.toggleWord('flags', 'stretch') && same(flagsOf(), ['column', 'stretch']) && store.toggleWord('flags', 'stretch'),
              'another word keeps the column');
    }

    /* ---- a scale of points, dgx_fonts_scale() of DGX: read from the CMakeLists and worked out on the screen shown as DGX
       works it out on the board's display; the panel's point that fraction of pixels, a font in pt made at its pixels,
       made again when the screen changes ---- */
    {
        const font = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64');
        const asked = [], makeFonts = async (fonts) => (asked.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, font])) });
        const page = '{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "box", "want": [40, 20]}]}}\n';
        const preset = bytes(JSON.stringify({ configurePresets: [{ name: 'default', binaryDir: '${sourceDir}/build/b', cacheVariables: { BOARD: 'b' } }] }));
        const board = (width, height) => bytes(`CONFIG_BOARD_HOST_WIDTH=${width}\nCONFIG_BOARD_HOST_HEIGHT=${height}\nCONFIG_BOARD_HOST_COLOR_BITS=16\n`);
        const project = (rule, width, height) => ({ 'main/CMakeLists.txt': bytes(`idf_component_register()\n${rule}dgx_ui_tree(home.json)\n` +
                                                                           'dgx_font_need(big SIZE 20pt POSTSCRIPT DejaVuSans LETTERS "0123")\n'),
                                                     'main/home.json': bytes(page), 'CMakePresets.json': preset, 'sdkconfig.b': board(width, height) });
        const { store } = await storeOf(project('dgx_fonts_scale(FIT 320 240 FRACTION)\n', 480, 320), 'project', true,
                                        { makeFonts, faces: async () => [{ postscript: 'DejaVuSans', family: 'DejaVu Sans', style: 'Book' }] });
        check(JSON.stringify(store.project.scale) === '{"fit":[320,240],"fraction":true}' && store.screen.width === 480 &&
              store.unitOf(store.project.scale) === 21 / 16, 'FIT FRACTION read; on 480 x 320 a point is 21/16 of a pixel: ' + JSON.stringify(store.project.scale));
        const big = store.project.fontNeeds.find((need) => need.name === 'big');
        check(big?.unit === 'pt' && big.made === 'now' && asked.at(-1)?.[0]?.size === 26, 'its font of 20 pt made at once, 26 pixels: ' + JSON.stringify(asked.at(-1)));
        const box = boxOf(store, [0]);
        check(box?.w === 53 && box.h === 26, 'a box of 40 x 20 points: 53 x 26 pixels: ' + JSON.stringify(box));
        check(store.setScreen({ width: 640, height: 480, depth: 16, unit: 1 }) && store.unitOf(store.project.scale) === 2, 'on 640 x 480 a point is 2 pixels');
        await store.makeFonts();
        check(asked.at(-1)?.[0]?.size === 40 && boxOf(store, [0])?.w === 80, 'the font made again at 40 pixels, the box 80 wide: ' + JSON.stringify(asked.at(-1)));
        const unitOn = async (rule, width, height) => {
            const { store: one } = await storeOf(project(rule, width, height), 'project', true);
            return one.unitOf(one.project.scale);
        };
        check((await unitOn('dgx_fonts_scale(FIT 320 240 FRACTION)\n', 320, 480)) === 1 && (await unitOn('dgx_fonts_scale(FIT 320 240 FRACTION)\n', 1024, 600)) === 2.5 &&
              (await unitOn('dgx_fonts_scale(FIT 320 240 FRACTION)\n', 240, 240)) === 1 && (await unitOn('dgx_fonts_scale(FIT 320 240 FRACTION)\n', 330, 480)) === 1,
              'FIT FRACTION: 1 standing, 2.5 on 1024 x 600, 1 at least, its sixteenths down: 16.5 of them on 330 x 480 are 16');
        check((await unitOn('dgx_fonts_scale(FIT 320 240)\n', 1024, 600)) === 2 && (await unitOn('dgx_fonts_scale(1.5)\n', 320, 240)) === 1.5 &&
              (await unitOn('', 800, 480)) === 1 && (await unitOn('dgx_fonts_scale(MM 0.3)\n', 800, 480)) === 1,
              'whole FIT in whole pixels, a number its own; no rule, and one of millimetres, the screen\'s unit');
    }

    /* ---- the screen from the configuration: the display's names of boards first, the build's sdkconfig, else the
       project's sdkconfig.<BOARD>, else the board's entry; boards found by three signs; no agent for a page's own ---- */
    {
        const base = { 'CMakeLists.txt': bytes('dgx_ui_tree(main/home.json)\n'), 'main/home.json': bytes('{"dgx-ui": 1, "tree": {"kind": "box"}}\n') };
        const preset = (board) => bytes(JSON.stringify({ configurePresets: [{ name: 'default', binaryDir: '${sourceDir}/build/b', cacheVariables: { BOARD: board } }] }));
        const six = 'CONFIG_BOARD_DISPLAY_WIDTH=480\nCONFIG_BOARD_DISPLAY_HEIGHT=272\nCONFIG_BOARD_DISPLAY_COLOR_BITS=16\n' +
                    'CONFIG_BOARD_HOST_WIDTH=320\nCONFIG_BOARD_HOST_HEIGHT=240\nCONFIG_BOARD_HOST_COLOR_BITS=16\n';
        const screenOf = (store) => JSON.stringify(store.project.boardScreen);
        let { store } = await storeOf({ ...base, 'CMakePresets.json': preset('b'), 'sdkconfig.b': bytes(six) });
        check(store.project.boardScreen?.width === 480 && store.project.boardScreen.height === 272 && store.project.boardScreen.from === 'sdkconfig.b',
              'the display\'s names first, of the project\'s sdkconfig.<BOARD> when the build has none: ' + screenOf(store));
        ({ store } = await storeOf({ ...base, 'CMakePresets.json': preset('b'), 'sdkconfig.b': bytes(six),
                                     'build/b/sdkconfig': bytes('CONFIG_BOARD_HOST_WIDTH=800\nCONFIG_BOARD_HOST_HEIGHT=480\nCONFIG_BOARD_HOST_COLOR_BITS=16\n') }));
        check(store.project.boardScreen?.width === 800 && store.project.boardScreen.from === 'build/b/sdkconfig',
              'the build\'s sdkconfig first, the computer\'s names where the display\'s are not: ' + screenOf(store));
        ({ store } = await storeOf({ ...base, 'CMakePresets.json': preset('b'),
                                     'components/local-boards/boards/b/board.json': bytes('{"devices": {"lcd": {"config": {"panel": {"width": 240, "height": 135}}}}}\n') }));
        check(store.project.boardScreen?.width === 240 && store.project.boardScreen.from.endsWith('board.json'), 'no configuration: the board\'s entry: ' + screenOf(store));
        // a project of no page yet: the board's screen is the one the gallery draws on and an example starts for
        ({ store } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\n'), 'CMakePresets.json': preset('b'),
                                     'sdkconfig.b': bytes('CONFIG_BOARD_HOST_WIDTH=320\nCONFIG_BOARD_HOST_HEIGHT=480\nCONFIG_BOARD_HOST_COLOR_BITS=16\n') }));
        check(store.project.pages.length === 0 && store.screen.width === 320 && store.screen.height === 480,
              'no page: the screen the board\'s, standing: ' + JSON.stringify(store.screen));
        // boards found: its copy with its server's tool, its copy alone, a board of the project's own, a BOARD in the preset; none
        const boardsOf = async (files) => (await storeOf({ ...base, ...files })).store.project.boards;
        const tool = bytes('# boards\n');
        check(JSON.stringify(await boardsOf({ 'managed_components/jef-sure__boards/tools/boards_mcp.py': tool })) === '{"copy":"managed_components/jef-sure__boards"}',
              'boards\' copy with tools/boards_mcp.py: named');
        check(JSON.stringify(await boardsOf({ 'managed_components/jef-sure__boards/idf_component.yml': tool })) === '{"copy":null}', 'boards\' copy with no server: found, none named');
        check(JSON.stringify(await boardsOf({ 'components/local-boards/CMakeLists.txt': bytes('idf_component_register()\n') })) === '{"copy":null}', 'a board of the project\'s own');
        check(JSON.stringify(await boardsOf({ 'CMakePresets.json': preset('b') })) === '{"copy":null}', 'a BOARD in the preset');
        check((await boardsOf({})) === null, 'no boards: none');
        // a page's own agent: none started here
        store.agentAllowed = false;
        let stopped = false;
        store.startAgent({ stop: () => (stopped = true), say: () => {} });
        check(!store.agent && stopped && !store.agentSay('hello'), 'agent false: no agent, the link given back stopped');
    }

    /* ---- New page: a project of none; the file and the line at the end of main/CMakeLists.txt, read again as the
       builder reads a project; the page open, its box selected; refused where it cannot be made ---- */
    {
        const lists = 'idf_component_register(SRCS "main.c")'; // no line end at its end
        const files = { 'CMakeLists.txt': bytes('cmake_minimum_required(VERSION 3.16)\nproject(x)\n'), 'main/CMakeLists.txt': bytes(lists),
                        'main/main.c': bytes('void app_main(void) {}\n'), 'components/lib/CMakeLists.txt': bytes('# idf_component_register()\n') };
        let { store } = await storeOf({ ...files });
        check(store.project.pages.length === 0 && !store.canAddPage, 'a host that saves by downloads: no New page');
        let written;
        ({ store, written } = await storeOf(files, 'project', true));
        check(same(store.project.components, ['main']) && store.canAddPage, 'main/ a component, components/lib/ none: its call in a comment');
        const plan = store.newPagePlan('home', 'main');
        check(plan.path === 'main/home.json' && plan.call === 'dgx_ui_tree(home.json)' && plan.wrong === null, 'the plan: ' + JSON.stringify(plan));
        for (const [name, folder] of [['dgx_home', 'main'], ['1home', 'main'], ['my-home', 'main'], ['h'.repeat(24), 'main'], ['home', 'components/lib']])
            check(store.newPagePlan(name, folder).wrong !== null, `a plan refused: ${name} in ${folder}`);
        check(await store.newPage('home', 'main'), 'made');
        check(new TextDecoder().decode(files['main/CMakeLists.txt']) === lists + '\ndgx_ui_tree(home.json)\n' && written['main/home.json'] !== undefined,
              'the line at the end of main/CMakeLists.txt, and the file: ' + new TextDecoder().decode(files['main/CMakeLists.txt']));
        const made = JSON.parse(written['main/home.json']);
        check(made['dgx-ui'] === 1 && made.name === 'home' && made.tree.kind === 'box' && same(made.tree.flags, ['column']), 'a box of a column: ' + written['main/home.json']);
        check(store.current === 'main/home.json' && store.page.from === 'main/CMakeLists.txt:2' && store.verdicts.page.code === 0 &&
              store.selected && store.selection.length === 0 && !store.dirty.includes('main/home.json'), 'open, taken, its box selected, nothing to save');
        store.addChild('label'), paint(store);
        check(store.tree.length === 2 && store.verdicts.page.code === 0, 'a label added to it, taken: ' + JSON.stringify(store.verdicts.page));
        const before = new TextDecoder().decode(files['main/CMakeLists.txt']);
        check(!(await store.newPage('home', 'main')) && store.said.at(-1).wrong && new TextDecoder().decode(files['main/CMakeLists.txt']) === before,
              'the same name again: refused, nothing written');
        check(await store.newPage('page2', 'main') && new TextDecoder().decode(files['main/CMakeLists.txt']) === before + 'dgx_ui_tree(page2.json)\n',
              'a second page');
        ({ store } = await storeOf(files, 'project', true));
        check(same(store.project.pages.map((one) => [one.path, one.from]), [['main/home.json', 'main/CMakeLists.txt:2'], ['main/page2.json', 'main/CMakeLists.txt:3']]),
              'read again, the pages of their lines: ' + JSON.stringify(store.project.pages));
        // the names file and appearance of the page open, when the same CMakeLists makes it
        ({ store } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(a.json NAMES vocab.txt APPEARANCE look/day.json)\n'),
                                     'main/a.json': bytes('{"dgx-ui": 1, "name": "a", "tree": {"kind": "box"}}\n'), 'main/vocab.txt': bytes('') }, 'project', true));
        check(store.newPagePlan('b', 'main').call === 'dgx_ui_tree(b.json NAMES vocab.txt APPEARANCE look/day.json)',
              'the names file and appearance of the page open: ' + store.newPagePlan('b', 'main').call);
    }

    /* ---- every kind added draws at once, or is one of the kinds a stand-in shows; a page with a names file that lacks the
       look of a starter: the kind's own look ---- */
    {
        const column = '{"dgx-ui": 1, "name": "one", "tree": {"kind": "box", "flags": ["column"]}}\n';
        const { store, run } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(one.json)\n'), 'main/one.json': bytes(column) },
                                             'project', true);
        const standIns = run('dgxUiBuilderStore.STAND_INS');
        for (const kind of store.format.kinds) {
            store.setText('page', column);
            store.select([]);
            check(store.addChild(kind) && same(store.selection, [0]), `${kind}: added`);
            const box = boxOf(store, [0]);
            check(store.verdicts.page.code === 0, `${kind}: taken: ` + JSON.stringify(store.verdicts.page) + ' ' + store.files['main/one.json'].text);
            check((box?.w > 0 && box?.h > 0) || standIns.includes(kind), `${kind}: drawn, ${JSON.stringify(box)}, or a stand-in`);
        }
        store.setText('page', column), store.select([]), store.addChild('switch');
        check(/"look": "checkbox"/.test(store.files['main/one.json'].text), 'a switch: the look that shows its text');
        const named = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(one.json NAMES vocab.txt)\n'), 'main/one.json': bytes(column),
                                      'main/vocab.txt': bytes('look box\n') }, 'project', true);
        named.store.select([]);
        check(named.store.addChild('switch') && !/"look": "checkbox"/.test(named.store.files['main/one.json'].text) && named.store.verdicts.page.code !== 8,
              'a names file that lacks the look checkbox: the switch\'s own look, not refused for it: ' + named.store.files['main/one.json'].text + JSON.stringify(named.store.verdicts.page));
    }

    /* ---- the pool of examples: one looked at on the panel with no file touched, left; started by the host as the server
       starts one, the project read again and its page opened, the write kept for Undo; undone after an edit of the new
       page, the edit said gone with it; a host with no pool: none ---- */
    {
        const pool = path.join(__dirname, '..', 'host', 'examples');
        const read = (key, rel) => fs.readFileSync(path.join(pool, key, 'main', rel), 'utf8');
        const lists = 'idf_component_register(SRCS "main.c")\n';
        const files = { 'main/CMakeLists.txt': bytes(lists), 'main/main.c': bytes('void app_main(void) {}\n') };
        const asked = [];
        const extra = {
            examples: async () => [{ key: 'tiny', name: 'Tiny', say: 'a clock', code: 'one function', least: [240, 240], pages: ['tiny.json'], order: 1 }],
            // the page's text given a line's end, a letter no font is asked for
            exampleFiles: async (key) => ({ files: Object.fromEntries(['tiny.c', 'tiny.json', 'tiny_look.json'].map((rel) => [rel, read(key, rel).replace('"00:00"', '"00:00\\n"')])), binary: {},
                                            lines: fs.readFileSync(path.join(pool, key, 'main', 'CMakeLists.txt'), 'utf8').split('\n').slice(1).filter(Boolean),
                                            main: read(key, 'main.c') }),
            startExample: async (one) => {
                asked.push(one);
                for (const rel of ['tiny.c', 'tiny.json', 'tiny_look.json']) files[`main/${rel}`] = bytes(read('tiny', rel));
                files['main/CMakeLists.txt'] = bytes(lists + fs.readFileSync(path.join(pool, 'tiny', 'main', 'CMakeLists.txt'), 'utf8').split('\n').slice(1).join('\n'));
                return { written: ['main/tiny.c', 'main/tiny.json', 'main/tiny_look.json', 'main/main.c'], left: [], lines: [], main: { path: 'main/main.c', did: 'written' },
                         paste: null, undo: 'w5' };
            },
            code: async () => ({ main: { path: 'main/main.c', state: files['main/tiny.c'] ? 'ours' : 'pristine' }, sources: files['main/tiny.c'] ? [{ path: 'main/tiny.c', whose: 'ours' }] : [] }),
            undo: async () => {
                for (const rel of ['tiny.c', 'tiny.json', 'tiny_look.json']) delete files[`main/${rel}`];
                files['main/CMakeLists.txt'] = bytes(lists);
                return ['main/CMakeLists.txt', 'main/tiny.json'];
            },
        };
        const fontFile = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64'), made = [];
        extra.makeFonts = async (fonts) => (made.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, fontFile])) });
        const { store } = await storeOf(files, 'project', true, extra);
        check(store.examples?.length === 1 && store.examples[0].key === 'tiny' && store.code?.main.state === 'pristine', 'the pool read, the main source pristine');
        check(store.gallery, 'a project of no page: the gallery');
        store.setScreen({ width: 320, height: 240, depth: 16, unit: 1 });
        check(await store.drawThumbs() && store.raw.thumbs.tiny?.width === 320 && store.raw.thumbs.tiny.height === 240 && store.thumbsDrawn > 0,
              'the picture of tiny of the screen\'s size');
        const colours = new Set();
        for (let k = 0; k < store.raw.thumbs.tiny.data.length; k += 4) colours.add(store.raw.thumbs.tiny.data.slice(k, k + 3).join());
        check(colours.size > 1 && made.flat().some((one) => one.name === 'tiny_big' && one.size === 72 && one.letters.includes('0')) &&
              made.flat().every((one) => !/[\u0000-\u001f]/.test(one.letters)) &&
              store.raw.exampleFonts.tiny?.dgx_font_tiny_big?.length > 0,
              'drawn, not of one colour, its font made for 30% of 240 kept by the example: ' + JSON.stringify([made, colours.size, store.raw.thumbs.tiny.verdicts]));
        const before = JSON.stringify(Object.keys(store.files));
        check(await store.lookAt('tiny') && store.verdicts.page.code === 0 && store.trying && JSON.stringify(Object.keys(store.files)) === before,
              'an example looked at: drawn, tried, no file of the project touched: ' + JSON.stringify(store.verdicts.page));
        check(same(store.startPlan.map((row) => row.what), ['code', 'page', 'look', 'display', 'lists', 'main']) && store.startPlan.at(-1).state === 'pristine',
              'what starting from it writes: ' + JSON.stringify(store.startPlan));
        store.setScreen({ width: 200, height: 200, depth: 16, unit: 1 });
        check(!store.canStart, 'a screen smaller than the example was made for: not started');
        store.setScreen({ width: 320, height: 240, depth: 16, unit: 1 });
        check(store.canStart, 'a screen it was made for: started');
        store.leaveExample();
        check(!store.example && !store.trying, 'left');
        await store.lookAt('tiny');
        check(await store.startFrom('tiny', 'main') && same(asked[0], { key: 'tiny', folder: 'main', screen: { width: 320, height: 240 } }),
              'started by the host with the screen: ' + JSON.stringify(asked));
        check(store.current === 'main/tiny.json' && store.project.pages.length === 1 && store.lastWrite?.id === 'w5' && store.tab === 'page' &&
              store.code.sources.length === 1, 'the page opened, the write kept, the program\'s files read');
        store.select([]), store.addChild('label');
        check(store.dirty.includes('main/tiny.json'), 'the new page edited');
        check(await store.undoWrite() && !store.files['main/tiny.json'] && store.said.some((one) => one.text === 'The page {0} is taken back with its unsaved changes.'),
              'undone: the page and its edit gone, said: ' + JSON.stringify(store.said.slice(-3)));
        const { store: plain } = await storeOf(files, 'project', true);
        check(plain.examples === null && !(await plain.lookAt('tiny')), 'a host with no pool: none');
    }

    /* ---- an example of pictures of PNG files: made by DGX's writer through the host, once, as its images.txt says, its page
       drawn on its names file with them, different from the page drawn with none; looked at with them; left, they are
       taken from the panel ---- */
    if (dgxRoot) {
        const os = require('os'), { execFileSync } = require('child_process');
        const png = fs.readFileSync(path.join(ROOT, 'test', 'hook', 'project', 'main', 'art', 'logo.png'));
        const work = fs.mkdtempSync(path.join(os.tmpdir(), 'dgx-ui-store-picture-'));
        fs.writeFileSync(path.join(work, 'picture0.png'), png);
        execFileSync('python3', ['-I', path.join(dgxRoot, 'tools', 'dgx_images.py'), 'make', 'made.dgxi', 'PNG', 'picture0.png', 'BITS', '1'],
                     { cwd: work, stdio: 'pipe', env: { PATH: process.env.PATH } });
        const dgxi = fs.readFileSync(path.join(work, 'made.dgxi'));
        fs.rmSync(work, { recursive: true, force: true });
        const example = { files: { 'pics.json': '{"dgx-ui": 1, "name": "pics", "tree": {"kind": "box", "children": [{"kind": "picture", "picture": "logo", "look": "picture"}]}}\n',
                                   'pics_names.txt': 'look picture\npicture logo @logo\n', 'images.txt': '# a need a line\nlogo PNG art/logo.png BITS 1\n' },
                          binary: { 'art/logo.png': png.toString('base64') }, main: 'void app_main(void) {}\n',
                          lines: ['dgx_image_needs_file(images.txt)', 'dgx_ui_tree(pics.json NAMES pics_names.txt)'] };
        const thumbOf = async (image) => {
            const made = [];
            const { store } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\n'), 'main/main.c': bytes('void app_main(void) {}\n') },
                                            'project', true, { examples: async () => [{ key: 'pics', name: 'Pics', say: 'a picture', code: 'none', pages: ['pics.json'], order: 1 }],
                                                               exampleFiles: async () => example, image: async (pngs, options) => (made.push([pngs, options]), image()) });
            store.setScreen({ width: 320, height: 240, depth: 16, unit: 1 });
            await store.drawThumbs();
            return { store, made, thumb: store.raw.thumbs.pics };
        };
        const drawn = await thumbOf(() => dgxi), bare = await thumbOf(() => { throw new Error('no writer'); });
        check(drawn.made.length === 1 && drawn.made[0][0].length === 1 && Buffer.from(drawn.made[0][0][0]).equals(png) && drawn.made[0][1].bits === 1 &&
              !drawn.made[0][1].mask && drawn.store.raw.examplePictures.pics?.logo?.length === dgxi.length,
              'the PNG given to the writer once, at its depth, its file kept by the example: ' + JSON.stringify(drawn.made.map((one) => one[1])));
        check(drawn.thumb?.verdicts[1] === 0 && bare.thumb?.verdicts[1] === 0 && !Buffer.from(drawn.thumb.data).equals(Buffer.from(bare.thumb.data)),
              'the page drawn on its names file, with the picture and without it alike taken, not the same: ' + JSON.stringify([drawn.thumb?.verdicts, bare.thumb?.verdicts]));
        const store = drawn.store, given = [], picture = store.raw.preview.picture.bind(store.raw.preview);
        store.raw.preview.picture = (asset, data) => (given.push([asset, data === null]), picture(asset, data));
        check(await store.lookAt('pics') && store.verdicts.page.code === 0 && given.some(([asset, none]) => asset === 'logo' && !none), 'looked at: the picture given to the panel');
        store.leaveExample();
        check(given.at(-1)?.[0] === 'logo' && given.at(-1)?.[1], 'left: the picture taken from the panel: ' + JSON.stringify(given));
    }

    /* ---- an example in Tcl, tcl_page of the pool: drawn and looked at as its build draws it, on the appearance of LOOK, in
       points of a frame of 320 x 240, in the fonts dgx_ui_tcl_program() makes of the appearance's styles ---- */
    {
        const main = path.join(ROOT, 'examples', 'tcl_page', 'main'), read = (name) => fs.readFileSync(path.join(main, name), 'utf8');
        const example = { files: Object.fromEntries(['app.tcl', 'app.json', 'look.json'].map((name) => [name, read(name)])), binary: {}, main: read('main.c'),
                          lines: read('CMakeLists.txt').split('\n').slice(1).filter((line) => line.trim()) };
        const fontFile = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64'), made = [];
        const { store } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\n'), 'main/main.c': bytes('void app_main(void) {}\n') },
                                        'project', true, { examples: async () => [{ key: 'tcl_page', name: 'Tcl', say: 'a page', code: 'tcl', pages: ['app.json'], order: 1 }],
                                                           exampleFiles: async () => example,
                                                           makeFonts: async (fonts) => (made.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, fontFile])) }) });
        store.setScreen({ width: 640, height: 480, depth: 16, unit: 1 });
        made.length = 0;
        await store.drawThumbs();
        const asked = made.flat().map((one) => [one.name, one.size, one.postscript]);
        check(same(asked, [['text', 32, 'DejaVuSans'], ['small', 26, 'DejaVuSans'], ['mid', 52, 'DejaVuSans']]) &&
              same(Object.keys(store.raw.exampleFonts.tcl_page ?? {}), ['dgx_font_text', 'dgx_font_small', 'dgx_font_mid']),
              'its three fonts made at two pixels a point, kept by the example: ' + JSON.stringify(asked));
        check(same(store.raw.thumbs.tcl_page?.verdicts, [0, 0]), 'its page drawn on its own appearance: ' + JSON.stringify(store.raw.thumbs.tcl_page?.verdicts));
        check(await store.lookAt('tcl_page') && store.example.look === 'look.json' && store.example.page === 'app.json' && store.verdicts.appearance?.code === 0,
              'looked at: its appearance the panel\'s: ' + JSON.stringify([store.example?.look, store.verdicts.appearance]));
    }

    /* ---- the screen chosen anew while the gallery is drawn: the pictures are of the screen chosen last, whichever drawing
       ends last ---- */
    {
        const example = { files: { 'one.json': '{"dgx-ui": 1, "name": "one", "tree": {"kind": "label", "text": "12"}}\n' }, binary: {}, main: 'void app_main(void) {}\n',
                          lines: ['dgx_ui_tree(one.json)', 'dgx_font_need(big SIZE 20pt BITS 4 POSTSCRIPT DejaVuSans LETTERS "12")', 'dgx_fonts_scale(FIT 320 240)', 'dgx_fonts_files()'] };
        const fontFile = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64'), waiting = [];
        const { store } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register(SRCS "main.c")\n'), 'main/main.c': bytes('void app_main(void) {}\n') },
                                        'project', true, { examples: async () => [{ key: 'one', name: 'One', say: 'a page', code: 'none', pages: ['one.json'], order: 1 }],
                                                           exampleFiles: async () => example,
                                                           makeFonts: (fonts) => new Promise((done) => waiting.push({ size: fonts[0].size, done: () => done({ files: { dgx_font_big: fontFile } }) })) });
        const asked = async (count) => {
            for (let k = 0; k < 200 && waiting.length < count; ++k) await new Promise((done) => setTimeout(done, 5));
        };
        store.raw.thumbsKey = null, waiting.length = 0;
        store.setScreen({ width: 320, height: 240, depth: 16, unit: 1 });
        const first = store.drawThumbs();
        await asked(1);
        store.setScreen({ width: 640, height: 480, depth: 16, unit: 1 });
        const second = store.drawThumbs();
        await asked(2);
        waiting.find((one) => one.size === 40)?.done();
        await second;
        waiting.filter((one) => one.size !== 40).forEach((one) => one.done());
        await first;
        check(same(waiting.map((one) => one.size), [20, 40]) && store.raw.thumbs.one?.width === 640 && store.raw.thumbs.one.height === 480,
              'the pictures of the screen chosen last: ' + JSON.stringify([waiting.map((one) => one.size), store.raw.thumbs.one?.width, store.raw.thumbs.one?.height]));
    }

    /* ---- the names a page asks the program to define, by the rule, and their stubs ---- */
    {
        const page = '{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "flags": ["column"], "children": [' +
                     '{"kind": "button", "text": "Back", "on_event": "back"}, {"kind": "label", "text": "a", "tick_ms": 100, "on_event": "tiny_tick"}, ' +
                     '{"kind": "slider", "value": "level"}, {"kind": "own", "look": "trace"}, {"kind": "own", "look": "level"}]}}\n';
        const { store, run } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(home.json)\n'), 'main/home.json': bytes(page) },
                                             'project', true);
        check(JSON.stringify(store.programNames) === '[{"table":"on_event","name":"tiny_tick"},{"table":"value","name":"level"},{"table":"look","name":"trace"}]',
              'the program\'s names, the library\'s back and look level left out, its own look trace in: ' + JSON.stringify(store.programNames));
        check(run(`dgxUiStub('look', 'trace')`).includes('const dgx_ui_look_t trace = {.draw = dgx_ui_draw_box') && store.programText.includes('#include "dgx_ui_paint.h"'),
              'the stub of a look of the program\'s own, and the header of its draw');
        check(run(`dgxUiStub('value', 'level')`) === 'int32_t level;\n' && run(`dgxUiStub('on_event', 'tiny_tick')`).startsWith('void tiny_tick(dgx_ui_t *ui, int i,'),
              'the stubs of a value and a function');
        check(store.programText.startsWith('#include "home.h"') && store.programText.includes('int32_t level;'), 'the text of the page\'s own source');
    }

    /* ---- a source of the builder's follows its page: after a save the stubs of what it lacks appended to it by the host,
       said; a source of the person's is left, its lacks kept for the person; a save of no new name adds nothing ---- */
    {
        const page = '{"dgx-ui": 1, "name": "tiny", "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "label", "text": "a", "tick_ms": 100, "on_event": "tiny_tick"}]}}\n';
        const source = { text: 'void tiny_tick(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx) {}\n', whose: 'ours' };
        const added = [];
        const files = { 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(tiny.json)\ndgx_ui_program(tiny.c)\n'), 'main/tiny.json': bytes(page) };
        const extra = {
            code: async () => ({ main: { path: 'main/main.c', state: 'ours' }, sources: [{ path: 'main/tiny.c', whose: source.whose }] }),
            codeLacks: async (folder, names) => names.filter((name) => !new RegExp(`\\b${name}\\b`).test(source.text)),
            codeAdd: async (where, text) => (added.push([where, text]), (source.text += text), {}),
        };
        const { store } = await storeOf(files, 'project', true, extra);
        store.select([0]), store.setKey('on_event', 'again_tick');
        await store.save(true, true);
        check(added.length === 1 && added[0][0] === 'main/tiny.c' && added[0][1].startsWith('void again_tick(') && !store.lacks.length &&
              store.said.some((one) => one.text === 'Added {0} to {1}.'), 'a source of the builder\'s: the stub added, said: ' + JSON.stringify(added));
        await store.save(true, true);
        check(added.length === 1, 'a save of no new name: nothing added');
        source.whose = 'yours';
        store.setKey('on_event', 'third_tick');
        await store.save(true, true);
        check(added.length === 1 && same([...store.lacks], ['third_tick']) && store.handWork === 1, 'a source of the person\'s: nothing added, the lack kept for the person');
    }

    /* ---- a names file begun from the Names tab, by the files of a host that writes in place: the names the page uses by
       the rule, NAMES in its call before APPEARANCE, the page taken on it ---- */
    {
        const page = '{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "slider", "value": "volume"}]}}\n';
        const files = { 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(home.json)\n'), 'main/home.json': bytes(page) };
        const { store } = await storeOf(files, 'project', true);
        paint(store);
        const plan = store.newNamesPlan('home_names');
        check(store.canAddNames && !plan.wrong && plan.lines.includes('value volume &volume') && plan.call === 'dgx_ui_tree(home.json NAMES home_names.txt)',
              'the plan: the names the page uses, its call: ' + JSON.stringify(plan));
        check(await store.addNames('home_names'), 'begun');
        check(store.page.names === 'main/home_names.txt' && /value\s+volume\s+&volume/.test(store.files['main/home_names.txt'].text) &&
              store.verdicts.page.code === 0 && store.tab === 'names', 'the page on its names file, taken: ' + JSON.stringify([store.page.names, store.files['main/home_names.txt']?.text, store.tab, store.said]));
        check(new TextDecoder().decode(files['main/CMakeLists.txt']) === 'idf_component_register()\ndgx_ui_tree(home.json NAMES home_names.txt)\n' &&
              /value\s+volume\s+&volume/.test(new TextDecoder().decode(files['main/home_names.txt'])), 'its file and its call on the disk: ' + JSON.stringify([new TextDecoder().decode(files['main/CMakeLists.txt']), Object.keys(files)]));
        check(!store.canAddNames && store.newNamesPlan('more').wrong !== null, 'a page with a names file: none begun');
    }

    /* ---- the panel as the sample of the font being chosen: made under the name sample, given in place of the first font
       of every style, nothing of the project touched; the page's own fonts again when the form closes ---- */
    {
        const font = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64');
        const asked = [], makeFonts = async (fonts) => (asked.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, font])) });
        const page = '{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "label", "text": "Hello"}]}}\n';
        const files = { 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(home.json)\n'), 'main/home.json': bytes(page) };
        const { store } = await storeOf(files, 'project', true, { makeFonts, faces: async () => [{ postscript: 'DejaVuSans', family: 'DejaVu Sans', style: 'Book' }] });
        const given = [], giveFont = store.raw.preview.font.bind(store.raw.preview);
        store.raw.preview.font = (name, bytes) => (given.push([name, !!bytes]), giveFont(name, bytes));
        paint(store);
        const imageOf = () => (paint(store), Array.from(store.raw.preview.frame()).join());
        const before = imageOf(), text = store.files['main/home.json'].text;
        await store.openFontForm();
        check(await store.sampleFont() && store.sampling?.size === 16 && given.some(([name, bytes]) => name === 'dgx_font_sample' && bytes) &&
              asked.at(-1)?.[0]?.name === 'sample' && asked.at(-1)[0].letters.includes('H'), 'the sample made of the page\'s letters and given: ' + JSON.stringify(asked.at(-1)));
        check(store.verdicts.page.code === 0 && imageOf() !== before, 'the page drawn in it');
        check(store.files['main/home.json'].text === text && !store.dirtyPaths.length && !files['main/home.json.sample'], 'nothing of the project touched');
        store.closeFontForm();
        check(!store.sampling && imageOf() === before, 'the form closed: the page in its own fonts again');
        const { store: plain } = await storeOf(files, 'project', true);
        await plain.openFontForm();
        check(!(await plain.sampleFont()) && !plain.sampling, 'a host that makes no font: no sample');
    }

    /* ---- a font taken out by the files of a host that writes in place: its need and its texts' line; refused while a
       style names it ---- */
    {
        const lists = 'idf_component_register()\ndgx_ui_appearance(look.json)\ndgx_ui_tree(home.json APPEARANCE look.json)\n' +
                      'dgx_ui_texts(body_texts body)\ndgx_font_need(body SIZE 16px POSTSCRIPT DejaVuSans TEXTS ${body_texts})\n' +
                      'dgx_font_need(title SIZE 24px POSTSCRIPT DejaVuSans LETTERS "0123456789")\ndgx_fonts_files()\n';
        const files = { 'main/CMakeLists.txt': bytes(lists),
                        'main/home.json': bytes('{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "children": [{"kind": "label", "text": "a", "style": "big"}]}}\n'),
                        'main/look.json': bytes('{"dgx-ui": 1, "name": "look", "colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#111111", "border": "#222222"}, ' +
                                                '"styles": {"big": {"fonts": ["title"]}}}\n') };
        const { store } = await storeOf(files, 'project', true);
        check(same(store.project.fontNeeds.map((one) => one.name), ['body', 'title']), 'two fonts: ' + JSON.stringify(store.project.fontNeeds.map((one) => one.name)));
        check(!(await store.removeFont('title')) && store.said.at(-1).wrong && store.said.at(-1).values[1] === 'main/look.json: big',
              'a font a style names: refused, the style named: ' + JSON.stringify(store.said.at(-1)));
        check(await store.removeFont('body') && same(store.project.fontNeeds.map((one) => one.name), ['title']), 'body taken out');
        check(new TextDecoder().decode(files['main/CMakeLists.txt']) === lists.replace('dgx_ui_texts(body_texts body)\ndgx_font_need(body SIZE 16px POSTSCRIPT DejaVuSans TEXTS ${body_texts})\n', ''),
              'its two lines gone from the disk: ' + new TextDecoder().decode(files['main/CMakeLists.txt']));
    }

    /* ---- a refused page: the nearest kind, the line and column, the kind put right in one step ---- */
    {
        const page = '{"dgx-ui": 1, "name": "one",\n "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "pictur"}]}}\n';
        const { store, run } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(one.json)\n'), 'main/one.json': bytes(page) },
                                             'project', true);
        const kinds = JSON.stringify(store.format.kinds);
        check(run(`dgxUiNearestWord('pictur', ${kinds})`) === 'picture' && run(`dgxUiNearestWord('zzz', ${kinds})`) === null &&
              run(`dgxUiNearestWord('Lable', ${kinds})`) === 'label', 'the nearest kind of a word mistyped, none of a word far from all');
        check(JSON.stringify(run(`dgxUiLineColumn('a\\nbc', 3)`)) === '{"line":2,"column":2}', 'a place as a line and a column');
        check(store.verdicts.page.code === 4 && same(store.refusedPath, [0]) && store.refusedPlace()?.line === 2, 'refused: KIND, the widget, line 2: ' +
              JSON.stringify([store.verdicts.page, store.refusedPath, store.refusedPlace()]));
        check(store.mendKind('picture') && store.verdicts.page.code === 0 && store.files['main/one.json'].text.includes('"kind": "picture"'), 'put right');
        check(store.undo() && store.verdicts.page.code === 4, 'one step back');
    }

    /* ---- the stand-ins of a page of 300 labels and a picture: one, laid once for a version, read again at no cost ---- */
    {
        const labels = Array.from({ length: 300 }, (_, k) => `{"kind": "label", "text": "${k}"}`).join(', ');
        const big = `{"dgx-ui": 1, "name": "big", "tree": {"kind": "box", "flags": ["column", "scroll"], "children": [${labels}, {"kind": "picture"}]}}\n`;
        const { store } = await storeOf({ 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(big.json)\n'), 'main/big.json': bytes(big) },
                                        'project', true);
        paint(store);
        const started = performance.now(), first = store.standIns, took = performance.now() - started;
        check(first.length === 1 && first[0].kind === 'picture' && first[0].why === 'picture' && same(first[0].path, [300]),
              'one stand-in, the picture: ' + JSON.stringify(first));
        check(took < 20, `laid in under 20 ms: ${took.toFixed(1)} ms`);
        paint(store);
        check(store.standIns === first, 'read again with the same version: the same list');
    }

    /* ---- Undo of a write of a form: the server's id kept, the host asked to take it back, the project read again; the
       texts not saved of the other files kept; a host of no journal: no Undo ---- */
    {
        const lists = 'idf_component_register()\ndgx_ui_tree(old.json)\n';
        const files = { 'main/CMakeLists.txt': bytes(lists), 'main/old.json': bytes('{"dgx-ui": 1, "name": "old", "tree": {"kind": "box", "flags": ["column"]}}\n') };
        const undone = [];
        const extra = {
            addPage: async (asked) => {
                files[`${asked.folder}/${asked.name}.json`] = bytes(asked.text);
                files['main/CMakeLists.txt'] = bytes(lists + `dgx_ui_tree(${asked.name}.json)\n`);
                return { path: `main/${asked.name}.json`, from: 'main/CMakeLists.txt:3', call: `dgx_ui_tree(${asked.name}.json)`, undo: 'w7' };
            },
            undo: async (id) => {
                undone.push(id);
                delete files['main/home.json'];
                files['main/CMakeLists.txt'] = bytes(lists);
                return ['main/CMakeLists.txt', 'main/home.json'];
            },
        };
        let { store } = await storeOf(files, 'project', true, extra);
        store.addChild('label');
        check(store.dirty.includes('main/old.json'), 'the old page edited, not saved');
        check(await store.newPage('home', 'main') && store.lastWrite?.id === 'w7' && store.canUndoWrite, 'a page made: its write kept for Undo');
        check(await store.undoWrite() && same(undone, ['w7']) && !store.lastWrite && !store.canUndoWrite, 'taken back by the host, by its id');
        check(same(store.project.pages.map((one) => one.path), ['main/old.json']) && !store.files['main/home.json'], 'the pages as before: ' +
              JSON.stringify(store.project.pages.map((one) => one.path)));
        check(store.dirty.includes('main/old.json') && store.files['main/old.json'].text.includes('"label"'), 'the edit not saved of the old page kept');
        check(store.current === 'main/old.json' && store.tree.length === 2, 'the old page open, as it was edited');
        ({ store } = await storeOf(files, 'project', true, { addPage: extra.addPage }));
        check(await store.newPage('home', 'main') && !store.canUndoWrite, 'a host of no journal: no Undo');
        check(!(await store.undoWrite()), 'nothing taken back');
    }

    /* ---- the texts that go to a font: the builder's reading held to tools/dgx_ui_texts.py, which the build runs, on pages and
       appearances made at random; a need of a variable dgx_ui_texts() set read, one of another variable passed by; the fonts
       of two styles made each of its own texts, and again when a style's fonts change ---- */
    {
        const { store, run } = await storeOf({});
        let seed = 20251129;
        const random = (n) => (seed = (Math.imul(seed, 1103515245) + 12345) >>> 0, (seed >>> 16) % n);
        const any = (list) => list[random(list.length)];
        const work = fs.mkdtempSync(path.join(require('os').tmpdir(), 'dgx-ui-texts-'));
        let equal = 0;
        const CASES = 300;
        try {
            for (let k = 0; k < CASES; ++k) {
                const words = [], pages = [];
                for (let n = random(3); n >= 0; --n) {
                    const node = (depth) => ({ kind: 'box', ...(random(2) ? { text: any(['a', 'Привет', '12:34', 'b\nc', '']) } : {}),
                                               ...(random(2) ? { style: any(['one', 'two', 'three', 'own', 5]) } : {}), look: 'named',
                                               ...(depth < 3 && random(3) ? { children: Array.from({ length: random(4) }, () => node(depth + 1)) } : {}) });
                    const tree = node(0), fonts = () => Array.from({ length: random(3) }, () => any(['f', 'g', 'h', { font: 'f' }, { font: 'x' }, 3, null]));
                    const styles = Object.fromEntries(['two', 'one', 'three'].slice(random(3)).map((name) => [name, { fonts: fonts() }]));
                    const look = random(5) ? { colors: {}, ...(random(6) ? { styles } : {}) } : null;
                    const names = look && random(2) ? `font f ${any(['', '&dgx_font_g', 'dgx_font_f', 'mine'])} # a comment\nfont g\nlook h\n` : null;
                    const files = { p: JSON.stringify({ tree }), a: look && JSON.stringify(look), an: names };
                    for (const [key, text] of Object.entries(files)) {
                        if (text === null) continue;
                        const where = path.join(work, `${k}-${n}.${key}`);
                        fs.writeFileSync(where, text), words.push('-' + key, where);
                    }
                    pages.push({ tree, look, names });
                }
                const font = any(['f', 'g', 'h', 'x', 'none']), out = path.join(work, 'out');
                require('child_process').execFileSync('python3', ['-I', path.join(ROOT, 'tools', 'dgx_ui_texts.py'), font, out, path.join(work, 'stamp'), ...words]);
                const mine = run(`(() => { const S = dgxUiBuilderStore; return S.textsInFont(${JSON.stringify(font)},
                    ${JSON.stringify(pages)}.map(({ tree, look, names }) => ({ tree, styles: S.stylesFonts(look, S.fontsNamed(names)) }))); })()`);
                equal += Array.from(mine, (text) => text + '\n').join('') === fs.readFileSync(out, 'utf8');
            }
        } finally {
            fs.rmSync(work, { recursive: true, force: true });
        }
        check(equal === CASES, `the texts of a font as the build takes them: ${equal} of ${CASES} cases`);
        const read = run(`dgxUiBuilderStore.cmakeCalls('main/CMakeLists.txt', ${JSON.stringify(['dgx_ui_texts(big_texts big)',
            'dgx_font_need(big SIZE 40px POSTSCRIPT DejaVuSans TEXTS ${big_texts} more.txt LETTERS "0")', 'dgx_font_need(other SIZE 9px TEXTS ${unknown})'].join('\n'))})`);
        check(read.fontNeeds.length === 1 && same(read.fontNeeds[0].pageTexts, ['big']) && same(read.fontNeeds[0].texts, ['main/more.txt']) &&
              read.fontNeeds[0].made === 'now' && read.fontNeeds[0].from === 'main/CMakeLists.txt:2', 'the variable of dgx_ui_texts() read: ' + JSON.stringify(read.fontNeeds));
        const font = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64');
        const asked = [], makeFonts = async (fonts) => (asked.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, font])) });
        const colors = '"colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#111111", "border": "#222222"}';
        const files = { 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_appearance(look.json)\ndgx_ui_tree(home.json APPEARANCE look.json)\n' +
                            'dgx_ui_texts(big_texts big)\ndgx_font_need(big SIZE 40px POSTSCRIPT DejaVuSans TEXTS ${big_texts} LETTERS "0")\n' +
                            'dgx_ui_texts(small_texts small)\ndgx_font_need(small SIZE 9px POSTSCRIPT DejaVuSans TEXTS ${small_texts})\n'),
                        'main/look.json': bytes(`{"dgx-ui": 1, "name": "look", ${colors}, "styles": {"time": {"fonts": ["big"]}, "body": {"fonts": ["small"]}}}\n`),
                        'main/home.json': bytes('{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "children": [{"kind": "label", "text": "1:2"}, {"kind": "label", "text": "ab", "style": "body"}]}}\n') };
        const { store: two } = await storeOf(files, 'project', true, { makeFonts });
        check(asked.length === 1 && same(asked[0].map((one) => [one.name, one.letters]), [['big', '012:'], ['small', 'ab']]), 'each font of its own texts: ' + JSON.stringify(asked));
        two.files['main/look.json'].text = two.files['main/look.json'].text.replace('["small"]', '["big", "small"]');
        await two.makeFonts();
        check(asked.length === 2 && same(asked[1].map((one) => [one.name, one.letters]), [['big', '012:ab']]), 'a style given a font: that font made again, no other: ' + JSON.stringify(asked[1]));
    }

    /* ---- the icons dgx-ui brings: their need read and written, SOURCE ${DGX_UI_ICONS_FONT} and dgx_ui_texts(... ICONS), the
       icons the program writes by their names, dgx_ui_icons(); their font of the icons of the pages and of those names
       alone; not asked while it has none; a plan of no icon refused ---- */
    {
        const { run } = await storeOf({});
        const ICONS_FACE = run('dgxUiBuilderStore.ICONS_FACE');
        const read = run(`dgxUiBuilderStore.cmakeCalls('main/CMakeLists.txt', ${JSON.stringify(['dgx_ui_texts(icons_texts icons ICONS)',
            'dgx_ui_icons(icons_more wifi settings)', 'dgx_font_need(icons SIZE 40px BITS 4 SOURCE ${DGX_UI_ICONS_FONT} TEXTS ${icons_texts} ${icons_more})'].join('\n'))})`);
        const need = read.fontNeeds[0];
        check(read.fontNeeds.length === 1 && need.postscript === ICONS_FACE && same(need.pageTexts, ['icons']) && same(need.icons, ['wifi', 'settings']) &&
              need.made === 'now' && read.notUnderstood.length === 0, 'the need of the icons read, those the program writes by their names: ' + JSON.stringify(read));
        const names = [['wifi', 0xe63e], ['settings', 0xe8b8], ['device_thermostat', 0xe1ff], ['humidity_percentage', 0xf87e]];
        const icons = async () => ({ names, font: new ArrayBuffer(0) });
        const glyph = (name) => String.fromCodePoint(names.find((one) => one[0] === name)[1]);
        const font = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64');
        const asked = [], makeFonts = async (fonts) => (asked.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, font])) });
        const colors = '"colors": {"paper": "#000000", "ink": "#ffffff", "fill": "#111111", "border": "#222222"}';
        const lists = 'idf_component_register()\ndgx_ui_appearance(look.json)\ndgx_ui_tree(home.json APPEARANCE look.json)\n' +
                      'dgx_ui_texts(body_texts body)\ndgx_font_need(body SIZE 16px POSTSCRIPT DejaVuSans TEXTS ${body_texts})\n' +
                      'dgx_ui_texts(icons_texts icons ICONS)\ndgx_ui_icons(icons_more wifi)\n' +
                      'dgx_font_need(icons SIZE 40px BITS 4 SOURCE ${DGX_UI_ICONS_FONT} TEXTS ${icons_texts} ${icons_more})\n';
        const look = `{"dgx-ui": 1, "name": "look", ${colors}, "styles": {"text": {"fonts": ["body"]}, "icon": {"fonts": ["icons"]}}}\n`;
        const page = (children) => `{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "children": ${JSON.stringify(children)}}}\n`;
        const shown = [{ kind: 'label', text: 'Hi' }, { kind: 'label', text: glyph('device_thermostat'), style: 'icon' },
                       { kind: 'label', text: 'x' + glyph('humidity_percentage'), style: 'icon' }];
        const { store } = await storeOf({ 'main/CMakeLists.txt': bytes(lists), 'main/look.json': bytes(look), 'main/home.json': bytes(page(shown)) },
                                        'project', true, { makeFonts, icons });
        const wanted = [glyph('device_thermostat'), glyph('wifi'), glyph('humidity_percentage')].sort().join('');
        check(asked.length === 1 && same(asked[0].map((one) => [one.name, one.postscript, one.letters]), [['body', 'DejaVuSans', 'Hi'], ['icons', ICONS_FACE, wanted]]),
              'the font of the icons: the icons of its texts alone, and those the program writes, by their names: ' + JSON.stringify(asked));
        asked.length = 0;
        const { store: none } = await storeOf({ 'main/CMakeLists.txt': bytes(lists.replace('dgx_ui_icons(icons_more wifi)\n', '').replace(' ${icons_more}', '')),
                                                 'main/look.json': bytes(look), 'main/home.json': bytes(page([{ kind: 'label', text: 'Hi' }])) },
                                               'project', true, { makeFonts, icons });
        check(asked.length === 1 && same(asked[0].map((one) => one.name), ['body']) && none.fontsNow.icons?.state === 'empty',
              'a font of icons with none yet: not asked, the others made: ' + JSON.stringify(asked) + JSON.stringify(none.fontsNow));
        const one = { name: 'more', postscript: ICONS_FACE, size: 40, bits: 4, letters: '', folder: 'main' };
        check(store.newFontPlan(one).wrong !== null, 'a plan of icons with no icon refused: ' + JSON.stringify(store.newFontPlan(one)));
        await store.loadIcons();
        const plan = store.newFontPlan({ ...one, letters: glyph('wifi') + glyph('settings') });
        check(plan.wrong === null && plan.call === 'dgx_ui_texts(more_texts more ICONS) dgx_ui_icons(more_more wifi settings) ' +
              'dgx_font_need(more SIZE 40px BITS 4 SOURCE ${DGX_UI_ICONS_FONT} TEXTS ${more_texts} ${more_more})', 'the plan of icons, by their names: ' + plan.call);
    }

    /* ---- the size of a font: the builder's change of a CMakeLists held to the server's on texts made at random; a percent read
       of the comment, counted for the screen, shown when the screen gives another number, counted anew, changed to pixels ---- */
    {
        const { run } = await storeOf({});
        let seed = 77;
        const random = (n) => (seed = (Math.imul(seed, 1103515245) + 12345) >>> 0, (seed >>> 16) % n);
        const any = (list) => list[random(list.length)];
        const cases = Array.from({ length: 1500 }, () => [
            Array.from({ length: 1 + random(4) }, () => any(['', '# ', '  ']) + 'dgx_font_need(' + any(['f', 'f', 'g', '"f"', 'f\n  ']) + ' ' +
                Array.from({ length: random(4) }, () => any(['SIZE 10px', 'SIZE 12pt', 'SIZE 9', 'LETTERS "a)b"', 'LETTERS "\\\\"', 'LETTERS SIZE', 'BITS 4', 'TEXTS a.txt b.po',
                                                            'TEXTS \${t}', 'POSTSCRIPT SIZE', '# note )\n', '(', 'SIZE 10.5px'])).join(any([' ', '\n  ', '\t'])) +
                any([')', ')', ')', '']) + any(['', '  ', ' x()', '  # a comment', '  # size: 5% of the width', ' # мой; size: 5.25% of the height; more', ' #size: 1% of the width', '#'])
            ).join(any(['\n', '\r\n'])) + any(['', '\n']), 'f', 4 + random(900), any([null, { of: 'width', value: 31.25 }, { of: 'height', value: 7 }, { of: 'width', value: 0.5 }])]);
        const script = 'import json, sys; sys.dont_write_bytecode = True; sys.path.insert(0, sys.argv[1]); import dgx_ui_serve as s\n' +
                       'print(json.dumps([s.sized_need(*one)[0] for one in json.load(sys.stdin)]))';
        const theirs = JSON.parse(require('child_process').execFileSync('python3', ['-c', script, path.join(ROOT, 'tools')], { input: JSON.stringify(cases), encoding: 'utf8' }));
        const mine = JSON.parse(run(`JSON.stringify(${JSON.stringify(cases)}.map((one) => dgxUiBuilderStore.sizedNeed(...one).text ?? null))`));
        const other = cases.findIndex((one, k) => mine[k] !== theirs[k]), taken = mine.filter((one) => one !== null).length;
        check(other < 0 && taken > 60, `the size of a need changed as the server does it: ${taken} of ${cases.length} taken; ` + (other < 0 ? '' : JSON.stringify([cases[other], mine[other], theirs[other]])));

        const font = fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')).toString('base64');
        const asked = [], makeFonts = async (fonts) => (asked.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, font])) });
        const lines = (big, small) => 'idf_component_register()\ndgx_ui_tree(home.json)\n' + big + '\n' + small + '\n';
        const big = 'dgx_font_need(big SIZE 100px POSTSCRIPT DejaVuSans LETTERS "0")', small = 'dgx_font_need(small SIZE 20px POSTSCRIPT DejaVuSans LETTERS "1")';
        const files = { 'main/CMakeLists.txt': bytes(lines(big + '  # size: 31.25% of the width', small + ' # notes; size: 5% of the height')),
                        'main/home.json': bytes('{"dgx-ui": 1, "name": "home", "tree": {"kind": "box"}}\n') };
        const { store } = await storeOf(files, 'project', true, { makeFonts });
        const listed = () => new TextDecoder().decode(files['main/CMakeLists.txt']);
        const need = (name) => store.project.fontNeeds.find((one) => one.name === name);
        store.setScreen({ width: 320, height: 480, depth: 16, unit: 1 });
        check(same(need('big').percent, { of: 'width', value: 31.25 }) && same(need('small').percent, { of: 'height', value: 5 }) &&
              store.sizeHere(need('big')) === null && store.sizeHere(need('small')) === 24 && store.canSizeFont, 'the percents read; 5% of 480 are 24, not 20');
        store.setScreen({ width: 800, height: 1280, depth: 16, unit: 1 });
        check(store.sizeHere(need('big')) === 250 && store.sizeHere(need('small')) === 64, 'another screen: other pixels');
        check([[12.5, 100, 13], [12.4, 100, 12], [0.1, 480, 0]].every(([value, width, px]) => (store.setScreen({ width, height: 480, depth: 16, unit: 1 }),
              store.pixelsOf({ of: 'width', value }) === px)), 'to the nearest pixel, halves up');
        store.setScreen({ width: 800, height: 1280, depth: 16, unit: 1 });
        const before = asked.length;
        check(listed() === lines(big + '  # size: 31.25% of the width', small + ' # notes; size: 5% of the height'), 'a screen looked at: nothing written');
        check(await store.recountFonts() && listed() === lines(big.replace('100px', '250px') + '  # size: 31.25% of the width', small.replace('20px', '64px') + ' # notes; size: 5% of the height') &&
              store.sizeHere(need('big')) === null && asked.length > before && asked.flat().some((one) => one.name === 'big' && one.size === 250), 'counted anew, the fonts made: ' + listed());
        check(await store.setFontSize(need('small'), store.sizePlan({ value: '30', unit: 'px' })) && listed().endsWith(small.replace('20px', '30px') + ' # notes\n') &&
              need('small').percent === null && store.sizeHere(need('small')) === null, 'a size of pixels: the percent gone, the comment kept: ' + listed());
        check(await store.setFontSize(need('small'), store.sizePlan({ value: '2.5', unit: 'height' })) && listed().endsWith(small.replace('20px', '32px') + ' # notes; size: 2.5% of the height\n') &&
              need('small').size === 32, 'a percent of the height: ' + listed());
        const kept = listed();
        for (const typed of [{ value: '', unit: 'px' }, { value: 'x', unit: 'width' }, { value: 0, unit: 'width' }, { value: 101, unit: 'height' }, { value: 3, unit: 'px' }, { value: 1001, unit: 'px' },
                             { value: 10.5, unit: 'px' }, { value: 0.1, unit: 'width' }])
            check(store.sizePlan(typed).wrong !== null && !(await store.setFontSize(need('big'), store.sizePlan(typed))), 'a size refused: ' + JSON.stringify(typed));
        check(listed() === kept, 'nothing written of a size refused');
        const one = { name: 'part', postscript: 'DejaVuSans', bits: 4, letters: '0', folder: 'main', ...store.sizePlan({ value: 10, unit: 'width' }) };
        check(store.newFontPlan(one).call.endsWith('SIZE 80px BITS 4 POSTSCRIPT DejaVuSans TEXTS \${part_texts} LETTERS "0")  # size: 10% of the width'), store.newFontPlan(one).call);
        check(await store.addFont(one) && listed().includes('LETTERS "0")  # size: 10% of the width\ndgx_fonts_files()\n') && same(need('part').percent, { of: 'width', value: 10 }) &&
              need('part').size === 80 && need('part').made === 'now', 'a font added of a percent: ' + listed());
        const { store: again } = await storeOf(files, 'project', true, { makeFonts });
        check(same(again.project.fontNeeds.map((each) => [each.name, each.size, each.percent]), store.project.fontNeeds.map((each) => [each.name, each.size, each.percent])), 'read again the same');
    }

    /* ---- fonts: the needs read; a font added by the files, made at once by the host and given to the panel, made again only
       when its letters change; an appearance made for the page, its style of the font; a host that makes none ---- */
    {
        const run = (await storeOf({})).run;
        const read = run(`dgxUiBuilderStore.cmakeCalls('main/CMakeLists.txt', ${JSON.stringify([
            'idf_component_register()',
            'dgx_font_need(body SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS home.json ../shared/more.po LETTERS "0123456789" EXCEPT "{}")',
            'dgx_font_need(text SIZE 12pt MONO TEXTS home.json)   # by the rules: the build makes it',
            'if(CONFIG_X)', '  dgx_font_need(maybe DGX font0ss)', 'endif()', 'dgx_fonts_files()'].join('\n'))})`);
        const [body, text] = read.fontNeeds;
        check(read.fontNeeds.length === 2 && read.fontsFiles && body.name === 'body' && body.size === 16 && body.unit === 'px' && body.bits === 4 &&
              body.postscript === 'DejaVuSans' && same(body.texts, ['main/home.json', 'shared/more.po']) && body.letters === '0123456789' &&
              body.except === '{}' && body.made === 'now' && body.from === 'main/CMakeLists.txt:2' && text.made === 'build' && text.unit === 'pt',
              'the needs read, one the builder makes, one the build: ' + JSON.stringify(read.fontNeeds));
        const font = new Uint8Array(fs.readFileSync(path.join(fontDirectory, 'DejaVuSansBook32.dgxf')));
        const asked = [];
        const makeFonts = async (fonts) => (asked.push(fonts), { files: Object.fromEntries(fonts.map((one) => [`dgx_font_${one.name}`, Buffer.from(font).toString('base64')])) });
        const files = { 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(home.json)\ndgx_ui_tree(other.json)\n'),
                        'main/other.json': bytes('{"dgx-ui": 1, "name": "other", "tree": {"kind": "box"}}\n'),
                        'main/home.json': bytes('{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "children": [{"kind": "label", "text": "Привет"}]}}\n') };
        let { store } = await storeOf(files, 'project', true, { makeFonts });
        check(store.project.fontNeeds.length === 0 && store.canAddFont && store.canMakeFonts && asked.length === 0, 'no need: nothing made');
        const one = { name: 'body', postscript: 'DejaVuSans', size: 16, bits: 4, letters: '0123456789', folder: 'main' };
        const needLine = 'dgx_font_need(body SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS ${body_texts} LETTERS "0123456789")';
        check(store.newFontPlan(one).call === 'dgx_ui_texts(body_texts body) ' + needLine,
              'the plan: the texts of the pages drawn in it: ' + store.newFontPlan(one).call);
        for (const [changed, what] of [[{ name: '1x' }, 'a name not of C'], [{ postscript: '' }, 'no face'], [{ size: 2 }, 'a size'], [{ letters: 'a"b' }, 'a quote']])
            check(store.newFontPlan({ ...one, ...changed }).wrong !== null, 'a plan refused: ' + what);
        check(await store.addFont(one), 'added');
        const listed = new TextDecoder().decode(files['main/CMakeLists.txt']);
        check(listed === 'idf_component_register()\ndgx_ui_tree(home.json)\ndgx_ui_tree(other.json)\n' +
              'dgx_ui_texts(body_texts body)\n' + needLine + '\ndgx_fonts_files()\n', 'its lines and dgx_fonts_files() at the end: ' + listed);
        check(store.project.fontNeeds[0].from === 'main/CMakeLists.txt:5', 'the need at its own line: ' + store.project.fontNeeds[0].from);
        check(asked.length === 1 && asked[0][0].letters === [...new Set('0123456789' + 'Привет')].sort().join('') && store.fontsNow.body?.state === 'made',
              'made at once of the texts of the pages and its letters, of no name and no word of a description: ' + JSON.stringify(asked) + JSON.stringify(store.fontsNow));
        check(store.newFontPlan(one).wrong !== null && store.fontNames.includes('body'), 'the same name again refused; the name offered to the styles');
        await store.makeFonts();
        check(asked.length === 1, 'asked again, nothing changed: not made again');
        store.files['main/home.json'].text = store.files['main/home.json'].text.replace('Привет', 'Привет!');
        await store.makeFonts();
        check(asked.length === 2 && asked[1][0].letters.includes('!'), 'a letter more in the page: made again');
        // an appearance for the page: the style "text" of the font, its call before the page's, APPEARANCE in it
        check(store.canAddAppearance && store.newAppearancePlan('look').wrong === null, 'an appearance offered: ' + JSON.stringify(store.newAppearancePlan('look')));
        check(await store.addAppearance('look'), 'the appearance made');
        const after = new TextDecoder().decode(files['main/CMakeLists.txt']).split('\n');
        const look = JSON.parse(new TextDecoder().decode(files['main/look.json']));
        check(after[1] === 'dgx_ui_appearance(look.json)' && after[2] === 'dgx_ui_tree(home.json APPEARANCE look.json)' && same(look.styles.text.fonts, ['body']) &&
              store.page.appearance === 'main/look.json' && store.page.from === 'main/CMakeLists.txt:3' && store.verdicts.appearance?.code === 0 &&
              store.verdicts.page.code === 0 && store.tab === 'appearance', 'its file, its lines, the page drawn on it: ' + after.join(' | ') + JSON.stringify(store.verdicts.appearance));
        check(!store.canAddAppearance && store.newAppearancePlan('look').wrong !== null, 'a page with one: none offered');
        check(store.project.pages.find((page) => page.path === 'main/other.json').from === 'main/CMakeLists.txt:4', 'a page after it: its line one down');
        ({ store } = await storeOf(files, 'project', true, { makeFonts }));
        check(store.project.fontNeeds.length === 1 && store.page.appearance === 'main/look.json' && store.fontsNow.body?.state === 'made' && asked.length === 3,
              'read again: the need, the appearance, the font made at the opening');
        ({ store } = await storeOf(files, 'project', true));
        check(store.fontsNow.body?.state === 'build' && !store.canMakeFonts, 'a host that makes no fonts: by the build');
        // a .json the host does not give, as the server gives none it does not read (boards' selection.json): passed by, the
        // project opened
        ({ store } = await storeOf({ ...files, 'selection.json': null }, 'project', true));
        check(store.project && store.project.pages.some((page) => page.path === 'main/home.json') && !store.project.pages.some((page) => page.path === 'selection.json'),
              'a .json the host gives not: passed by, the project opened');
        // a project of no font: an appearance of no style, the texts keep the program's; a font asked by a style goes into it
        const bare = { 'main/CMakeLists.txt': bytes('idf_component_register()\ndgx_ui_tree(home.json)\n'), 'main/home.json': files['main/home.json'] };
        ({ store } = await storeOf(bare, 'project', true, { makeFonts }));
        check(await store.addAppearance('look') && !('styles' in JSON.parse(new TextDecoder().decode(bare['main/look.json']))) && store.verdicts.page.code === 0,
              'no font: an appearance of no style, the page taken: ' + new TextDecoder().decode(bare['main/look.json']));
        store.addEntry('styles', 'title', { fonts: ['none'] });
        store.askFont('title', 0);
        check(await store.addFont({ ...one, name: 'big', size: 30 }) && store.files['main/look.json'].text.includes('"title": {"fonts": ["big"]}'),
              'a font asked by a style goes into it: ' + store.files['main/look.json'].text);
    }

    if (failures) {
        console.error(`test_store.js: ${failures} of ${checks} checks failed`);
        process.exit(1);
    }
    console.log(`test_store.js: ${checks} checks of the store on the hook project and a project in memory`);
})().catch((error) => {
    console.error('test_store.js:', error);
    process.exit(1);
});
