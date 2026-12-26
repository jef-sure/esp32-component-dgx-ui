// The state of the builder: the project open, the page chosen with its description as a document, the selection, and
// what the preview's module said of the texts and drew. What the format allows is the loader's word: every text goes to
// the module, and its verdicts are shown, none of the format's rules written here again. description.js reads, edits
// and writes a description, appearance.js an appearance, names.js the lines of a names file; history.js keeps undo, a
// history a file; a host (host_browser.js) gives the files.
//
// A project is what its CMakeLists say: main/CMakeLists.txt, components/*/CMakeLists.txt and the top one are read for
// dgx_ui_tree(), dgx_ui_names() and dgx_ui_appearance(), each page with its names file and appearance as the call
// gives them. A call the reading cannot be sure of, a variable in it or a block such as if() around it, is listed as
// not understood with its file and line, never guessed. The other descriptions of the project, files holding "dgx-ui"
// and "tree", are pages too, read at run time, on a names file and an appearance chosen. The fonts are the files DGX
// writes with dgx_fonts-files.txt, in build/dgx_fonts/ or build/<board>/dgx_fonts/. New page makes a page in a
// component's folder and puts its dgx_ui_tree() at the end of the component's CMakeLists.
'use strict';

// a tab left, closed or reloaded with files not saved: the browser asks first
function dgxUiLeaveAsk(store, event) {
    if (!store.dirtyPaths.length) return false;
    event.preventDefault();
    event.returnValue = '';
    return true;
}

// the word of a list nearest a word mistyped: at most two letters added, taken out or changed; the nearest first, else null
function dgxUiNearestWord(word, words) {
    const distance = (a, b) => {
        let row = Array.from({ length: b.length + 1 }, (_, k) => k);
        for (let i = 1; i <= a.length; ++i) {
            const next = [i];
            for (let j = 1; j <= b.length; ++j) next[j] = Math.min(row[j] + 1, next[j - 1] + 1, row[j - 1] + (a[i - 1] === b[j - 1] ? 0 : 1));
            row = next;
        }
        return row[b.length];
    };
    let best = null, least = 3;
    for (const one of words) {
        const far = distance(String(word).toLowerCase(), one.toLowerCase());
        if (far < least) best = one, least = far;
    }
    return best;
}

// the line and the column of a place in a text, both from 1; the place in units of the string, from 0
function dgxUiLineColumn(text, offset) {
    const before = text.slice(0, Math.max(0, offset)).split('\n');
    return { line: before.length, column: before[before.length - 1].length + 1 };
}

// what the program defines for a name a page uses, empty, to fill in: a function told of the widget's events, one given
// its messages, a value's variable
// the names file of an example's page, NAMES of its dgx_ui_tree() line; null for a page by the rule
function dgxUiExampleNames(lines, page) {
    for (const line of lines) {
        const words = line.replace(/#.*/, '').replace(/[()"]/g, ' ').trim().split(/\s+/);
        if (words[0] === 'dgx_ui_tree' && words[1] === page && words.includes('NAMES')) return words[words.indexOf('NAMES') + 1] ?? null;
    }
    return null;
}

// the needs of pictures of an example, the lines of the file its dgx_image_needs_file() names: [{asset, pngs, options}],
// a PNG need each, the options of DGX's writer as the page Import gives them
function dgxUiExampleImages(lines, files) {
    const needs = lines.map((line) => /^dgx_image_needs_file\(\s*"?([^\s")]+)/.exec(line)?.[1]).find(Boolean);
    const found = [];
    for (const line of (needs ? files[needs] ?? '' : '').split('\n')) {
        const words = line.replace(/#.*/, '').trim().split(/\s+/), bits = words.indexOf('BITS');
        if (words[1] !== 'PNG' || bits < 3) continue;
        found.push({ asset: words[0], pngs: words.slice(2, bits), options: { bits: +words[bits + 1], mask: words.includes('MASK'), reduce: words.includes('REDUCE'),
                                                                              dither: words.includes('DITHER'), ink: null, background: null } });
    }
    return found;
}

// the same of a program in Tcl: a procedure told of the widget's events, its value the last of its words, and a variable
function dgxUiTclStub(table, name) {
    return table === 'on_event' ? `proc ${name} {args} {\n}\n` : `set ${name} 0\n`;
}

function dgxUiStub(table, name) {
    if (table === 'look') return `/* the look of the program's own the page names: a box until its draw is yours */\nconst dgx_ui_look_t ${name} = {.draw = dgx_ui_draw_box, .fill = DGX_UI_PAPER};\n`;
    if (table === 'on_event') return `void ${name}(dgx_ui_t *ui, int i, const dgx_ui_node_t *node, int what, void *ctx)\n{\n}\n`;
    if (table === 'take') return `bool ${name}(dgx_ui_t *ui, int i, const dgx_ui_msg_t *msg)\n{\n    return false;\n}\n`;
    return `int32_t ${name};\n`;
}

const dgxUiBuilderStore = (() => {
    const description = window.DgxUiDescription;
    const { read, write, widgets, widgetAt, indexOf, pathOf, samePath, valueOf, shown, builderOf, unitOfByte, illFormedAt } = description;
    const { History } = window.DgxUiHistory;
    const appearance = window.DgxUiAppearance;
    const namesFile = window.DgxUiNames;

    const PREFERENCES = { zoom: 'dgx-ui-builder.zoom', screen: 'dgx-ui-builder.screen', language: 'dgx-ui-builder.language' }; // localStorage
    // the screens offered: the panels of the boards dgx-ui is tried on
    const SCREENS = [
        { label: '320x240 (CYD)', width: 320, height: 240, depth: 16, unit: 1 },
        { label: '480x272', width: 480, height: 272, depth: 16, unit: 1 },
        { label: '480x800', width: 480, height: 800, depth: 16, unit: 1 },
        { label: '1024x600', width: 1024, height: 600, depth: 16, unit: 1 },
        { label: '800x1280', width: 800, height: 1280, depth: 16, unit: 1 },
    ];
    const DEPTHS = [16, 18, 24];
    const ZOOMS = [1, 2, 3, 4];
    // the loader's codes, dgx_ui_load.h; -1 a names file refused, -3 a font, both in words
    const LOAD_CODES = ['OK', 'SYNTAX', 'VERSION', 'KEY', 'KIND', 'FIELD', 'RANGE', 'NAME_BAD', 'UNKNOWN', 'NO_LOOK', 'NO_STYLE', 'TOO_DEEP',
                        'MEMORY', 'NODES', 'ID', 'MISSING'];
    const SYNTAX = 1, NO_LOOK = 9;
    // what a widget is added with beside its kind, so that it draws at once: a text, a range and a height, a look that shows
    // the text of a switch; a look that the page's tables lack is taken out again, and a kind that has none gets null
    // (the texts are the page's, not the builder's: of the language the board shows, the same whatever the builder speaks)
    const STARTER_TEXTS = { label: 'Text', button: 'Button', switch: 'Switch', radio: 'Choice', list: 'One\nTwo\nThree' };
    const STARTERS = {
        label: { text: STARTER_TEXTS.label }, button: { text: STARTER_TEXTS.button }, switch: { text: STARTER_TEXTS.switch, look: 'checkbox' },
        radio: { text: STARTER_TEXTS.radio }, slider: { max: 100, want: ['100%', 12] }, list: { text: STARTER_TEXTS.list, max: 2 },
        dropdown: { text: STARTER_TEXTS.list, max: 2 },
        input: { text: '', text_size: 16, want: ['100%', 0] }, frame: { want: ['100%', 40] }, box: { flags: ['column'] }, picture: {},
        icon: { look: null }, own: { look: null },
    };
    // the kinds that may draw nothing until the person gives them more: shown on the panel by a stand-in
    const STAND_INS = ['box', 'picture', 'icon', 'own'];
    const CALLS = { dgx_ui_tree: ['PREFIX', 'NAMES', 'APPEARANCE'], dgx_ui_names: ['PREFIX', 'APPEARANCE'], dgx_ui_appearance: ['PREFIX', 'NAMES'],
                    dgx_image_needs_file: [], dgx_ui_program: [], dgx_ui_tcl_program: ['LOOK', 'PAGE'] };
    // the appearance dgx-ui brings, of a program in Tcl whose line names none: read from the project's copy, never written
    const BROUGHT_LOOKS = ['managed_components/jef-sure__dgx-ui/looks/default_look.json', 'components/jef-sure__dgx-ui/looks/default_look.json'];
    // the fonts dgx_ui_tcl_program() needs of itself, those its appearance's styles name and no line of the CMakeLists does,
    // as project_include.cmake makes them: DejaVu Sans of 4 bits at these sizes in points, else 16, with these letters
    const TCL_FONT_SIZES = { text: 16, small: 13, mid: 26, large: 40 }, TCL_LETTERS = '0123456789 .,:-+%°';
    const IMAGES_INDEX = 'dgx_images-files.txt';
    // the bytes a picture of a file costs in RAM on a 32-bit chip, as the made C keeps it: its dgx_ui_picture_t, and for a
    // file of 1, 4 or 8 bits a dgx_image_t of DGX too (include/dgx_ui_picture_file.h)
    const PICTURE_RAM = 20, IMAGE_RAM = 20;

    // the kind and depth an imported picture takes: with soft edges (pixels partly opaque), a mask of 4 bits for one
    // colour, drawn in the ink of the look soft_picture, and 16 bits keeping the opacity for more; else by its colours
    function pictureKind(colors, transparent, soft) {
        if (soft) return colors <= 1 ? { mask: true, bits: 4 } : { mask: false, bits: 16 };
        return { mask: false, bits: pictureBits(colors, transparent) };
    }

    // the depth an imported picture takes by its colours: 1 bit for two (one with holes), 4 for 16 (15), 8 for 256 (255),
    // as DGX's palettes hold them; 16, RGB565, past that
    function pictureBits(colors, transparent) {
        const hole = transparent ? 1 : 0;
        if (colors <= 2 - hole) return 1;
        if (colors <= 16 - hole) return 4;
        if (colors <= 256 - hole) return 8;
        return 16;
    }

    // the pixels of a PNG as the browser decodes it: {width, height, rgba}, for its colours alone (DGX's writer makes the file)
    async function pixelsOfPng(bytes) {
        const image = await createImageBitmap(new Blob([bytes], { type: 'image/png' }));
        const canvas = new OffscreenCanvas(image.width, image.height), context = canvas.getContext('2d');
        context.drawImage(image, 0, 0);
        return { width: image.width, height: image.height, rgba: context.getImageData(0, 0, image.width, image.height).data };
    }

    // a name of C made of a file's name, for an imported picture's asset and its name in the names file
    function pictureName(file) {
        const base = String(file).replace(/\.[^.]*$/, '').replace(/[^A-Za-z0-9_]/g, '_').replace(/^([0-9])/, '_$1').toLowerCase();
        return base.startsWith('dgx_') ? 'picture_' + base : base || 'picture';
    }
    const BLOCKS = /^(if|foreach|while|function|macro|block)$/;
    const BLOCK_ENDS = /^end(if|foreach|while|function|macro|block)$/;
    // what the search for descriptions does not enter
    const SKIPPED = new Set(['.git', '.cache', '.vscode', '.idea', 'node_modules', 'managed_components', 'dist', 'vendor']);
    const WALK_ENTRIES = 4000; // the entries of directories the search looks at, at most
    const WALK_DEPTH = 8;
    const FONTS_INDEX = 'dgx_fonts-files.txt';
    const FONTS_QUIET_MS = 2000; // the fonts made again so long after the last edit, not while a text is typed
    const WAKE_MOST = 1000; // a page with nothing asking to be drawn is still drawn each second: its events read
    const EVENTS_KEPT = 40;
    const JSON_NUMBER = /^-?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?$/;
    const PERCENT = /^-?[0-9]+(\.[0-9]+)?%$/; // "50%": the loader judges its form and range
    // a number typed: a number as JSON writes one, kept as typed; a percent, a string; null for anything else
    const typedNode = (text) => (JSON_NUMBER.test(text) ? { t: 'number', raw: text } : PERCENT.test(text) ? text : null);

    const decoder = new TextDecoder('utf-8', { ignoreBOM: true });
    const textOf = (bytes) => (bytes ? decoder.decode(bytes) : null);
    const kindOf = (widget) => shown(valueOf(widget, 'kind'));
    const stringOf = (node) => (node && node.t === 'string' ? node.value : null);

    // ---- the project's CMakeLists ----

    // a path of a call, relative to the directory of its CMakeLists, as one of the project's; null when it leaves it
    function joinPath(directory, relative) {
        if (relative.startsWith('/') || /^[A-Za-z]:/.test(relative)) return null;
        const parts = directory ? directory.split('/') : [];
        for (const part of relative.split('/')) {
            if (part === '' || part === '.') continue;
            if (part === '..') {
                if (!parts.length) return null;
                parts.pop();
            } else {
                parts.push(part);
            }
        }
        return parts.join('/');
    }

    // the words of a call's arguments: unquoted, or quoted with no escape; null for what the reading does not take, a
    // variable, a list, an escape, a bracket argument
    function cmakeWords(text) {
        const words = [];
        const word = /"([^"\\]*)"|([^\s"()\\]+)|(\S)/g;
        for (let match; (match = word.exec(text));) {
            if (match[3] !== undefined) return null;
            const value = match[1] ?? match[2];
            if (/[$;]/.test(value) || value.startsWith('[')) return null;
            words.push(value);
        }
        return words;
    }

    // the text of a CMakeLists, its comments made spaces, the positions kept
    function cmakeWithoutComments(text) {
        let clean = '';
        for (let k = 0, quoted = false; k < text.length; ++k) {
            const c = text[k];
            if (quoted) {
                clean += c;
                if (c === '\\' && k + 1 < text.length) clean += text[++k];
                else if (c === '"') quoted = false;
            } else if (c === '"') {
                quoted = true, clean += c;
            } else if (c === '#') {
                while (k < text.length && text[k] !== '\n') clean += ' ', ++k;
                if (k < text.length) clean += '\n';
            } else {
                clean += c;
            }
        }
        return clean;
    }

    // a new page: the folder of a component it goes into, the name of C its file and tree take, a component's CMakeLists
    // by its call; as tools/dgx_ui_serve.py takes them
    const PAGE_FOLDER = /^(main|components\/[A-Za-z0-9_][A-Za-z0-9_+-]*)$/;
    const PAGE_NAME = /^[A-Za-z_][A-Za-z0-9_]{0,22}$/;
    const REGISTER = /(?<![A-Za-z0-9_])idf_component_register[ \t]*\(/i;
    const pageCall = (name, names, look) => `dgx_ui_tree(${name}.json${names ? ` NAMES ${names}` : ''}${look ? ` APPEARANCE ${look}` : ''})`;

    // a new page by a host that writes any file of the project, the folder's: its file, where none is, and its line at the
    // end of its component's CMakeLists, the line ends of the file kept; as tools/dgx_ui_serve.py new_page() does it
    async function addPageByFiles(host, { folder, name, names, appearance: look, text }) {
        const lists = `${folder}/CMakeLists.txt`, path = `${folder}/${name}.json`;
        const listed = textOf(await host.read(lists));
        if (listed === null || !REGISTER.test(cmakeWithoutComments(listed))) throw new Error(`${lists}: not a component's, no idf_component_register()`);
        if ((await host.read(path)) !== null) throw new Error(`${path}: a file there already`);
        let call = pageCall(name, names, look), end = listed.includes('\r\n') ? '\r\n' : '\n';
        let after = listed + (listed === '' || listed.endsWith('\n') ? '' : end) + call + end;
        // a program in Tcl: the page one more of its line's PAGE, as tools/dgx_ui_serve.py new_page() puts it
        const tcl = /(?<![A-Za-z0-9_])dgx_ui_tcl_program[ \t]*\(([^)]*)\)/i.exec(cmakeWithoutComments(listed));
        if (tcl) {
            const words = cmakeWords(tcl[1]) ?? [], page = words.indexOf('PAGE');
            if (page >= 0 && words.indexOf('LOOK', page) > page) { // PAGE not the last: the line written anew
                const look = words[words.indexOf('LOOK') + 1], pages = [];
                for (let k = page + 1; k < words.length && words[k] !== 'LOOK'; ++k) pages.push(words[k]);
                for (let k = words.indexOf('LOOK') + 2; k < words.length; ++k) pages.push(words[k]);
                call = `dgx_ui_tcl_program(${words[0]}${look ? ` LOOK ${look}` : ''} PAGE ${[...pages, `${name}.json`].join(' ')})`;
            } else {
                call = `${listed.slice(tcl.index, tcl.index + tcl[0].length - 1).trimEnd()}${page >= 0 ? '' : ' PAGE'} ${name}.json)`;
            }
            after = listed.slice(0, tcl.index) + call + listed.slice(tcl.index + tcl[0].length);
        }
        await host.write(path, text);
        await host.write(lists, after);
        return { path, from: `${lists}:${after.split('\n').length - 1}`, call };
    }

    // the calls of dgx-ui in the text of a CMakeLists: {calls: [{call, file, names, appearance, from}], notUnderstood:
    // [{file, line, text, why, values}]}; file is the project's path of the CMakeLists
    function cmakeCalls(file, text) {
        const clean = cmakeWithoutComments(text);
        const directory = file.split('/').slice(0, -1).join('/');
        const calls = [], notUnderstood = [], fontNeeds = [], pageTexts = new Map(); // the variable of a dgx_ui_texts(), its font
        const iconTexts = new Map(); // the variable of a dgx_ui_icons(), the names of its icons
        let fontsFiles = false, scale = null;
        const command = /([A-Za-z_][A-Za-z0-9_]*)[ \t]*\(/g;
        let depth = 0;
        for (let match; (match = command.exec(clean));) {
            const name = match[1].toLowerCase(), open = match.index + match[0].length;
            let end = open, level = 1;
            for (let quoted = false; end < clean.length && level; ++end) {
                const c = clean[end];
                if (quoted) {
                    if (c === '\\') ++end;
                    else if (c === '"') quoted = false;
                } else if (c === '"') {
                    quoted = true;
                } else if (c === '(') {
                    ++level;
                } else if (c === ')') {
                    --level;
                }
            }
            command.lastIndex = end;
            if (BLOCKS.test(name)) {
                ++depth;
                continue;
            }
            if (BLOCK_ENDS.test(name)) {
                depth = Math.max(0, depth - 1);
                continue;
            }
            if (name === 'dgx_fonts_files') fontsFiles = true;
            if (name === 'dgx_fonts_scale' && !level && !depth) scale = scaleRuleOf(cmakeWords(clean.slice(open, end - 1)));
            if (name === 'dgx_ui_texts' && !level && !depth) {
                const words = cmakeWords(clean.slice(open, end - 1));
                if (words?.length === 2 || (words?.length === 3 && words[2] === 'ICONS')) pageTexts.set(words[0], words[1]);
            }
            if (name === 'dgx_ui_icons' && !level && !depth) {
                const words = cmakeWords(clean.slice(open, end - 1));
                if (words?.length >= 2 && words.slice(1).every((word) => /^[a-z0-9_]+$/.test(word))) iconTexts.set(words[0], words.slice(1));
            }
            if (name === 'dgx_font_need' && !level && !depth) {
                const words = needWords(clean.slice(open, end - 1), pageTexts, iconTexts);
                const from = `${file}:${clean.slice(0, match.index).split('\n').length}`;
                if (words?.length) {
                    const line = /[^\r\n]*/y;
                    line.lastIndex = end;
                    const rest = line.exec(text)[0], plain = clean.slice(end, end + rest.length).trim() === '';
                    fontNeeds.push({ ...fontNeedOf(words, directory, from), percent: plain ? percentNoted(rest) : null });
                }
            }
            if (!(name in CALLS)) continue;
            const line = clean.slice(0, match.index).split('\n').length;
            const said = (why, values = []) =>
                notUnderstood.push({ file, line, text: text.slice(match.index, end).split('\n')[0].trim(), why, values });
            if (level) {
                said('the call has no end');
                break;
            }
            if (depth) {
                said('within a block, if() or the like: whether it is made is the build\'s to say');
                continue;
            }
            const words = cmakeWords(clean.slice(open, end - 1));
            if (!words || !words.length) {
                said('a variable, a list or a form of argument the builder does not read');
                continue;
            }
            // the program's sources, each a word: a call of each
            if (name === 'dgx_ui_program') {
                const outside = words.find((word) => joinPath(directory, word) === null);
                if (outside) said('{0}: not a file of the project', [outside]);
                else for (const word of words) calls.push({ call: name, file: joinPath(directory, word), from: `${file}:${line}` });
                continue;
            }
            // a program in Tcl: its script, the appearance LOOK names, the pages PAGE names
            if (name === 'dgx_ui_tcl_program') {
                const found = { call: name, file: joinPath(directory, words[0]), look: null, pages: [], from: `${file}:${line}` };
                let into = null, wrong = found.file === null ? ['{0}: not a file of the project', [words[0]]] : null;
                for (const word of words.slice(1)) {
                    if (wrong) break;
                    if (CALLS[name].includes(word)) {
                        into = word;
                        continue;
                    }
                    const path = joinPath(directory, word);
                    if (!into) wrong = ['"{0}": a word the call does not take', [word]];
                    else if (path === null) wrong = ['{0}: not a file of the project', [word]];
                    else if (into === 'LOOK') found.look = path, into = null;
                    else found.pages.push(path);
                }
                if (wrong) said(...wrong);
                else calls.push(found);
                continue;
            }
            const found = { call: name, file: joinPath(directory, words[0]), from: `${file}:${line}` };
            let wrong = found.file === null ? ['{0}: not a file of the project', [words[0]]] : null;
            for (let k = 1; k < words.length && !wrong; ++k) {
                if (words[k] === 'HEADERS') {
                    while (k + 1 < words.length && !CALLS[name].includes(words[k + 1])) ++k;
                } else if (CALLS[name].includes(words[k]) && k + 1 < words.length) {
                    const value = words[++k];
                    if (words[k - 1] === 'NAMES' || words[k - 1] === 'APPEARANCE') {
                        const path = joinPath(directory, value);
                        if (path === null) wrong = ['{0}: not a file of the project', [value]];
                        else found[words[k - 1] === 'NAMES' ? 'names' : 'appearance'] = path;
                    } else {
                        found.prefix = value;
                    }
                } else {
                    wrong = ['"{0}": a word the call does not take', [words[k]]];
                }
            }
            if (wrong) said(...wrong);
            else calls.push(found);
        }
        return { calls, notUnderstood, fontNeeds, fontsFiles, scale };
    }

    // ---- the scale of points, dgx_fonts_scale() of DGX: a page of points grows with its fonts in pt by the scale DGX
    // works out on the board's display; the builder works it out on the screen it shows ----

    // a rule of dgx_fonts_scale(): {fit: [width, height], fraction} of FIT, {value} of a number; null for MM, which takes
    // the display's millimetres, and for what the builder does not read
    function scaleRuleOf(words) {
        if (words?.length === 1 && /^[0-9]+(\.[0-9]+)?$/.test(words[0]) && +words[0] > 0) return { value: +words[0] };
        const fit = words?.[0] === 'FIT' && (words.length === 3 || (words.length === 4 && words[3] === 'FRACTION'));
        if (fit && /^[1-9][0-9]*$/.test(words[1]) && /^[1-9][0-9]*$/.test(words[2])) return { fit: [+words[1], +words[2]], fraction: words.length === 4 };
        return null;
    }

    // a point of a rule on a screen in sixteenths of a pixel, as DGX works it out: FIT FRACTION the smaller of width and
    // height of the frame in sixteenths, whole FIT in whole pixels, each at least a pixel; a number its own, the nearest
    // sixteenth; null for no rule
    function sixteenthsOf(rule, screen) {
        if (!rule) return null;
        if (rule.value) return Math.max(16, Math.round(rule.value * 16));
        const [width, height] = rule.fit;
        if (rule.fraction) return Math.max(16, Math.min(Math.floor((screen.width * 16) / width), Math.floor((screen.height * 16) / height)));
        return 16 * Math.max(1, Math.min(Math.floor(screen.width / width), Math.floor(screen.height / height)));
    }

    // the pixels of a size in points at so many sixteenths of a pixel a point, halves up, as DGX makes a font in pt
    const pointPixels = (points, sixteenths) => Math.floor((points * sixteenths) / 16 + 0.5);

    // what dgx_ui_tcl_program() says when no line of its CMakeLists does: the scale of points, and the needs of the fonts
    // the styles of its appearance, a text, name, but those known already
    const TCL_SCALE = { fit: [320, 240], fraction: true };
    function tclFontNeeds(look, from, known) {
        let styles = {};
        try {
            styles = JSON.parse(look ?? '{}')?.styles ?? {};
        } catch { /* an appearance that does not read: its fonts unknown */ }
        const fonts = Object.values(styles).flatMap((style) => (Array.isArray(style?.fonts) ? style.fonts : []))
            .map((variant) => (typeof variant === 'string' ? variant : variant && !variant.hand ? variant.font : null))
            .filter((font) => typeof font === 'string' && /^[A-Za-z_][A-Za-z0-9_]*$/.test(font) && !known.some((need) => need.name === font));
        return [...new Set(fonts)].map((font) => ({
            name: font, from: null, implied: from, folder: from.split('/CMakeLists.txt:')[0], size: TCL_FONT_SIZES[font] ?? 16, unit: 'pt', bits: 4,
            postscript: 'DejaVuSans', dgx: null, texts: [], pageTexts: [font], icons: [], letters: TCL_LETTERS, except: '', other: false, made: 'now', percent: null,
        }));
    }

    // what an example's lines say, its main/CMakeLists.txt after idf_component_register(): {look, scale, fontNeeds}; look
    // the file of its appearance, from main/, and scale the rule of its points, null none
    function exampleSays(files) {
        const { calls, fontNeeds, scale } = cmakeCalls('main/CMakeLists.txt', ['idf_component_register()', ...files.lines].join('\n'));
        const tcl = calls.find((one) => one.call === 'dgx_ui_tcl_program');
        const look = (tcl ? tcl.look : calls.find((one) => one.call === 'dgx_ui_appearance')?.file)?.replace(/^main\//, '') ?? null;
        if (!tcl) return { look, scale, fontNeeds };
        return { look, scale: scale ?? TCL_SCALE, fontNeeds: [...fontNeeds, ...tclFontNeeds(look && files.files[look], tcl.from, fontNeeds)] };
    }

    // the words of a need of DGX; a variable a dgx_ui_texts() set, the texts of the pages drawn in a font, as
    // PAGE_TEXTS and that font
    const PAGE_TEXTS = 'dgx_ui_texts:';
    // the variable of the font of the icons as ICONS_WORD; that of a dgx_ui_icons(), the icons the program writes, as
    // ICON_NAMES and their names
    const ICONS_WORD = 'dgx_ui_icons_font:', ICON_NAMES = 'dgx_ui_icons:';
    const needWords = (text, pageTexts, iconTexts = new Map()) =>
        cmakeWords(text.replace(/\$\{([A-Za-z_][A-Za-z0-9_]*)\}/g, (whole, name) =>
            (pageTexts.has(name) ? PAGE_TEXTS + pageTexts.get(name) : iconTexts.has(name) ? ICON_NAMES + iconTexts.get(name).join(',')
             : name === 'DGX_UI_ICONS_FONT' ? ICONS_WORD : whole)));

    // a need of a font, dgx_font_need() of DGX, by its words: {name, from, folder, size, unit, bits, postscript, dgx,
    // texts, pageTexts, letters, except, made}; pageTexts the fonts whose texts of the pages it takes; made 'now' when
    // the builder can make it at once (a face by its PostScript name, a size in pixels), else 'build', made by a build alone
    const NEED_WORDS = ['TEXTS', 'LETTERS', 'EXCEPT', 'SIZE', 'MONO', 'BITS', 'FAMILY', 'POSTSCRIPT', 'SOURCE', 'DGX', 'FILE', 'PATCH'];
    // the font of the icons dgx-ui brings: a face of its own for the builder, in a need the variable its
    // project_include.cmake sets, SOURCE ${DGX_UI_ICONS_FONT}; tools/dgx_ui_serve.py makes it of the file
    // the private use areas of Unicode, where the icons of a font lie
    const PRIVATE_USE = /^[\u{e000}-\u{f8ff}\u{f0000}-\u{ffffd}\u{100000}-\u{10fffd}]$/u;
    const ICONS_FACE = 'dgx-ui.icons', ICONS_SOURCE = '${DGX_UI_ICONS_FONT}', ICON_FAMILY = 'dgx-ui-icons';
    function fontNeedOf(words, directory, from) {
        const need = { name: words[0], from, folder: directory, size: null, unit: null, bits: 1, postscript: null, dgx: null, texts: [], pageTexts: [],
                       icons: [], letters: '', except: '', other: false };
        for (let k = 1; k < words.length; ++k) {
            const word = words[k], next = words[k + 1];
            if (word === 'TEXTS') {
                while (k + 1 < words.length && !NEED_WORDS.includes(words[k + 1])) {
                    if (words[++k].startsWith(PAGE_TEXTS)) need.pageTexts.push(words[k].slice(PAGE_TEXTS.length));
                    else if (words[k].startsWith(ICON_NAMES)) need.icons.push(...words[k].slice(ICON_NAMES.length).split(','));
                    else need.texts.push(joinPath(directory, words[k]));
                }
            } else if (word === 'LETTERS' || word === 'EXCEPT') {
                need[word.toLowerCase()] += next ?? '', ++k;
            } else if (word === 'SIZE') {
                const size = /^([0-9]+(?:\.[0-9]+)?)(pt|mm|px)?$/.exec(next ?? '');
                if (size) need.size = +size[1], need.unit = size[2] ?? 'pt';
                ++k;
            } else if (word === 'BITS') {
                need.bits = +next, ++k;
            } else if (word === 'POSTSCRIPT' || word === 'DGX') {
                need[word.toLowerCase()] = next ?? null, ++k;
            } else if (word === 'SOURCE' && next === ICONS_WORD) {
                need.postscript = ICONS_FACE, ++k;
            } else {
                need.other = true; // MONO, FAMILY, SOURCE, FILE, PATCH: the build's rules and files
                if (word !== 'MONO') ++k;
            }
        }
        need.texts = need.texts.filter((path) => path !== null);
        need.made = need.postscript && (need.unit === 'px' || need.unit === 'pt') && !need.other && [1, 2, 4].includes(need.bits) ? 'now' : 'build';
        return need;
    }

    // the characters a text gives a font, as DGX reads TEXTS: every string value of a JSON, any other file whole;
    // control and format characters none
    function lettersOfText(path, text) {
        const found = new Set();
        const take = (string) => {
            for (const c of string) if (!/[\u0000-\u001f\u007f-\u009f\u00ad\u200b-\u200f\u2028-\u202e\u2060-\u2064\ufeff]/.test(c)) found.add(c);
        };
        if (path.endsWith('.json')) {
            const walkValue = (value) => {
                if (typeof value === 'string') take(value);
                else if (Array.isArray(value)) value.forEach(walkValue);
                else if (value && typeof value === 'object') Object.values(value).forEach(walkValue);
            };
            try {
                walkValue(JSON.parse(text));
                return found;
            } catch {
                /* a JSON that does not read: its text whole */
            }
        }
        take(text);
        return found;
    }

    // ---- the size of a font: in the CMakeLists always pixels; counted of a percent of the screen, the percent said in a
    // comment at the end of the need's line, "# size: 31.25% of the width" ----

    const FONT_PX = [4, 1000];
    const SIZE_NOTE = /size: ([0-9]+(?:\.[0-9]+)?)% of the (width|height)\b/;
    const ONE_VALUE = ['LETTERS', 'EXCEPT', 'BITS', 'FAMILY', 'POSTSCRIPT', 'SOURCE', 'DGX', 'FILE', 'PATCH']; // the next word its value
    const sizeNote = (percent) => `size: ${percent.value}% of the ${percent.of}`;
    const pixelsOf = (percent, screen) => Math.floor((percent.value * screen[percent.of]) / 100 + 0.5);

    // the percent a comment says: {of: 'width' or 'height', value}; null for none
    function percentNoted(comment) {
        const said = SIZE_NOTE.exec(comment);
        return said ? { of: said[2], value: +said[1] } : null;
    }

    // the text of a CMakeLists, the size of a font's need in it changed: {text}, or {wrong}; every other character kept,
    // the comment at the end of the need's line but for what it says of the size. As tools/dgx_ui_serve.py sized_need()
    function sizedNeed(text, name, size, percent, unit = 'px') {
        const clean = cmakeWithoutComments(text), call = /(?<![A-Za-z0-9_])dgx_font_need[ \t]*\(/gi, found = [];
        for (let match; (match = call.exec(clean));) {
            const words = [], word = /\s+|"(?:[^"\\]|\\[^])*"|[^\s"()]+|([^])/y;
            word.lastIndex = match.index + match[0].length;
            let close = -1;
            for (let one; (one = word.exec(clean));) {
                if (one[1] === ')') close = one.index;
                if (one[1] !== undefined) break;
                if (one[0].trim()) words.push({ text: one[0], at: one.index });
            }
            if (close >= 0 && words[0]?.text === name) found.push({ words, close });
        }
        if (found.length !== 1) return { wrong: ['the needs of the font {0} in it: {1}; its size is changed by hand', name, found.length] };
        const { words, close } = found[0];
        let sized = null;
        for (let k = 1; k + 1 < words.length; ++k) {
            if (words[k].text === 'SIZE') sized = words[k + 1];
            if (words[k].text === 'SIZE' || ONE_VALUE.includes(words[k].text)) ++k;
        }
        if (!sized || !/^[0-9]+(\.[0-9]+)?(px|pt)$/.test(sized.text)) return { wrong: ['the need of the font {0} has no SIZE in pixels nor in points: its size is changed by hand', name] };
        const end = close + 1 + /^[^\r\n]*/.exec(text.slice(close + 1))[0].length;
        let rest = text.slice(close + 1, end);
        if (clean.slice(close + 1, end).trim()) {
            if (percent) return { wrong: ['after the need of the font {0} its line goes on: the size is changed by hand', name] };
        } else if (SIZE_NOTE.test(rest)) {
            rest = percent ? rest.replace(SIZE_NOTE, sizeNote(percent))
                           : rest.replace(new RegExp('(; ?)?' + SIZE_NOTE.source), '').replace(/[ \t]*#[ \t]*$/, '');
        } else if (percent) {
            rest = rest.trim() ? `${rest.trimEnd()}; ${sizeNote(percent)}` : `  # ${sizeNote(percent)}`;
        }
        return { text: text.slice(0, sized.at) + `${size}${unit}` + text.slice(sized.at + sized.text.length, close + 1) + rest + text.slice(end) };
    }

    // what is wrong with a size asked, or null; its percent of one of the screen's sides when it is counted of one; one
    // in points of the frame, pt, by its pixels on the screen shown too
    function sizeWrong(size, percent, unit = 'px', pixels = size) {
        let wrong = null;
        if (unit === 'pt') {
            if (percent || !Number.isInteger(size) || size < 1 || size > 1000) wrong = ['a font\'s size is 1 to 1000 points'];
            else if (!(Number.isInteger(pixels) && pixels >= FONT_PX[0] && pixels <= FONT_PX[1])) wrong = ['a font\'s size is 4 to 1000 pixels'];
            return wrong;
        }
        if (percent && !(percent.value >= 0.01 && percent.value <= 100)) wrong = ['a size of the screen is 0.01 to 100 percent'];
        else if (!Number.isInteger(size) || size < FONT_PX[0] || size > FONT_PX[1]) wrong = ['a font\'s size is 4 to 1000 pixels'];
        return wrong;
    }

    // ---- the texts of the pages drawn in a font, as tools/dgx_ui_texts.py takes them for the build ----

    // a JSON's object; null for a text that is none
    function objectOf(text) {
        try {
            const value = JSON.parse(text);
            return value && typeof value === 'object' && !Array.isArray(value) ? value : null;
        } catch {
            return null;
        }
    }

    // the fonts of an appearance's names file: the name, its C
    function fontsNamed(text) {
        const fonts = new Map();
        for (const line of (text ?? '').split(/\r?\n/)) {
            const words = line.split('#')[0].split(/\s+/).filter(Boolean);
            if (words.length >= 2 && words[0] === 'font') fonts.set(words[1], words[2] ?? `dgx_font_${words[1]}`);
        }
        return fonts;
    }

    // the styles of an appearance: the name, the needs of its fonts, null among them a font of other C
    function stylesFonts(look, named) {
        const styles = new Map(), said = look?.styles;
        if (!said || typeof said !== 'object' || Array.isArray(said)) return styles;
        for (const [name, style] of Object.entries(said)) {
            const needs = new Set();
            for (const variant of Array.isArray(style?.fonts) ? style.fonts : []) {
                const font = variant && typeof variant === 'object' ? variant.font : variant;
                if (typeof font === 'string') needs.add(/^&?dgx_font_([A-Za-z_][A-Za-z0-9_]*)$/.exec(named.get(font) ?? `dgx_font_${font}`)?.[1] ?? null);
            }
            styles.set(name, needs);
        }
        return styles;
    }

    // the texts of the pages, [{tree, styles}], that go to the font: those of its styles; those whose fonts are not known
    // here, of no appearance or of a style of the program's, to every font; every text to a font no style has
    function textsInFont(font, pages) {
        const used = pages.some(({ styles }) => [...styles.values()].some((needs) => needs.has(font))), texts = [];
        for (const { tree, styles } of pages) {
            const first = styles.keys().next().value;
            const walk = (node) => {
                if (!node || typeof node !== 'object' || Array.isArray(node)) return;
                if (typeof node.text === 'string') {
                    const needs = styles.get(typeof node.style === 'string' ? node.style : first);
                    if (!used || !needs || needs.has(font) || needs.has(null)) texts.push(node.text);
                }
                if (Array.isArray(node.children)) node.children.forEach(walk);
            };
            walk(tree);
        }
        return texts;
    }

    // a new font's need, by a host that writes any file of the project: its lines at the end of the component's
    // CMakeLists, the texts of the pages drawn in it taken when the component has pages, and dgx_fonts_files() where the
    // project calls it nowhere; as tools/dgx_ui_serve.py new_font() does it
    const textsCall = (one) => `dgx_ui_texts(${one.name}_texts ${one.name}${one.postscript === ICONS_FACE ? ' ICONS' : ''})`;
    // the icons the program writes, by their names: one.icons
    const iconsCall = (one) => `dgx_ui_icons(${one.name}_more ${one.icons.join(' ')})`;
    const fontCall = (one, pages) => {
        const texts = [...(pages ? [`\${${one.name}_texts}`] : []), ...(one.icons?.length ? [`\${${one.name}_more}`] : [])];
        return `dgx_font_need(${one.name} SIZE ${one.size}${one.unit ?? 'px'}${one.bits !== 1 ? ` BITS ${one.bits}` : ''} ` +
            `${one.postscript === ICONS_FACE ? `SOURCE ${ICONS_SOURCE}` : `POSTSCRIPT ${one.postscript}`}` +
            `${texts.length ? ` TEXTS ${texts.join(' ')}` : ''}${one.letters ? ` LETTERS "${one.letters}"` : ''})`;
    };
    const withSizeNote = (call, percent) => (percent ? `${call}  # ${sizeNote(percent)}` : call);
    async function addFontByFiles(host, one, filesCalled) {
        const lists = `${one.folder}/CMakeLists.txt`;
        const listed = textOf(await host.read(lists));
        if (listed === null || !REGISTER.test(cmakeWithoutComments(listed))) throw new Error(`${lists}: not a component's, no idf_component_register()`);
        const call = fontCall(one, one.pages), end = listed.includes('\r\n') ? '\r\n' : '\n';
        const needed = [...(one.pages ? [textsCall(one)] : []), ...(one.icons?.length ? [iconsCall(one)] : []), withSizeNote(call, one.percent)];
        const lines = [...needed, ...(filesCalled ? [] : ['dgx_fonts_files()'])];
        const after = listed + (listed === '' || listed.endsWith('\n') ? '' : end) + lines.map((line) => line + end).join('');
        await host.write(lists, after);
        return { from: `${lists}:${after.split('\n').length - 1 - lines.length + needed.length}`, call, files: !filesCalled };
    }

    // a file of pictures' needs begun by the files of a host that writes in place, as tools/dgx_ui_serve.py new_images()
    async function addImagesByFiles(host, { folder }) {
        const lists = `${folder}/CMakeLists.txt`, path = `${folder}/images.txt`, call = 'dgx_image_needs_file(images.txt)';
        const listed = textOf(await host.read(lists));
        if (listed === null || !REGISTER.test(cmakeWithoutComments(listed))) throw new Error(`${lists}: not a component's, no idf_component_register()`);
        if ((await host.read(path)) !== null) throw new Error(`${path}: a file there already`);
        const end = listed.includes('\r\n') ? '\r\n' : '\n';
        const after = listed + (listed === '' || listed.endsWith('\n') ? '' : end) + call + end;
        await host.write(path, '');
        await host.write(lists, after);
        return { path, from: `${lists}:${after.split('\n').length - 1}`, call };
    }

    // a font taken out by the files of a host that writes in place: its need's line and its texts' line, as
    // tools/dgx_ui_serve.py remove_font() takes them out
    async function removeFontByFiles(host, { lists, name }) {
        const listed = textOf(await host.read(lists));
        if (listed === null) throw new Error(`${lists}: no such file`);
        const rows = listed.split('\n'), clean = cmakeWithoutComments(listed).split('\n');
        const need = new RegExp(`^[ \\t]*dgx_font_need[ \\t]*\\([ \\t]*${name}[ \\t)][^)]*\\)[ \\t]*\\r?$`, 'i');
        const texts = new RegExp(`^[ \\t]*dgx_ui_texts[ \\t]*\\([ \\t]*${name}_texts[ \\t]+${name}(?:[ \\t]+ICONS)?[ \\t]*\\)[ \\t]*\\r?$`, 'i');
        const at = clean.flatMap((row, k) => (need.test(row) ? [k] : []));
        const mentioned = clean.filter((row) => new RegExp(`dgx_font_need[ \\t]*\\([ \\t]*${name}\\b`, 'i').test(row)).length;
        if (at.length !== 1 || mentioned !== 1) throw new Error(`${lists}: the need of the font ${name} is not one line of its own: taken out by hand`);
        const icons = new RegExp(`^[ \\t]*dgx_ui_icons[ \\t]*\\([ \\t]*${name}_more[ \\t][^)]*\\)[ \\t]*\\r?$`, 'i');
        const gone = new Set([at[0], ...clean.flatMap((row, k) => (texts.test(row) || icons.test(row) ? [k] : []))]);
        await host.write(lists, rows.filter((_, k) => !gone.has(k)).join('\n'));
        return { from: `${lists}:${at[0] + 1 - [...gone].filter((k) => k < at[0]).length}` };
    }

    // a new appearance by a host that writes any file of the project: its file, where none is; dgx_ui_appearance() before
    // the line of the page's call and APPEARANCE at the end of the call; as tools/dgx_ui_serve.py new_appearance() does it
    async function addAppearanceByFiles(host, { folder, page, name, text }) {
        const lists = `${folder}/CMakeLists.txt`, path = `${folder}/${name}.json`;
        const listed = textOf(await host.read(lists));
        if (listed === null || !REGISTER.test(cmakeWithoutComments(listed))) throw new Error(`${lists}: not a component's, no idf_component_register()`);
        if ((await host.read(path)) !== null) throw new Error(`${path}: a file there already`);
        const clean = cmakeWithoutComments(listed), tree = /(?<![A-Za-z0-9_])dgx_ui_tree[ \t]*\(/gi, found = [];
        for (let match; (match = tree.exec(clean));) {
            const close = clean.indexOf(')', match.index), words = close < 0 ? null : cmakeWords(clean.slice(match.index + match[0].length, close));
            if (words?.[0] === page) found.push({ match, close, words });
        }
        if (found.length !== 1) throw new Error(`${lists}: ${found.length} calls dgx_ui_tree(${page} ...): the page's line is changed by hand`);
        const { match, close, words } = found[0];
        if (clean.slice(match.index, close).includes('\n')) throw new Error(`${lists}: the call dgx_ui_tree(${page} ...) is not of one line: changed by hand`);
        if (words.includes('APPEARANCE')) throw new Error(`${lists}: the page has an appearance already`);
        const line = clean.slice(0, match.index).split('\n').length, end = listed.includes('\r\n') ? '\r\n' : '\n';
        const changed = listed.slice(0, close) + ` APPEARANCE ${name}.json` + listed.slice(close);
        const rows = changed.split('\n');
        rows.splice(line - 1, 0, `dgx_ui_appearance(${name}.json)${end === '\r\n' ? '\r' : ''}`);
        await host.write(path, text);
        await host.write(lists, rows.join('\n'));
        return { path, from: `${lists}:${line}`, page_from: `${lists}:${line + 1}`, call: rows[line].trim() };
    }

    // a names file begun by the files of a host that writes in place, as tools/dgx_ui_serve.py new_names() writes it
    async function addNamesByFiles(host, { folder, page, name, text }) {
        const lists = `${folder}/CMakeLists.txt`, path = `${folder}/${name}.txt`;
        const listed = textOf(await host.read(lists));
        if (listed === null || !REGISTER.test(cmakeWithoutComments(listed))) throw new Error(`${lists}: not a component's, no idf_component_register()`);
        if ((await host.read(path)) !== null) throw new Error(`${path}: a file there already`);
        const clean = cmakeWithoutComments(listed), tree = /(?<![A-Za-z0-9_])dgx_ui_tree[ \t]*\(/gi, found = [];
        for (let match; (match = tree.exec(clean));) {
            const close = clean.indexOf(')', match.index), words = close < 0 ? null : cmakeWords(clean.slice(match.index + match[0].length, close));
            if (words?.[0] === page) found.push({ match, close, words });
        }
        if (found.length !== 1) throw new Error(`${lists}: ${found.length} calls dgx_ui_tree(${page} ...): the page's line is changed by hand`);
        const { match, close, words } = found[0];
        if (clean.slice(match.index, close).includes('\n')) throw new Error(`${lists}: the call dgx_ui_tree(${page} ...) is not of one line: changed by hand`);
        if (words.includes('NAMES')) throw new Error(`${lists}: the page has a names file already`);
        const keyword = /(?<=\s)APPEARANCE(?=\s)/.exec(clean.slice(match.index, close));
        const at = keyword ? match.index + keyword.index : close;
        const changed = listed.slice(0, at) + (keyword ? `NAMES ${name}.txt ` : ` NAMES ${name}.txt`) + listed.slice(at);
        const line = clean.slice(0, match.index).split('\n').length;
        await host.write(path, text);
        await host.write(lists, changed);
        return { path, from: `${lists}:${line}`, call: changed.split('\n')[line - 1].trim() };
    }

    // ---- the project ----

    async function walk(host, directory, found, budget) {
        const entries = (await host.list(directory)) ?? [];
        for (const entry of entries) {
            if (--budget.left <= 0) return;
            const path = directory ? `${directory}/${entry.name}` : entry.name;
            if (entry.directory) {
                const entered = !SKIPPED.has(entry.name) && !entry.name.startsWith('build') && path.split('/').length < WALK_DEPTH;
                if (entered) await walk(host, path, found, budget);
            } else if (entry.name.endsWith('.json')) {
                found.push(path);
            }
        }
    }

    // the panel of the board a build is of: the configuration showing the display (the build's sdkconfig, else the
    // project's sdkconfig.<BOARD> where a preset of boards keeps it), the display's names of boards first, then the
    // computer's; else the board's entry of jef-sure/boards, local or of the catalog; null when none says it
    async function boardScreen(host, board, binaryDir) {
        const configs = [binaryDir ? `${binaryDir}/sdkconfig` : null, board && /^[a-z0-9_]+$/.test(board) ? `sdkconfig.${board}` : null];
        for (const file of configs.filter((one) => one)) {
            const config = textOf(await host.read(file));
            if (!config) continue;
            for (const kind of ['DISPLAY', 'HOST']) {
                const value = (name) => +(config.match(new RegExp(`^CONFIG_BOARD_${kind}_${name}=([0-9]+)$`, 'm'))?.[1] ?? NaN);
                const depth = DEPTHS.includes(value('COLOR_BITS')) ? value('COLOR_BITS') : 16;
                if (value('WIDTH') > 0 && value('HEIGHT') > 0) return { width: value('WIDTH'), height: value('HEIGHT'), depth, from: file };
            }
        }
        if (!board || !/^[a-z0-9_]+$/.test(board)) return null;
        const entries = [`components/local-boards/boards/${board}/board.json`,
                         `managed_components/jef-sure__boards/catalog/boards/${board}/board.json`];
        for (const file of entries) {
            let entry = null;
            try {
                entry = JSON.parse(textOf(await host.read(file)) ?? 'null');
            } catch {
                continue;
            }
            for (const device of Object.values(entry?.devices ?? {})) {
                const panel = device?.config?.panel;
                const depth = DEPTHS.includes(device.config.depth_bits) ? device.config.depth_bits : 16;
                if (Number.isInteger(panel?.width) && Number.isInteger(panel?.height))
                    return { width: panel.width, height: panel.height, depth, from: file };
            }
        }
        return null;
    }

    // jef-sure/boards in the project, by what the host reads: its copy in managed_components/, a board of the project's
    // own in components/local-boards, or a BOARD in the preset. The copy, when it has tools/boards_mcp.py; null none
    async function boardsOf(host, board) {
        const named = async (folder, name) => ((await host.list(folder)) ?? []).some((entry) => entry.name === name);
        const copy = 'managed_components/jef-sure__boards';
        if (await named('managed_components', 'jef-sure__boards')) return { copy: (await named(`${copy}/tools`, 'boards_mcp.py')) ? copy : null };
        if (board || (await named('components', 'local-boards'))) return { copy: null };
        return null;
    }

    // what the project is: its pages, names files and appearances by its CMakeLists, the other descriptions found, the
    // calls not understood, the directories of fonts and the board of its preset
    async function readProject(host) {
        const project = { name: host.name, pages: [], namesFiles: [], appearances: [], notUnderstood: [], fontDirs: [], fontDir: null, board: null,
                          boardScreen: null, notes: [], needsFiles: [], imageDirs: [], imageDir: null, components: [],
                          fontNeeds: [], fontsFiles: false, scale: null };
        const lists = ['CMakeLists.txt', 'main/CMakeLists.txt'];
        for (const entry of (await host.list('components')) ?? []) if (entry.directory) lists.push(`components/${entry.name}/CMakeLists.txt`);
        const calls = [];
        for (const file of lists) {
            const text = textOf(await host.read(file));
            if (text === null) continue;
            // the folders a new page may go into: of a component's CMakeLists
            const folder = file.slice(0, -'/CMakeLists.txt'.length);
            if (PAGE_FOLDER.test(folder) && REGISTER.test(cmakeWithoutComments(text))) project.components.push(folder);
            const said = cmakeCalls(file, text);
            calls.push(...said.calls), project.notUnderstood.push(...said.notUnderstood);
            project.fontNeeds.push(...said.fontNeeds), project.fontsFiles ||= said.fontsFiles;
            if (said.scale) project.scale ??= said.scale;
        }
        for (const call of calls.filter((one) => one.call === 'dgx_ui_appearance')) {
            if (!project.appearances.some((one) => one.path === call.file))
                project.appearances.push({ path: call.file, names: call.names ?? null, from: call.from, prefix: call.prefix ?? null });
        }
        // a program in Tcl: its appearance, LOOK's or the one dgx-ui brings; its pages on it, their script the line's
        for (const call of calls.filter((one) => one.call === 'dgx_ui_tcl_program')) {
            let look = call.look;
            for (const path of look ? [] : BROUGHT_LOOKS) {
                if ((await host.read(path)) === null) continue;
                look = path;
                break;
            }
            if (look && !project.appearances.some((one) => one.path === look))
                project.appearances.push({ path: look, names: null, from: call.from, prefix: null, brought: !call.look });
            for (const page of call.pages)
                if (!project.pages.some((one) => one.path === page)) project.pages.push({ path: page, names: null, appearance: look ?? null, from: call.from, script: call.file });
            // its scale of points and its fonts, when the CMakeLists says none of them
            project.scale ??= TCL_SCALE;
            project.fontNeeds.push(...tclFontNeeds(look ? textOf(await host.read(look)) : null, call.from, project.fontNeeds));
        }
        for (const call of calls.filter((one) => one.call === 'dgx_image_needs_file'))
            if (!project.needsFiles.includes(call.file)) project.needsFiles.push(call.file);
        for (const call of calls.filter((one) => one.call === 'dgx_ui_names'))
            project.namesFiles.push({ path: call.file, appearance: call.appearance ?? null, from: call.from });
        for (const call of calls.filter((one) => one.call === 'dgx_ui_tree')) {
            if (project.pages.some((page) => page.path === call.file)) continue; // one page however many trees are made of it
            project.pages.push({ path: call.file, names: call.names ?? null, appearance: call.appearance ?? null, from: call.from });
        }
        // the other descriptions: pages a program loads at run time
        const found = [], budget = { left: WALK_ENTRIES };
        await walk(host, '', found, budget);
        const known = new Set([...project.pages.map((page) => page.path), ...project.appearances.map((one) => one.path)]);
        const lone = project.namesFiles.length === 1 ? project.namesFiles[0] : null;
        for (const path of found.sort()) {
            if (known.has(path)) continue;
            // one that does not read is a page still when its text holds both keys: it is there to be mended; an appearance
            // loaded at run time holds "colors" where a page holds "tree"
            const data = await host.read(path);
            if (data === null) continue; // a file the host does not give, as the server gives none it does not read: not the builder's
            const said = read(data), text = said.ok ? null : decoder.decode(data);
            const has = (key) => (said.ok ? !!valueOf(said.doc, 'dgx-ui') && !!valueOf(said.doc, key) : new RegExp(`"dgx-ui"[^]*"${key}"`).test(text));
            const page = has('tree');
            if (!page && has('colors')) project.appearances.push({ path, names: null, from: null, prefix: null });
            if (!page) continue;
            project.pages.push({ path, names: lone?.path ?? null, appearance: lone?.appearance ?? null, from: null });
        }
        // the fonts: the index DGX writes, in build/dgx_fonts/ or in a board's build/<board>/dgx_fonts/
        for (const entry of (await host.list('build')) ?? []) {
            if (!entry.directory) continue;
            const dir = entry.name === 'dgx_fonts' ? 'build/dgx_fonts' : `build/${entry.name}/dgx_fonts`;
            if ((await host.read(`${dir}/${FONTS_INDEX}`)) !== null) project.fontDirs.push({ dir, board: entry.name === 'dgx_fonts' ? null : entry.name });
            const images = entry.name === 'dgx_images' ? 'build/dgx_images' : `build/${entry.name}/dgx_images`;
            if ((await host.read(`${images}/${IMAGES_INDEX}`)) !== null) project.imageDirs.push({ dir: images, board: entry.name === 'dgx_images' ? null : entry.name });
        }
        let preset = null;
        try {
            const presets = JSON.parse(textOf(await host.read('CMakePresets.json')) ?? 'null');
            preset = presets?.configurePresets?.find((one) => one?.name === 'default') ?? null;
        } catch {
            project.notes.push({ text: 'CMakePresets.json: not JSON, its board not read', values: [] });
        }
        const binaryDir = typeof preset?.binaryDir === 'string' ? preset.binaryDir.replace(/^\$\{sourceDir\}\//, '') : null;
        project.board = typeof preset?.cacheVariables?.BOARD === 'string' ? preset.cacheVariables.BOARD : null;
        const ofPreset = project.fontDirs.find((one) => binaryDir && one.dir === `${binaryDir}/dgx_fonts`);
        project.fontDir = (ofPreset ?? project.fontDirs[0])?.dir ?? null;
        // the pictures DGX made: of the fonts' build when it made them too, else the preset's, else the first
        const imagesOf = (dir) => dir && project.imageDirs.find((one) => one.dir === dir.replace(/dgx_fonts$/, 'dgx_images'));
        project.imageDir = (imagesOf(project.fontDir) ?? project.imageDirs.find((one) => binaryDir && one.dir === `${binaryDir}/dgx_images`) ??
                            project.imageDirs[0])?.dir ?? null;
        if (project.fontDirs.length > 1 && !ofPreset)
            project.notes.push({ text: 'fonts of several builds: {0} taken, another may be chosen', values: [project.fontDir] });
        if (project.board) project.boardScreen = await boardScreen(host, project.board, binaryDir);
        project.boards = await boardsOf(host, project.board);
        return project;
    }

    // a file as the store holds it: the text as saved and as edited; one not well-formed UTF-8 shown with its bytes
    // replaced, where they are not, until it is edited
    function fileState(bytes, kind) {
        if (bytes === null) return { saved: null, text: '', missing: true, illFormed: null, formed: true, byBuilder: false };
        const bad = illFormedAt(bytes);
        const text = decoder.decode(bytes);
        const state = { saved: text, text, missing: false, illFormed: null, formed: true, byBuilder: false };
        if (bad >= 0) state.illFormed = { byte: bad, at: decoder.decode(bytes.subarray(0, bad)).length };
        else if (kind) {
            const said = read(text);
            state.formed = !said.ok || (kind === 'appearance' ? appearance.write(said.doc) : write(said.doc)).text === text;
        }
        return state;
    }

    const validScreen = (screen) => screen && [screen.width, screen.height].every((n) => Number.isInteger(n) && n >= 1 && n <= 4096) &&
                                    DEPTHS.includes(screen.depth) && Number.isInteger(screen.unit) && screen.unit >= 1 && screen.unit <= 16;

    const store = Pinia.defineStore('dgx-ui-builder', {
        state: () => ({
            ready: false,
            agentAllowed: true, // false: a page that mounts the builder has its own agent, none is started here
            boardsLine: true, // false: a page that mounts the builder is boards', the line that points to it not shown
            dialog: true, // false: the agent's dialog is the page's that mounts the builder, the builder's own not shown
            languageSelector: true, // false: the language is the page's that mounts the builder, given by its setLanguage()
            failed: null, // the module could not start: its words
            language: 'en',
            screens: SCREENS,
            screen: { ...SCREENS[0] },
            zoom: 2,
            zoomChosen: false, // the person chose the zoom: kept; else fitted to the room the panel has (fitZoom())
            project: null,
            files: {}, // path: fileState()
            current: null, // the path of the page open
            version: 0, // a change of the document, which is held raw
            readError: null, // the page's text not read: {at, byte, why}
            verdicts: { names: null, fonts: [], pictures: [], appearance: null, page: null },
            fontsBusy: false, // the fonts being made: a making runs at a time (makeFonts())
            fontsNow: {}, // a need's name: {state: 'making' | 'made' | 'build' | 'refused', said}, the fonts the builder makes at once
            faces: null, // the faces of the computer, [{postscript, family, style}], asked when a font is added
            icons: null, // the icons of the font dgx-ui brings, [[name, code]], asked when an icon is chosen; [] for none
            drawKinds: {}, // a draw of the library: the kinds it draws
            fontAsk: null, // a font asked for a style: {n, appearance, style, index, insert}, given it once added
            openError: null, // why the last opening of a project failed, shown where no project is; null: none
            // a picture being imported: {files: [{name, bytes}], colors, transparent, name, bits, reduce, dither, ink, background,
            // made: its bytes as DGX made them, or null; said: why not made; given: the preview has it}
            importing: null,
            refusedPath: null, // the widget the page's verdict stops in
            selection: [],
            shown: null, // the preview's shown(): '' the page, a name a page opened over it, null none
            box: null, // the selection's box on the panel
            notes: [],
            events: [],
            view: 'page', // the canvas; 'text' the texts
            text: 'page', // the text shown in the view of texts: page, names or appearance
            cursor: null, // where the view of texts puts its cursor: {text, at} in UTF-16 units
            asking: null, // a save waiting for a word: {paths, all}
            reformatted: {}, // the files a save was said to write in the builder's form
            said: [], // what the last action says: [{text, values, wrong}]
            trying: false, // the finger works the page, not the selection
            wakeAt: 0,
            drawn: 0,
            shownValues: {}, // a value of the names for the panel alone, as if the program wrote it: {name: number}; never saved
            tables: {}, // the names of the tables the page is read on, as the module gives them
            tab: 'properties', // the pane beside the panel: the properties of the widget selected, or the appearance's forms
            pick: [], // the entry of the appearance in its form: [section, name]
            namesPick: [], // the line of the names file in its form: [table, name]
            namesMissing: [], // the names the page uses that its names file has not, as the module gives them
            agent: false, // an agent beside the builder: its dialog shown
            agentMessages: [], // the dialog: {from: 'person' | 'agent', text}
            pendingCount: 0, // the pictures' PNG files waiting for a save in raw.pending: their count, which a getter can watch
            lastWrite: null, // the last write of a form to the disk, the server's journal's: {id, said}, taken back by undoWrite()
            proposal: null, // a form the agent filled: {n, kind: 'page' | 'font' | 'appearance', values, why}; the person presses its button
            palette: false, // the kinds to add, shown at once
            sampling: null, // the page drawn in the font the form says: {face, size}; null, in the page's own fonts
            importFor: null, // the widget a PNG is imported for, by its path: given the picture when it is taken
            choosing: false, // the gallery open by New page in a project that has pages; with none it is open by itself
            newPageName: 'home', newPageFolder: 'main', // the empty page of the gallery: its name and its component
            thumbsDrawn: 0, // the pictures of the gallery drawn so far, in raw.thumbs by the example's key
            examples: null, // the pool of examples, [{key, name, say, code, needs, least, pages}]; null: a host with none
            example: null, // the example on the panel, not written: its about, files, lines, main, page, look
            startRefused: [], // the files of the person's that keep the example looked at from being started
            code: null, // the program's files: {main: {path, state}, sources: [{path, whose}]}; null: a host that says none
            lacks: [], // the names of the open page that its own source lacks, which the person adds
            scriptHash: null, // the hash of the script of a page of Tcl as it was read for its lacks
            pasteText: null, // the main source of the last start, to paste: the person's main source runs no page of the builder's
            fontForm: null, // Add a font open in place of the pane beside the panel: {name, postscript, size: {value, unit}, bits, letters, filter}
            agentWhys: [], // the whys of the agent's edits, the last ten: said at the foot where the dialog is the hosting page's
            appearanceError: null, // the appearance's text not read: {at, byte, why}
            appearanceAt: null, // the entry the appearance's verdict stops in: [section, name]
            raw: Vue.markRaw({ preview: null, host: null, doc: null, spans: [], histories: new Map(), links: new Map(), linkCount: 0, format: null,
                               preferences: null, look: null, lookSpans: [], lookFormat: null, namesFormat: null, agentLink: null,
                               pending: {}, pixelsOf: null }),
        }),

        getters: {
            format: (state) => state.raw.format,
            page: (state) => state.project?.pages.find((page) => page.path === state.current) ?? null,
            // the names a style's variant may give: the fonts of the module and those the project's needs make
            fontNames: (state) => [...new Set([...(state.project?.fontNeeds ?? []).map((need) => need.name), ...(state.raw.lookFormat?.fonts ?? [])])],
            // whether a font can be added (a host that writes in place, or the server's), and made at once (the server's)
            canSizeFont: (state) => !!state.raw.host && (!!state.raw.host.sizeFont || (!!state.raw.host.inPlace && !state.raw.host.addFont)),
            canAddFont: (state) => !!state.project?.components.length && !!state.raw.host && (!!state.raw.host.addFont || !!state.raw.host.inPlace),
            canMakeFonts: (state) => typeof state.raw.host?.makeFonts === 'function' && state.raw.host.makesFonts !== false,
            // the gallery stands in place of the panel: a project of no page, or New page pressed; not while an example is looked at
            gallery() {
                return !!this.project && (this.choosing || !this.project.pages.length) && !this.example;
            },
            // the names the open page uses that the program must define, by the rule: every function told of events but the
            // library's actions, every function given messages, every value
            programNames() {
                this.version;
                const tables = this.tables ?? {}, names = [];
                if (this.page?.script) { // a page of a program in Tcl: its procedures and variables, the script's
                    for (const table of ['on_event', 'value'])
                        for (const name of Array.isArray(tables[table]) ? tables[table] : [])
                            if (/^[A-Za-z_][A-Za-z0-9_]*$/.test(name) && !(table === 'on_event' && ['back', 'page', 'command'].includes(name))) names.push({ table, name });
                    return names;
                }
                for (const table of ['on_event', 'take', 'value'])
                    for (const name of Array.isArray(tables[table]) ? tables[table] : [])
                        if (/^[A-Za-z_][A-Za-z0-9_]*$/.test(name) && !(table === 'on_event' && ['back', 'page', 'command'].includes(name))) names.push({ table, name });
                // a look the page names by the rule that is neither the library's nor its appearance's: the program's own
                if (this.page && !this.page.names) {
                    const library = this.raw.namesFormat?.bare?.look ?? [], made = this.page.appearance && this.files[this.page.appearance];
                    let theirs = [];
                    try { theirs = made && !made.missing ? Object.keys(JSON.parse(made.text).looks ?? {}) : []; } catch { /* an appearance not read: its looks unknown */ }
                    for (const name of Array.isArray(tables.look) ? tables.look : [])
                        if (/^[A-Za-z_][A-Za-z0-9_]*$/.test(name) && !library.includes(name) && !theirs.includes(name) && !names.some((one) => one.name === name))
                            names.push({ table: 'look', name });
                }
                return names;
            },
            // the source of the open page's own part, <folder>/<page>.c, and whose it is: {path, whose: 'ours' | 'yours' | null}
            pageSource() {
                const folder = this.page?.from?.split('/CMakeLists.txt:')[0];
                if (!folder || !this.current) return null;
                if (this.page.script) return { path: this.page.script, folder, whose: 'script', tcl: true };
                const path = `${folder}/${this.current.split('/').pop().replace(/\.json$/, '')}.c`;
                return { path, folder, whose: this.code?.sources.find((one) => one.path === path)?.whose ?? null };
            },
            // the open page is drawn on the appearance dgx-ui brings, which the builder reads and does not edit
            lookBrought() {
                return !!this.project?.appearances.find((one) => one.path === this.page?.appearance)?.brought;
            },
            // what the script lacks can be added: a host that adds it, the server's
            canAddToScript() {
                return typeof this.raw.host?.scriptAdd === 'function' && !!this.scriptHash;
            },
            // what the person adds by hand: the stubs the page's source lacks, and the main source's lines to paste
            handWork() {
                return (this.pageSource?.whose !== 'ours' ? this.lacks.length : 0) + (this.pasteText ? 1 : 0);
            },
            // the text of a page's own source as Make main/<page>.c writes it: its made header, and a stub of each name
            programText() {
                const page = this.current?.split('/').pop().replace(/\.json$/, '') ?? '';
                return `#include "${page}.h" /* made from ${page}.json: declares what the page names of the program's */\n` +
                    (this.programNames.some((one) => one.table === 'look') ? '#include "dgx_ui_paint.h"\n' : '') + '\n' +
                    this.programNames.map((one) => dgxUiStub(one.table, one.name)).join('\n');
            },
            // the stubs the page's source lacks, as the person adds them
            lacksText() {
                if (this.pageSource?.tcl) return this.programNames.filter((one) => this.lacks.includes(one.name)).map((one) => dgxUiTclStub(one.table, one.name)).join('');
                return this.programNames.filter((one) => this.lacks.includes(one.name)).map((one) => dgxUiStub(one.table, one.name)).join('\n');
            },
            // whether the example looked at can be started: a host that starts one, and a screen it was made for
            canStart() {
                const least = this.example?.least;
                return typeof this.raw.host?.startExample === 'function' && !!this.example &&
                    (!Array.isArray(least) || (this.screen.width >= least[0] && this.screen.height >= least[1]));
            },
            // what starting from the example looked at writes, a row a file: {path, what}, what one of page, look, code, file,
            // picture, lists, main; the main source's row says whose it is
            startPlan() {
                const one = this.example;
                if (!one) return [];
                const folder = this.startFolder();
                const rows = Object.keys(one.files).map((rel) => ({ path: `${folder}/${rel}`, what: rel === one.page ? 'page' : rel === one.look ? 'look'
                    : rel.endsWith('.c') ? 'code' : 'file' }));
                rows.push(...Object.keys(one.binary ?? {}).map((rel) => ({ path: `${folder}/${rel}`, what: 'picture' })));
                if (!this.project?.boards) rows.push({ path: `${folder}/display.c`, what: 'display' });
                rows.push({ path: `${folder}/CMakeLists.txt`, what: 'lists', count: one.lines.length });
                const main = this.code?.main;
                rows.push({ path: main?.path ?? `${folder}/main.c`, what: 'main', state: main?.state ?? 'none' });
                return rows;
            },
            // whether the last write of a form can be taken back: the server's journal holds it
            canUndoWrite: (state) => !!state.lastWrite && typeof state.raw.host?.undo === 'function',
            // whether the page open may be given an appearance: made by a call, of a component, with none
            canAddAppearance() {
                const page = this.page;
                return !!page?.from && !page.appearance && !!this.canAddPage && this.project.components.some((one) => page.from.startsWith(`${one}/CMakeLists.txt:`));
            },
            // whether the page open may be given a names file: made by a call, of a component, with none
            canAddNames() {
                const page = this.page;
                return !!page?.from && !page.names && !!this.canAddPage && this.project.components.some((one) => page.from.startsWith(`${one}/CMakeLists.txt:`));
            },
            // whether New page can make a page: a host that writes in place, or the server's, and a component to put it in
            canAddPage: (state) => !!state.project?.components.length && !!state.raw.host && (!!state.raw.host.addPage || !!state.raw.host.inPlace),
            holding: (state) => state.raw.format?.keys.find((entry) => entry.key === 'children')?.kinds ?? [],
            dirty: (state) => Object.keys(state.files).filter((path) => state.files[path].text !== (state.files[path].saved ?? '')),
            // every file not saved: a text edited, and a picture's PNG imported and not yet written
            dirtyPaths() {
                this.pendingCount;
                return [...new Set([...this.dirty, ...Object.keys(this.raw.pending)])];
            },
            tree() {
                this.version;
                if (!this.raw.doc) return [];
                return widgets(this.raw.doc).map(({ path, widget }) => ({
                    path, key: path.join('.'), depth: path.length, kind: kindOf(widget),
                    id: stringOf(valueOf(widget, 'id')), text: stringOf(valueOf(widget, 'text')),
                }));
            },
            // the widgets that draw nothing yet, of a kind that may: where the last layout put each, the width of its parent,
            // and what it lacks; laid again only when the page or the screen changed, not at every paint
            standIns() {
                const version = this.version, screen = this.screen, preview = this.raw.preview, doc = this.raw.doc;
                this.drawn;
                const key = `${version}|${screen.width}x${screen.height}`, kept = this.raw.standIns;
                if (kept?.key === key) return kept.list;
                if (!doc || !preview || this.raw.laid !== key || this.verdicts.page?.code !== 0 || this.shown !== '') return [];
                const all = widgets(doc);
                if (preview.count() !== all.length) return [];
                const list = [];
                all.forEach(({ path, widget }, i) => {
                    const kind = kindOf(widget);
                    if (!STAND_INS.includes(kind) || !path.length) return;
                    const box = preview.widget(i);
                    if (!box || (box.w > 0 && box.h > 0)) return;
                    // what it lacks: its picture, its children, its look (STAND_IN_WORDS of app.js)
                    const why = kind === 'picture' ? (valueOf(widget, 'picture') ? null : 'picture')
                        : kind === 'box' ? (valueOf(widget, 'children')?.items?.length ? null : 'children')
                        : stringOf(valueOf(widget, 'look')) ? null : 'look';
                    if (!why) return;
                    const parent = preview.widget(indexOf(doc, path.slice(0, -1)));
                    list.push({ path, key: path.join('.'), kind, why, x: box.x, y: box.y, width: Math.max(box.w, parent?.w ?? 0) - (box.x - (parent?.x ?? 0)) });
                });
                this.raw.standIns = { key, list };
                return list;
            },
            // the flags of the box the selected widget is in: its column or row decides which way at places it
            parentFlags() {
                this.version;
                if (!this.raw.doc || !this.selection.length) return [];
                const parent = widgetAt(this.raw.doc, this.selection.slice(0, -1));
                const flags = parent ? valueOf(parent, 'flags') : null;
                return flags?.t === 'array' ? flags.items.filter((node) => node.t === 'string').map((node) => node.value) : [];
            },
            selected() {
                this.version;
                return this.raw.doc ? widgetAt(this.raw.doc, this.selection) ?? null : null;
            },
            // the draw of a look by its name: one of the appearance's, else a look of the library, whose name its draw has
            drawOf() {
                this.version;
                const own = this.look ? description.valueOf(this.look, 'looks') : null;
                return (name) => {
                    const look = own?.t === 'object' ? own.entries.find(([key]) => key.value === name)?.[1] : null;
                    const draw = look?.t === 'object' ? description.valueOf(look, 'draw') : null;
                    return draw?.t === 'string' ? draw.value : this.drawKinds[name] ? name : null;
                };
            },
            // whether the look of the selected widget draws a mark: a ring scale's or a dial's
            drawsMark() {
                return ['ring', 'ring_dial'].includes(this.drawOf(this.fields.find((one) => one.key === 'look')?.value));
            },
            // the properties of the selected widget: every key the format gives its kind, in the order a save writes them,
            // then the keys it holds that its kind takes not
            fields() {
                this.version;
                const widget = this.selected, format = this.raw.format;
                if (!widget || !format) return [];
                const kind = kindOf(widget);
                const present = new Map(widget.entries.map(([key, value]) => [key.value, value]));
                // a key a kind takes only with flags beside it (a box's offset and step: a scrolling box's) offered with them
                const flags = shown(present.get('flags'));
                // a kind no kind of the format: its kind still chosen in its select, to be put right
                const ofKind = format.keys.filter((entry) => entry.key !== 'children' && (entry.kinds.includes(kind) || (entry.key === 'kind' && !format.kinds.includes(kind))) &&
                                                  (entry.kind_flags?.[kind] ?? []).every((flag) => Array.isArray(flags) && flags.includes(flag)));
                ofKind.sort((a, b) => description.WIDGET_ORDER.indexOf(a.key) - description.WIDGET_ORDER.indexOf(b.key));
                const fields = ofKind.map((entry) => ({ key: entry.key, entry, kind, present: present.has(entry.key), value: shown(present.get(entry.key)),
                                                       raw: present.get(entry.key) }));
                const taken = new Set(ofKind.map((entry) => entry.key).concat('children'));
                for (const [key, value] of present) {
                    if (!taken.has(key)) fields.push({ key, entry: null, present: true, value: shown(value), raw: value });
                }
                return fields;
            },
            // the file an undo goes to: the text shown, the appearance while its forms are open, else the page
            undoPath() {
                if (this.view === 'text') return this.textPath;
                if (this.tab === 'appearance' && this.page?.appearance) return this.page.appearance;
                return this.tab === 'names' && this.page?.names ? this.page.names : this.current;
            },
            canUndo() {
                this.version;
                return !!this.raw.histories.get(this.undoPath)?.canUndo;
            },
            canRedo() {
                this.version;
                return !!this.raw.histories.get(this.undoPath)?.canRedo;
            },
            // the appearance of the page open as a document, null when it does not read; its format, what the module says
            // it may say; its prefix, the call's PREFIX or its "name", which dgx_ui_c names its C by
            look() {
                this.version;
                return this.raw.look;
            },
            lookFormat() {
                this.version;
                return this.raw.lookFormat;
            },
            lookPrefix() {
                this.version;
                const made = this.project?.appearances.find((one) => one.path === this.page?.appearance);
                return made?.prefix ?? stringOf(this.raw.look ? valueOf(this.raw.look, 'name') : null);
            },
            // the names file of the page open as lines that name something, its format, the line its verdict stops at
            namesFormat() {
                return this.raw.namesFormat;
            },
            namesRows() {
                this.version;
                const path = this.page?.names;
                return path && this.files[path] ? namesFile.rows(this.files[path].text, this.raw.namesFormat) : [];
            },
            namesAt() {
                return this.verdicts.names && this.verdicts.names.code !== 0 ? namesFile.lineOfVerdict(this.verdicts.names.said) : null;
            },
            // the pages read on the names file of the page open, and the appearances read on it: made with it as their
            // NAMES, or loaded at run time by a page on it
            pagesOnNames() {
                const path = this.page?.names;
                return path ? this.project.pages.filter((page) => page.names === path).map((page) => page.path) : [];
            },
            appearancesOnNames() {
                const path = this.page?.names;
                if (!path) return [];
                const made = this.project.appearances.filter((one) => one.from && one.names === path).map((one) => one.path);
                const loaded = this.project.pages.filter((page) => page.names === path && page.appearance &&
                                                               this.project.appearances.some((one) => one.path === page.appearance && !one.from))
                                                 .map((page) => page.appearance);
                return [...new Set([...made, ...loaded])];
            },
            // the names of the file no page and no appearance on it names: "table name", a note on their lines
            // the words of the appearance's refusal at a field of pictures short of its need: "pieces: 9 pictures needed,
            // the table's "card" has 1"; null for any other verdict
            appearanceShort() {
                const verdict = this.verdicts.appearance, at = this.appearanceAt, doc = this.raw.look;
                if (!verdict || verdict.code !== 6 || !at || at[0] !== 'looks' || !doc) return null;
                const look = appearance.nodeAt(doc, at), draw = stringOf(valueOf(look, 'draw'));
                const field = this.raw.lookFormat?.draws.find((one) => one.draw === draw)?.fields.find((one) => one.name === verdict.name);
                if (!field || field.type !== 'picture') return null;
                const named = stringOf(valueOf(valueOf(look, 'params'), field.name));
                const picture = this.raw.lookFormat.pictures.find((one) => one.name === named);
                return { field: field.name, need: field.min, name: named, count: picture?.count ?? 0 };
            },

            namesUnused() {
                this.version;
                return this.namesUsers(null).unused;
            },
            // the pages drawn on the appearance of the page open
            pagesOn() {
                const path = this.page?.appearance;
                return path ? this.project.pages.filter((page) => page.appearance === path).map((page) => page.path) : [];
            },
            // the text shown in the view of texts, and its file
            textPath() {
                return this.text === 'page' ? this.current : this.page?.[this.text] ?? null;
            },
        },

        actions: {
            // the module started: options.preferences, an object of get(key) and set(key, value), localStorage's by default
            async start(options = {}) {
                this.raw.preferences = options.preferences ?? {
                    get: (key) => window.localStorage?.getItem(key) ?? null,
                    set: (key, value) => window.localStorage?.setItem(key, value),
                };
                const preferences = this.raw.preferences;
                this.language = preferences.get(PREFERENCES.language) ?? options.language ?? 'en';
                const zoom = +preferences.get(PREFERENCES.zoom);
                if (ZOOMS.includes(zoom)) this.zoom = zoom, this.zoomChosen = true;
                try {
                    const screen = JSON.parse(preferences.get(PREFERENCES.screen) ?? 'null');
                    if (validScreen(screen)) this.screen = { ...this.screen, ...screen };
                } catch {
                    /* a preference spoiled: the first screen */
                }
                try {
                    const preview = await window.DgxUiPreview.create({ pageText: (name) => this.pageTextOf(name), log: options.log ?? (() => {}) });
                    this.raw.preview = Vue.markRaw(preview);
                    this.raw.format = Vue.markRaw(this.raw.preview.format());
                    // the kinds each draw of the library draws, for the looks offered a widget
                    this.drawKinds = Object.fromEntries(this.raw.preview.appearanceFormat().draws.map((one) => [one.draw, one.kinds]));
                    this.raw.namesFormat = Vue.markRaw(this.raw.preview.namesFormat());
                    this.ready = true;
                } catch (error) {
                    this.failed = String(error && error.message ? error.message : error);
                }
            },

            say(text, values = [], wrong = false) {
                this.said.push({ text, values, wrong });
                if (this.said.length > 6) this.said.shift();
            },

            // a write of a form done: the server's id of it kept with what was said of it, for Undo at the foot
            wrote(made) {
                this.lastWrite = typeof made?.undo === 'string' ? { id: made.undo, said: this.said.at(-1) } : null;
            },

            // the last write of a form taken back by the server, every file of it as it was; the project read again, the
            // texts not saved kept but those of a file the write had made, which go with it, said
            async undoWrite() {
                const last = this.lastWrite, host = this.raw.host;
                if (!this.canUndoWrite) return false;
                let restored;
                try {
                    restored = await host.undo(last.id);
                } catch (error) {
                    this.say('not taken back: {0}', [String(error?.message ?? error)], true);
                    return false;
                }
                const lost = await this.readAgain(this.current);
                this.say('taken back: {0}', [restored.join(', ')]);
                for (const path of lost.filter((one) => one.endsWith('.json') && !this.project.pages.some((page) => page.path === one) && this.raw.pageTexts?.[one]))
                    this.say('The page {0} is taken back with its unsaved changes.', [path], true);
                const others = lost.filter((one) => !this.raw.pageTexts?.[one]);
                if (others.length) this.say('{0}: not saved, and gone with the write taken back', [others.join(', ')], true);
                return true;
            },

            // the project read again after the server wrote it: the texts not saved kept, with their histories, but those of a
            // file no longer there, given back; the page to open, else the one open, else the first
            async readAgain(open) {
                const kept = Object.fromEntries(this.dirty.map((path) => [path, this.files[path].text]));
                this.raw.pageTexts = Object.fromEntries(this.project.pages.map((page) => [page.path, true]));
                const histories = this.raw.histories, host = this.raw.host;
                await this.open(host);
                const lost = [];
                for (const [path, text] of Object.entries(kept)) {
                    if (this.files[path] && !this.files[path].missing) this.files[path].text = text;
                    else lost.push(path);
                }
                for (const [path, history] of histories) if (this.files[path]) this.raw.histories.set(path, history);
                if (open && this.project.pages.some((page) => page.path === open)) this.choose(open);
                else if (this.current) this.choose(this.current);
                if (this.current) this.giveAll();
                return lost;
            },

            // ---- the pool of examples: looked at on the panel, started from, the program's files after ----

            // the gallery opened: the examples and an empty page, its name one no page has, or the one given
            openGallery(given = null) {
                const folders = this.project?.components ?? [];
                const folder = given?.folder ?? (folders.includes(this.newPageFolder) ? this.newPageFolder : folders[0] ?? 'main');
                let name = given?.name;
                if (!name) {
                    const taken = new Set((this.project?.pages ?? []).map((page) => page.path));
                    name = 'home';
                    for (let k = 2; taken.has(`${folder}/${name}.json`); ++k) name = `page${k}`;
                }
                this.newPageName = name, this.newPageFolder = folder, this.choosing = true, this.palette = false;
                if (this.example) this.leaveExample();
                this.drawThumbs();
            },

            closeGallery() {
                this.choosing = false;
                if (this.proposal?.kind === 'page') this.proposal = null;
            },

            // a picture of each example of the pool for the gallery, drawn by a second module beside the panel's for the
            // screen of the project: its appearance and its page, its fonts made in one call where the server makes fonts
            async drawThumbs() {
                const host = this.raw.host;
                if (!this.examples?.length || typeof host?.exampleFiles !== 'function') return false;
                // drawn again for another screen, another pool, or once fonts can be made
                const key = `${this.screen.width}x${this.screen.height}x${this.screen.depth}x${this.screen.unit}|${this.examples.map((one) => one.key).join()}|${!!this.canMakeFonts}`;
                if (this.raw.thumbsKey === key) return true;
                this.raw.thumbsKey = key;
                this.raw.side ??= Vue.markRaw(await window.DgxUiPreview.create({ pageText: () => null, log: () => {} }));
                const side = this.raw.side, { width, height, depth, unit } = this.screen;
                side.screen(width, height, depth, unit);
                this.raw.exampleFiles ??= {};
                const all = [];
                for (const one of this.examples) {
                    try {
                        this.raw.exampleFiles[one.key] ??= await host.exampleFiles(one.key);
                        all.push({ one, files: this.raw.exampleFiles[one.key] });
                    } catch {
                        /* a picture the less */
                    }
                }
                // each example's fonts asked in a call of its own, as two examples may name a font alike and one font not
                // made fails its call; kept by the example, given to the module before its picture is drawn. A drawing begun
                // since, for another screen, leaves this one nothing to say
                const fonts = (this.raw.exampleFonts = {});
                if (this.canMakeFonts) {
                    for (const { one, files } of all) {
                        const asked = [];
                        const says = exampleSays(files);
                        const letters = new Set(), walk = (node) => {
                            if (Array.isArray(node)) node.forEach(walk);
                            else if (node && typeof node === 'object') for (const [name, value] of Object.entries(node)) name === 'text' && typeof value === 'string' ? lettersOfText('', value).forEach((c) => letters.add(c)) : walk(value);
                        };
                        for (const [rel, text] of Object.entries(files.files)) if (rel.endsWith('.json')) try { walk(JSON.parse(text).tree); } catch { /* no page */ }
                        const sixteenths = sixteenthsOf(says.scale, this.screen) ?? 16;
                        for (const need of says.fontNeeds.filter((one) => one.made === 'now')) {
                            const size = need.percent ? pixelsOf(need.percent, this.screen) : need.unit === 'pt' ? pointPixels(need.size, sixteenths) : need.size;
                            asked.push({ name: need.name, size, bits: need.bits, postscript: need.postscript, letters: [...letters, ...need.letters].join('') || '0' });
                        }
                        try {
                            const made = asked.length ? await host.makeFonts(asked) : { files: {} };
                            for (const { name } of asked) {
                                const encoded = made.files?.[`dgx_font_${name}`];
                                if (encoded) (fonts[one.key] ??= {})[`dgx_font_${name}`] = Uint8Array.from(atob(encoded), (c) => c.charCodeAt(0));
                            }
                        } catch {
                            /* its picture drawn in the stand-in fonts */
                        }
                        if (this.raw.thumbsKey !== key) return true;
                    }
                }
                // each example's pictures made once by DGX's writer, as its build makes them, where the host makes pictures
                this.raw.examplePictures ??= {};
                if (typeof host.image === 'function')
                    for (const { one, files } of all) {
                        if (this.raw.examplePictures[one.key]) continue;
                        const made = {};
                        for (const need of dgxUiExampleImages(files.lines, files.files)) {
                            const pngs = need.pngs.map((rel) => files.binary?.[rel]);
                            if (pngs.some((png) => !png)) continue;
                            try {
                                made[need.asset] = await host.image(pngs.map((png) => Uint8Array.from(atob(png), (c) => c.charCodeAt(0))), need.options);
                            } catch {
                                /* drawn as a stand-in */
                            }
                        }
                        this.raw.examplePictures[one.key] = made;
                    }
                if (this.raw.thumbsKey !== key) return true;
                this.raw.thumbs = {};
                let now = 1000;
                for (const { one, files } of all) {
                    const { look, scale } = exampleSays(files);
                    const page = one.pages?.[0], names = dgxUiExampleNames(files.lines, page);
                    side.screen(width, height, depth, this.unitOf(scale));
                    for (const [name, bytes] of Object.entries(this.raw.exampleFonts[one.key] ?? {})) side.font(name, bytes);
                    for (const [asset, bytes] of Object.entries(this.raw.examplePictures[one.key] ?? {})) side.picture(asset, bytes);
                    // its appearance by the rule, as its dgx_ui_appearance() names no file; its page on its names file
                    side.names(names ? files.files[names] ?? null : null);
                    const looks = side.appearance(look ? files.files[look] ?? null : null, null);
                    const verdict = side.page(files.files[page] ?? '');
                    side.paint((now += 1000));
                    const frame = side.frame();
                    if (frame) this.raw.thumbs[one.key] = { width, height, data: new Uint8ClampedArray(frame), verdicts: [looks?.code ?? null, verdict.code] };
                    this.thumbsDrawn++;
                }
                return true;
            },

            async loadExamples() {
                const host = this.raw.host;
                if (typeof host?.examples !== 'function') return void (this.examples = null);
                try {
                    this.examples = await host.examples();
                } catch (error) {
                    this.examples = [], this.say('the examples not read: {0}', [String(error?.message ?? error)], true);
                }
            },

            async loadCode() {
                const host = this.raw.host;
                if (typeof host?.code !== 'function') return void (this.code = null);
                try {
                    this.code = await host.code();
                } catch {
                    this.code = null;
                }
                if (this.code?.main?.state === 'ours') this.pasteText = null; // the main source runs a page the builder wrote
                await this.checkLacks();
            },

            // the names of the open page that no .c of its folder holds, as the server searches them
            async checkLacks() {
                const host = this.raw.host, source = this.pageSource, names = this.programNames.map((one) => one.name);
                if (source?.tcl) { // the script read here: a name of the page lacks when it stands as no whole word in it, its
                    // comments left out (a line that begins with #, and what follows ;#), as dgx_ui_texts.py reads them
                    const bytes = await host?.read(source.path);
                    const text = (textOf(bytes) ?? '').split('\n').filter((line) => !line.trimStart().startsWith('#')).map((line) => line.split(';#')[0]).join('\n');
                    this.scriptHash = bytes ? [...new Uint8Array(await crypto.subtle.digest('SHA-256', bytes))].map((b) => b.toString(16).padStart(2, '0')).join('') : null;
                    // .volume is a widget's path, not the variable volume
                    this.lacks = bytes ? names.filter((name) => !new RegExp(`(?<![A-Za-z0-9_.])${name}(?![A-Za-z0-9_])`).test(text)) : [];
                    return;
                }
                if (typeof host?.codeLacks !== 'function' || !source || !names.length) return void (this.lacks = []);
                try {
                    this.lacks = await host.codeLacks(source.folder, names);
                } catch {
                    this.lacks = [];
                }
            },

            // the appearance dgx-ui brings made the program's own, by the server: look.json beside the line of the open page, LOOK in
            // the line; the project read again, the page on its new appearance
            async makeOwnLook() {
                const host = this.raw.host, folder = this.page?.from?.split('/CMakeLists.txt:')[0];
                if (typeof host?.ownLook !== 'function' || !folder) {
                    this.say('{0}: the server of the builder makes it, tools/dgx_ui_serve.py', ['look.json'], true);
                    return false;
                }
                let made;
                try {
                    made = await host.ownLook(folder);
                } catch (error) {
                    this.say('{0}: not made: {1}', [`${folder}/look.json`, String(error?.message ?? error)], true);
                    return false;
                }
                this.say('{0} made, and {1}', [made.path, made.call]);
                this.wrote(made);
                await this.readAgain(this.current);
                return true;
            },

            // what the script of a page of Tcl lacks, added by the server before the line that loads the page; refused when the
            // script changed since it was read
            async addToScript() {
                const host = this.raw.host, source = this.pageSource;
                if (typeof host?.scriptAdd !== 'function' || !source?.tcl || !this.lacks.length) return false;
                const names = [...this.lacks];
                let made;
                try {
                    made = await host.scriptAdd(source.path, this.scriptHash, this.lacksText);
                } catch (error) {
                    this.say('{0} not added to {1}: {2}', [names.join(', '), source.path, String(error?.message ?? error)], true);
                    await this.checkLacks();
                    return false;
                }
                this.say('Added {0} to {1}.', [names.join(', '), source.path]);
                this.wrote(made);
                await this.checkLacks();
                return true;
            },

            // the program's part of a page that came from no example: <folder>/<page>.c of the stubs of its names, its line
            async makeProgram() {
                const host = this.raw.host, source = this.pageSource;
                if (typeof host?.addProgram !== 'function' || !source) return false;
                const page = this.current.split('/').pop().replace(/\.json$/, '');
                let made;
                try {
                    made = await host.addProgram({ folder: source.folder, page, text: this.programText });
                } catch (error) {
                    this.say('{0}: not made: {1}', [source.path, String(error?.message ?? error)], true);
                    return false;
                }
                this.say('{0} made, and {1}', [made.path, made.call]);
                this.wrote(made);
                await this.loadCode();
                return true;
            },

            // an example on the panel before anything is written: its appearance and page given to the preview, no file of the
            // project touched, the finger on it as on the board
            async lookAt(key) {
                const host = this.raw.host, preview = this.raw.preview;
                if (typeof host?.exampleFiles !== 'function') return false;
                let files;
                try {
                    files = await host.exampleFiles(key);
                } catch (error) {
                    this.say('{0}: {1}', [key, String(error?.message ?? error)], true);
                    return false;
                }
                const about = (this.examples ?? []).find((one) => one.key === key) ?? { key };
                // the panel given the screen, which a project of no page has not given it yet, and the example's fonts
                const { width, height, depth } = this.screen, { look, scale } = exampleSays(files);
                preview.screen(width, height, depth, this.unitOf(scale));
                await this.drawThumbs();
                for (const [name, bytes] of Object.entries(this.raw.exampleFonts?.[key] ?? {})) preview.font(name, bytes);
                for (const [asset, bytes] of Object.entries(this.raw.examplePictures?.[key] ?? {})) preview.picture(asset, bytes);
                const page = about.pages?.[0] ?? Object.keys(files.files).find((rel) => rel.endsWith('.json') && rel !== look);
                this.example = { ...about, ...files, page, look };
                this.startRefused = [];
                const names = dgxUiExampleNames(files.lines, page);
                preview.names(names ? files.files[names] ?? null : null);
                this.verdicts.appearance = look ? preview.appearance(files.files[look] ?? null, null) : (preview.appearance(null), null);
                this.verdicts.page = preview.page(files.files[page] ?? '');
                this.example.widgets = preview.count();
                // its widgets as the tree would list them, for the events of Try
                const said = read(files.files[page] ?? '');
                this.example.tree = said.ok ? widgets(said.doc).map(({ path, widget }) => ({ path, key: path.join('.'), depth: path.length, kind: kindOf(widget),
                                                                                              id: stringOf(valueOf(widget, 'id')), text: stringOf(valueOf(widget, 'text')) })) : [];
                this.notes = preview.notes(), this.shown = preview.shown(), this.wakeAt = 0, this.box = null, this.trying = true, this.version++;
                return this.verdicts.page.code === 0;
            },

            // the example left for the gallery again
            allExamples() {
                this.leaveExample();
                this.openGallery();
            },

            // the component a start writes into: the open page's, else the project's first
            startFolder() {
                const folder = this.page?.from?.split('/CMakeLists.txt:')[0];
                return this.project?.components.includes(folder) ? folder : this.project?.components[0] ?? 'main';
            },

            leaveExample() {
                // the example's pictures taken from the panel; where one had the name of a picture of the project's, those
                // of the project given again
                const assets = Object.keys(this.raw.examplePictures?.[this.example?.key] ?? {});
                for (const asset of assets) this.raw.preview.picture(asset, null);
                if (assets.some((asset) => this.verdicts.pictures.some((one) => one.name === asset))) this.givePictures().then(() => this.version++);
                this.example = null, this.trying = false, this.startRefused = [];
                if (this.proposal?.kind === 'example') this.proposal = null;
                if (this.current) this.giveAll();
                else this.raw.preview.page(''), this.version++;
            },

            // the example written into the project by the server, all at once: the project read again, its page opened, the
            // write kept for Undo; files of the person's in the way named, nothing written
            async startFrom(key, folder) {
                const host = this.raw.host;
                if (typeof host?.startExample !== 'function') return false;
                let made;
                try {
                    made = await host.startExample({ key, folder, screen: { width: this.screen.width, height: this.screen.height } });
                } catch (error) {
                    this.startRefused = error.paths ?? [];
                    this.say('{0} not started: {1}', [key, this.startRefused.length ? this.startRefused.join(', ') : String(error?.message ?? error)], true);
                    return false;
                }
                const page = `${folder}/${(this.examples ?? []).find((one) => one.key === key)?.pages?.[0] ?? `${key}.json`}`;
                this.example = null, this.trying = false, this.startRefused = [];
                if (this.proposal?.kind === 'example') this.proposal = null;
                await this.readAgain(page);
                this.pasteText = made.paste ?? null;
                this.say('Made {0}. Added lines to {1}.', [made.written.join(', '), `${folder}/CMakeLists.txt`]);
                this.wrote(made);
                await this.loadCode();
                if (made.paste) this.pasteText = made.paste;
                this.setTab('page');
                return true;
            },

            async open(host) {
                if (!this.ready) return;
                this.openError = null, this.lastWrite = null;
                this.raw.host = Vue.markRaw(host);
                const project = await readProject(host);
                const files = {};
                const pages = new Set(project.pages.map((page) => page.path));
                const appearances = new Set([...project.appearances.map((one) => one.path), ...project.pages.map((page) => page.appearance)]);
                const paths = new Set([...pages, ...project.namesFiles.map((one) => one.path),
                                       ...project.appearances.flatMap((one) => [one.path, one.names]).filter((path) => path),
                                       ...project.pages.flatMap((page) => [page.names, page.appearance]).filter((path) => path)]);
                for (const path of paths) {
                    files[path] = fileState(await host.read(path), pages.has(path) ? 'page' : appearances.has(path) ? 'appearance' : null);
                    if (files[path].missing) project.notes.push({ text: '{0}: no such file', values: [path] });
                }
                this.files = files, this.project = project, this.current = null, this.reformatted = {}, this.said = [], this.asking = null;
                this.raw.histories = new Map(), this.raw.links = new Map(), this.raw.doc = null, this.pick = [], this.version++;
                this.raw.pending = {}, this.pendingCount = 0, this.importing = null;
                await this.giveFonts();
                await this.givePictures();
                this.fontsNow = {}, this.raw.fontKeys = {};
                if (project.pages.length) this.choose(project.pages[0].path);
                else {
                    // with no page the board's screen is still the one the gallery draws on and an example starts for
                    const screen = this.screenFor();
                    this.screen = { width: screen.width, height: screen.height, depth: screen.depth, unit: screen.unit };
                    this.giveScreen();
                    if (this.canAddPage) this.say('no page yet: the first starts from an example, or empty');
                    else this.say('no description of a page found: no dgx_ui_tree() in the CMakeLists, no file holding "dgx-ui" and "tree"');
                }
                await this.makeFonts();
                await this.loadExamples();
                await this.loadCode();
            },

            // what New page would make of a name and a component's folder: {path, lists, call, names, appearance, wrong}, wrong
            // the words of what keeps it from being made, else null. The page takes the names file and appearance of the
            // page open when the same CMakeLists makes both
            newPagePlan(name, folder) {
                const lists = `${folder}/CMakeLists.txt`, path = `${folder}/${name}.json`;
                const open = this.page?.from?.startsWith(lists + ':') ? this.page : null;
                const wordOf = (file) => (file && file.startsWith(folder + '/') ? file.slice(folder.length + 1) : null);
                const names = wordOf(open?.names), look = wordOf(open?.appearance);
                let wrong = null;
                if (!PAGE_NAME.test(name) || /^dgx_/i.test(name)) wrong = ['a name of C of at most 23 characters, not of dgx_'];
                else if (!this.project?.components.includes(folder)) wrong = ['{0}: not a component\'s, no idf_component_register()', lists];
                else if (this.files[path] || this.project.pages.some((page) => page.path === path)) wrong = ['{0}: a file there already', path];
                return { path, lists, call: pageCall(name, names, look), names, appearance: look, wrong };
            },

            // a new page, a box of a column, made at once: its file and its line dgx_ui_tree() at the end of its component's
            // CMakeLists, by the server's call or by the files of a host that writes in place; then opened, the box selected
            async newPage(name, folder) {
                const plan = this.newPagePlan(name, folder), host = this.raw.host;
                if (!this.canAddPage) return false;
                if (plan.wrong) {
                    this.say(plan.wrong[0], plan.wrong.slice(1), true);
                    return false;
                }
                const text = write(read(JSON.stringify({ 'dgx-ui': 1, name, tree: { kind: 'box', flags: ['column'] } })).doc).text;
                const asked = { folder, name, names: plan.names, appearance: plan.appearance, text };
                let made;
                try {
                    made = host.addPage ? await host.addPage(asked) : await addPageByFiles(host, asked);
                } catch (error) {
                    this.say('{0}: not made: {1}', [plan.path, String(error?.message ?? error)], true);
                    return false;
                }
                this.project.pages.push({ path: plan.path, names: plan.names && `${folder}/${plan.names}`,
                                          appearance: plan.appearance && `${folder}/${plan.appearance}`, from: made.from });
                this.files[plan.path] = fileState(new TextEncoder().encode(text), 'page');
                if (this.proposal?.kind === 'page') this.proposal = null;
                this.choosing = false;
                this.choose(plan.path);
                this.say('{0} made, and {1} at the end of {2}', [plan.path, made.call, plan.lists]);
                this.wrote(made);
                // a page of a program in Tcl: its line read again, the page on its appearance with its script
                if (/^dgx_ui_tcl_program/i.test(made.call ?? '')) await this.readAgain(plan.path);
                return true;
            },

            // ---- fonts: the needs the builder makes at once, through the server, by DGX's maker of the project ----

            // the letters of a need: of its texts as the builder holds them now, a page edited and not saved too, and its
            // letters, less its except
            async needLetters(need) {
                const letters = new Set();
                const heldText = async (path) => {
                    const held = this.files[path];
                    return held && !held.missing ? held.text : textOf(await this.raw.host.read(path));
                };
                for (const path of need.texts) {
                    const text = await heldText(path);
                    if (text !== null) for (const c of lettersOfText(path, text)) letters.add(c);
                }
                if (need.pageTexts.length) {
                    const pages = [];
                    for (const page of this.project.pages.filter((one) => one.from)) {
                        const look = page.appearance ? objectOf(await heldText(page.appearance)) : null;
                        const names = this.project.appearances.find((one) => one.path === page.appearance)?.names;
                        const named = fontsNamed(names ? await heldText(names) : null);
                        pages.push({ tree: objectOf(await heldText(page.path))?.tree, styles: stylesFonts(look, named) });
                    }
                    // a font of icons takes their icons alone, as dgx_ui_texts(... ICONS) gives them to the build
                    const icons = need.postscript === ICONS_FACE;
                    for (const font of need.pageTexts)
                        for (const c of lettersOfText('', textsInFont(font, pages).join(''))) if (!icons || PRIVATE_USE.test(c)) letters.add(c);
                }
                if (need.icons?.length) {
                    await this.loadIcons();
                    const codes = new Map((this.icons ?? []).map(([name, code]) => [name, code]));
                    for (const name of need.icons) if (codes.has(name)) letters.add(String.fromCodePoint(codes.get(name)));
                }
                for (const c of need.letters) letters.add(c);
                for (const c of need.except) letters.delete(c);
                return [...letters].sort().join('');
            },

            // the fonts the builder can make made and given to the panel, one making at a time: one asked while another runs
            // runs after it, once, with the letters of then
            async makeFonts() {
                if (this.fontsBusy) return void (this.raw.fontsAgain = true);
                this.fontsBusy = true;
                try {
                    do {
                        this.raw.fontsAgain = false;
                        await this.makeFontsOnce();
                    } while (this.raw.fontsAgain);
                } finally {
                    this.fontsBusy = false;
                }
            },

            // the fonts made once; each only when its size, depth, face or letters changed since it was made, the server's
            // pool giving it again of letters it has
            async makeFontsOnce() {
                const needs = (this.project?.fontNeeds ?? []).filter((need) => need.made === 'now');
                for (const need of (this.project?.fontNeeds ?? []).filter((one) => one.made !== 'now'))
                    this.fontsNow[need.name] = { state: 'build', said: '' };
                if (!needs.length) return;
                if (!this.canMakeFonts) {
                    for (const need of needs) this.fontsNow[need.name] ??= { state: 'build', said: '' };
                    return;
                }
                this.raw.fontKeys ??= {};
                const asked = [];
                for (const need of needs) {
                    const size = need.unit === 'pt' ? pointPixels(need.size, this.unitOf(this.project.scale) * 16) : need.size;
                    const one = { name: need.name, size, bits: need.bits, postscript: need.postscript, letters: await this.needLetters(need) };
                    // a font of no characters yet, a font of icons none of whose icons a page shows, is not asked: DGX
                    // refuses it, and with it the others it would be made with
                    if (!one.letters) {
                        this.fontsNow[need.name] = { state: 'empty', said: '' };
                        continue;
                    }
                    const key = JSON.stringify(one);
                    if (this.raw.fontKeys[need.name] === key && this.fontsNow[need.name]?.state === 'made') continue;
                    asked.push({ one, key }), this.fontsNow[need.name] = { state: 'making', said: '' };
                }
                if (!asked.length) return;
                let made;
                try {
                    made = await this.raw.host.makeFonts(asked.map((entry) => entry.one));
                } catch (error) {
                    for (const { one } of asked) this.fontsNow[one.name] = { state: 'refused', said: String(error?.message ?? error) };
                    return;
                }
                const preview = this.raw.preview;
                for (const { one, key } of asked) {
                    const encoded = made.files?.[`dgx_font_${one.name}`];
                    const verdict = encoded ? preview.font(`dgx_font_${one.name}`, Uint8Array.from(atob(encoded), (c) => c.charCodeAt(0))) : null;
                    if (verdict && verdict.code === 0) this.raw.fontKeys[one.name] = key, this.fontsNow[one.name] = { state: 'made', said: '' };
                    else this.fontsNow[one.name] = { state: 'refused', said: verdict?.said ?? 'not made' };
                }
                if (this.current) this.giveAll();
            },

            // makeFonts() a moment after the last edit, so that typing makes no font a letter
            // the fonts made again now, not after a pause: a widget added or an agent's edit, no typing to wait for, and the
            // panel's font has only the letters it had, so that a new text is not drawn till it is made
            makeFontsNow() {
                clearTimeout(this.raw.fontsTimer);
                if (this.canMakeFonts) this.makeFonts();
            },

            fontsSoon() {
                if (!this.canMakeFonts || !this.project?.fontNeeds.some((need) => need.made === 'now')) return;
                clearTimeout(this.raw.fontsTimer);
                this.raw.fontsTimer = setTimeout(() => this.makeFonts(), FONTS_QUIET_MS);
            },

            // the faces of the computer, asked once
            async loadFaces() {
                if (this.faces || typeof this.raw.host?.faces !== 'function') return;
                try {
                    this.faces = Vue.markRaw(await this.raw.host.faces());
                } catch (error) {
                    this.faces = [], this.say('the faces of this computer are not known: {0}', [String(error?.message ?? error)], true);
                }
            },

            // the icons of the font dgx-ui brings, asked once, the font added to the page's own as ICON_FAMILY, so that the
            // choice of an icon shows each in it
            async loadIcons() {
                if (this.icons || typeof this.raw.host?.icons !== 'function') return void (this.icons ??= []);
                try {
                    const { names, font } = await this.raw.host.icons();
                    if (typeof FontFace === 'function' && globalThis.document?.fonts) document.fonts.add(await new FontFace(ICON_FAMILY, font).load());
                    this.icons = Vue.markRaw(names);
                } catch (error) {
                    this.icons = [], this.say('the icons are not known: {0}', [String(error?.message ?? error)], true);
                }
            },

            // the name of an icon by its character, the first the icons give it; undefined for none
            iconName(c) {
                if (!this.icons?.length) return undefined;
                if (this.raw.iconsOf !== this.icons) this.raw.iconsOf = this.icons, this.raw.iconNames = new Map([...this.icons].reverse().map(([name, code]) => [code, name]));
                return this.raw.iconNames.get(c.codePointAt(0));
            },

            // the names of the icons of a text: the characters of it the icons have, by their names
            iconsIn(text) {
                if (!this.icons?.length || typeof text !== 'string') return [];
                return [...text].map((c) => this.iconName(c)).filter(Boolean);
            },

            // what Add a font would write: {call, lists, pages, wrong}; the font carries the texts of the pages drawn in it
            // where its component has pages, and the letters given besides
            newFontPlan(one) {
                const folder = one.folder, lists = `${folder}/CMakeLists.txt`;
                const pages = (this.project?.pages ?? []).some((page) => page.from?.startsWith(lists + ':'));
                let wrong = null;
                if (!/^[A-Za-z_][A-Za-z0-9_]{0,39}$/.test(one.name)) wrong = ['a font\'s name is a name of C of at most 40 characters'];
                else if (this.project?.fontNeeds.some((need) => need.name.toLowerCase() === one.name.toLowerCase())) wrong = ['a font {0} is needed already', one.name];
                else if (!this.project?.components.includes(folder)) wrong = ['{0}: not a component\'s, no idf_component_register()', lists];
                else if (!/^[A-Za-z0-9][A-Za-z0-9_.+-]{0,62}$/.test(one.postscript ?? '')) wrong = ['choose a face'];
                else if (sizeWrong(one.size, one.percent, one.unit, one.pixels)) wrong = sizeWrong(one.size, one.percent, one.unit, one.pixels);
                else if (/["\\$;\u0000-\u001f\u007f]/.test(one.letters)) wrong = ['a font\'s letters carry no ", \\, $ nor ;'];
                else if (!pages && !one.letters) wrong = ['a font of no letters: a page of its component, or letters given'];
                else if (one.postscript === ICONS_FACE && ![...one.letters].some((c) => PRIVATE_USE.test(c)))
                    wrong = ['a font of icons: choose at least one icon for it, Icon… under Letters besides'];
                one = this.namedIcons(one);
                const before = [...(pages ? [textsCall(one)] : []), ...(one.icons?.length ? [iconsCall(one)] : [])];
                const lines = [...before, withSizeNote(fontCall(one, pages), one.percent), ...(this.project?.fontsFiles ? [] : ['dgx_fonts_files()'])];
                return { call: [...before, withSizeNote(fontCall(one, pages), one.percent)].join(' '), lists, pages, lines, wrong, icons: one.icons ?? [] };
            },

            // a font of the icons: the icons of its letters by their names, one.icons, the other letters kept; another as it is
            namedIcons(one) {
                if (one.postscript !== ICONS_FACE) return one;
                const chars = [...(one.letters ?? '')], named = chars.filter((c) => PRIVATE_USE.test(c) && this.iconName(c));
                return { ...one, icons: named.map((c) => this.iconName(c)), letters: chars.filter((c) => !named.includes(c)).join('') };
            },

            // a font added: its need at the end of its component's CMakeLists, by the server or by the files of a host
            // that writes in place; then made at once where the server makes fonts
            async addFont(one) {
                const plan = this.newFontPlan(one), host = this.raw.host;
                if (!this.canAddFont) return false;
                if (plan.wrong) {
                    this.say(plan.wrong[0], plan.wrong.slice(1), true);
                    return false;
                }
                let made;
                one = this.namedIcons(one);
                try {
                    made = host.addFont ? await host.addFont({ ...one, pages: plan.pages })
                                        : await addFontByFiles(host, { ...one, pages: plan.pages }, this.project.fontsFiles);
                } catch (error) {
                    this.say('the font {0} not added: {1}', [one.name, String(error?.message ?? error)], true);
                    return false;
                }
                const own = new Map(plan.pages ? [[`${one.name}_texts`, one.name]] : []);
                const more = new Map(one.icons?.length ? [[`${one.name}_more`, one.icons]] : []);
                const need = { ...fontNeedOf(needWords(made.call.slice('dgx_font_need('.length, -1), own, more), one.folder, made.from), percent: one.percent ?? null };
                this.project.fontNeeds.push(need), this.project.fontsFiles = true;
                if (this.proposal?.kind === 'font') this.proposal = null;
                clearTimeout(this.raw.sampleTimer);
                const sampled = !!this.sampling;
                this.fontForm = null, this.sampling = null;
                if (sampled) this.raw.preview.font('dgx_font_sample', null), this.current && this.giveAll(); // the page's own fonts again
                this.say('{0} at the end of {1}', [plan.call, plan.lists]);
                this.wrote(made);
                // the style that asked for a font takes it
                const ask = this.fontAsk;
                this.fontAsk = null;
                if (ask?.style && this.raw.look && this.page?.appearance === ask.appearance) {
                    const path = ['styles', ask.style, 'fonts'];
                    if (ask.insert) this.insertLookItem(path, ask.index, one.name);
                    else this.setLook([...path, ask.index], one.name);
                }
                await this.makeFonts();
                return true;
            },

            // the pixels a percent of one of its sides is on the screen shown
            pixelsOf(percent) {
                return pixelsOf(percent, this.screen);
            },

            // a need counted of a percent whose pixels are others on the screen shown: those pixels; null when they agree
            sizeHere(need) {
                if (!need.percent || need.made !== 'now') return null;
                const size = pixelsOf(need.percent, this.screen);
                return size === need.size ? null : size;
            },

            // a size asked for a need, of pixels or of a percent of the screen: {size, percent, wrong}
            sizePlan({ value, unit }) {
                if (unit === 'pt') {
                    const size = Math.round(+value), pixels = pointPixels(size, this.unitOf(this.project?.scale) * 16);
                    return { size, percent: null, unit: 'pt', pixels, wrong: sizeWrong(size, null, 'pt', pixels) };
                }
                const percent = unit === 'px' ? null : { of: unit, value: Math.round(+value * 100) / 100 };
                const size = percent ? pixelsOf(percent, this.screen) : +value;
                return { size, percent, unit: 'px', pixels: size, wrong: sizeWrong(size, percent) };
            },

            // the size of a need changed in its CMakeLists, by the server or by the files of a host that writes in place;
            // then the font is made again
            async setFontSize(need, { size, percent, unit = 'px', pixels = size }) {
                const host = this.raw.host, lists = need.from.split(':')[0];
                const wrong = sizeWrong(size, percent, unit, pixels);
                if (wrong) {
                    this.say(wrong[0], wrong.slice(1), true);
                    return false;
                }
                let made = null;
                try {
                    if (host.sizeFont) {
                        made = await host.sizeFont({ lists, name: need.name, size, percent, ...(unit === 'pt' ? { unit } : {}) });
                    } else {
                        const listed = textOf(await host.read(lists)), changed = listed === null ? { wrong: ['{0}: no such file', lists] } : sizedNeed(listed, need.name, size, percent, unit);
                        if (changed.wrong) {
                            this.say(changed.wrong[0], changed.wrong.slice(1), true);
                            return false;
                        }
                        await host.write(lists, changed.text);
                    }
                } catch (error) {
                    this.say('the size of the font {0} not changed: {1}', [need.name, String(error?.message ?? error)], true);
                    return false;
                }
                need.size = size, need.percent = percent, need.unit = unit;
                if (unit === 'pt') this.say('{0}: {1} pt in {2}', [need.name, size, lists]);
                else this.say('{0}: {1} px in {2}', [need.name, size, lists]);
                this.wrote(made);
                await this.makeFonts();
                return true;
            },

            // the fonts counted of a percent counted anew for the screen shown
            async recountFonts() {
                for (const need of this.project?.fontNeeds ?? []) {
                    const size = this.sizeHere(need);
                    if (size !== null && !(await this.setFontSize(need, { size, percent: need.percent }))) return false;
                }
                return true;
            },

            // a font asked for a variant of a style of the page's appearance: Add a font opened; the font added goes there.
            // style null: the form opened alone, as for the appearance a page is to be given
            askFont(style, index, insert = false) {
                this.fontAsk = { n: (this.fontAsk?.n ?? 0) + 1, appearance: this.page?.appearance ?? null, style, index, insert };
                return this.openFontForm();
            },

            // Add a font opened, in place of the pane beside the panel: a name no need has, DejaVuSans where the computer has it,
            // the values given over them (the agent's)
            async openFontForm(values = {}) {
                const taken = new Set((this.project?.fontNeeds ?? []).map((need) => need.name.toLowerCase()));
                let name = 'body';
                for (let k = 2; taken.has(name); ++k) name = `font${k}`;
                this.fontForm = { name, postscript: '', size: { value: 16, unit: 'px' }, bits: 4, letters: '0123456789', filter: '', ...(this.fontForm ?? {}), ...values };
                if (values.name === undefined && taken.has(this.fontForm.name.toLowerCase())) this.fontForm.name = name;
                this.palette = false;
                await this.loadFaces();
                if (this.fontForm && !this.fontForm.postscript)
                    this.fontForm.postscript = (this.faces ?? []).find((one) => one.postscript === 'DejaVuSans')?.postscript ?? '';
                return true;
            },

            closeFontForm() {
                this.fontForm = null, this.fontAsk = null;
                if (this.proposal?.kind === 'font') this.proposal = null;
                clearTimeout(this.raw.sampleTimer);
                if (this.sampling) {
                    this.sampling = null;
                    this.raw.preview?.font('dgx_font_sample', null);
                    this.giveAll(); // the page's own files again
                }
            },

            // the panel as the sample of the font the form says, a moment after its last change
            sampleSoon() {
                clearTimeout(this.raw.sampleTimer);
                if (this.fontForm && this.canMakeFonts) this.raw.sampleTimer = setTimeout(() => this.sampleFont(), 500);
            },

            // the font the form says made by the server under the name sample, of the letters of the page open, and the
            // page drawn with it as the first font of every style; no file of the project touched. False where no font is made
            async sampleFont() {
                const one = this.fontFormFont(), host = this.raw.host, file = this.files[this.current];
                if (!one || !this.canMakeFonts || !file || !/^[A-Za-z0-9][A-Za-z0-9_.+-]{0,62}$/.test(one.postscript ?? '') || sizeWrong(one.size, one.percent, one.unit, one.pixels))
                    return false;
                const letters = [...new Set([...lettersOfText(this.current, file.text), ...one.letters])].join('').replace(/["\\$;\u0000-\u001f\u007f]/g, '');
                const asked = { name: 'sample', size: one.pixels ?? one.size, bits: one.bits, postscript: one.postscript, letters: letters || '0' };
                let made;
                try {
                    made = await host.makeFonts([asked]);
                } catch {
                    return false;
                }
                const encoded = made?.files?.dgx_font_sample;
                if (!encoded || !this.fontForm) return false;
                const verdict = this.raw.preview.font('dgx_font_sample', Uint8Array.from(atob(encoded), (c) => c.charCodeAt(0)));
                if (verdict?.code !== 0) return false;
                const face = (this.faces ?? []).find((entry) => entry.postscript === one.postscript);
                this.sampling = { face: face ? `${face.family} · ${face.style}` : one.postscript, size: one.size };
                this.giveAll();
                return true;
            },

            // the font the form says, as Add the font takes it: its size counted, the folder of the page open's component
            fontFormFont() {
                const form = this.fontForm;
                if (!form) return null;
                const { size, percent, unit, pixels } = this.sizePlan(form.size);
                const folder = this.page?.from?.split('/CMakeLists.txt:')[0];
                return { name: form.name.trim(), postscript: form.postscript, size, percent, ...(unit === 'pt' ? { unit, pixels } : {}), bits: +form.bits, letters: form.letters,
                         folder: this.project?.components.includes(folder) ? folder : this.project?.components[0] ?? '' };
            },

            // the styles of the appearances the builder holds that name a font
            fontUsers(name) {
                this.version;
                const users = [], looks = new Set([...(this.project?.appearances ?? []).map((one) => one.path),
                                                   ...(this.project?.pages ?? []).map((page) => page.appearance)].filter(Boolean));
                for (const path of looks) {
                    const file = this.files[path];
                    if (!file || file.missing) continue;
                    let doc;
                    try {
                        doc = JSON.parse(file.text);
                    } catch {
                        continue;
                    }
                    for (const [style, body] of Object.entries(doc?.styles ?? {}))
                        if ((body?.fonts ?? []).some((one) => one === name || one?.font === name)) users.push(`${path}: ${style}`);
                }
                return users;
            },

            // a font taken out of its component's CMakeLists, its texts' line with it; refused while a style names it
            async removeFont(name) {
                const need = this.project?.fontNeeds.find((one) => one.name === name), host = this.raw.host;
                if (!need?.from) return false;
                const users = this.fontUsers(name);
                if (users.length) {
                    this.say('the font {0} is named by {1}: change those styles first', [name, users.join(', ')], true);
                    return false;
                }
                const lists = need.from.split(':')[0];
                let made;
                try {
                    made = host.removeFont ? await host.removeFont({ lists, name }) : await removeFontByFiles(host, { lists, name });
                } catch (error) {
                    this.say('the font {0} not taken out: {1}', [name, String(error?.message ?? error)], true);
                    return false;
                }
                this.project.fontNeeds = this.project.fontNeeds.filter((one) => one !== need);
                delete this.fontsNow[name];
                this.say('the font {0} taken out of {1}', [name, lists]);
                this.wrote(made);
                await this.makeFonts();
                return true;
            },

            // what Make an appearance would write, of the page open: {path, word, lists, call, wrong}
            // what Begin a names file would write for the page open: {path, word, lists, call, lines, text, wrong}; the lines
            // of every name the page uses now, by the rule, so that the page is taken the moment it has the file
            newNamesPlan(name) {
                this.version;
                const page = this.page, folder = page?.from?.split('/CMakeLists.txt:')[0] ?? '';
                const path = `${folder}/${name}.txt`, lists = `${folder}/CMakeLists.txt`;
                const word = page?.path.startsWith(folder + '/') ? page.path.slice(folder.length + 1) : null;
                const used = this.raw.preview && this.raw.doc ? this.raw.preview.namesMissing('') : [];
                const lines = used.map((entry) => this.missingLine(entry)).filter(Boolean);
                let wrong = null;
                if (!this.canAddNames || !word) wrong = ['the page has a call of its own component, and no names file'];
                else if (!PAGE_NAME.test(name) || /^dgx_/i.test(name)) wrong = ['a name of C of at most 23 characters, not of dgx_'];
                else if (this.files[path] || this.project.namesFiles.some((one) => one.path === path)) wrong = ['{0}: a file there already', path];
                const call = page ? pageCall(word?.replace(/\.json$/, '') ?? '', `${name}.txt`, page.appearance?.startsWith(folder + '/') ? page.appearance.slice(folder.length + 1) : null) : '';
                return { path, word, lists, call, lines: lines.map((one) => one.join(' ')), text: namesFile.addLines('', lines), wrong };
            },

            // a names file begun for the page open, of the names it uses now; NAMES put into its call
            // stay: the widget selected and its tab kept, as where a picture's row begins it
            async addNames(name, stay = false) {
                const plan = this.newNamesPlan(name), host = this.raw.host, selection = [...this.selection];
                if (plan.wrong) {
                    this.say(plan.wrong[0], plan.wrong.slice(1), true);
                    return false;
                }
                const folder = plan.lists.slice(0, -'/CMakeLists.txt'.length), asked = { folder, page: plan.word, name, text: plan.text };
                let made;
                try {
                    made = host.addNames ? await host.addNames(asked) : await addNamesByFiles(host, asked);
                } catch (error) {
                    this.say('{0}: not made: {1}', [plan.path, String(error?.message ?? error)], true);
                    return false;
                }
                this.page.names = plan.path;
                this.files[plan.path] = fileState(new TextEncoder().encode(plan.text), null);
                this.choose(this.current);
                if (stay) this.select(selection);
                else this.setTab('names');
                this.say('{0} begun, and {1}', [plan.path, made.call]);
                this.wrote(made);
                return true;
            },

            newAppearancePlan(name) {
                const page = this.page, folder = page?.from?.split('/CMakeLists.txt:')[0] ?? '';
                const path = `${folder}/${name}.json`, lists = `${folder}/CMakeLists.txt`;
                const word = page?.path.startsWith(folder + '/') ? page.path.slice(folder.length + 1) : null;
                let wrong = null;
                if (!this.canAddAppearance || !word) wrong = ['the page has a call of its own component, and no appearance'];
                else if (!PAGE_NAME.test(name) || /^dgx_/i.test(name)) wrong = ['a name of C of at most 23 characters, not of dgx_'];
                else if (this.files[path] || this.project.appearances.some((one) => one.path === path)) wrong = ['{0}: a file there already', path];
                return { path, word, lists, call: `dgx_ui_appearance(${name}.json)`, wrong };
            },

            // an appearance made for the page open: four colours of the painter and a style "text" of the project's first
            // font, if it has one; its call before the page's, and the page's call given APPEARANCE
            async addAppearance(name) {
                const plan = this.newAppearancePlan(name), host = this.raw.host;
                if (plan.wrong) {
                    this.say(plan.wrong[0], plan.wrong.slice(1), true);
                    return false;
                }
                // a style of the project's first font; with none, no style: the texts keep the program's until a font is added
                const font = this.project.fontNeeds[0]?.name;
                const doc = { 'dgx-ui': 1, name, colors: { paper: '#12161e', ink: '#e8e8de', fill: '#2c3c56', border: '#44556a', accent: '#f0a03c' },
                              ...(font ? { styles: { text: { fonts: [font] } } } : {}) };
                const text = appearance.write(read(JSON.stringify(doc)).doc).text;
                const folder = plan.lists.slice(0, -'/CMakeLists.txt'.length), asked = { folder, page: plan.word, name, text };
                let made;
                try {
                    made = host.addAppearance ? await host.addAppearance(asked) : await addAppearanceByFiles(host, asked);
                } catch (error) {
                    this.say('{0}: not made: {1}', [plan.path, String(error?.message ?? error)], true);
                    return false;
                }
                for (const page of this.project.pages) {
                    const [file, line] = page.from?.split(':') ?? [];
                    if (file === plan.lists && +line >= +made.from.split(':')[1]) page.from = `${file}:${+line + 1}`; // a line put before them
                }
                this.page.appearance = plan.path, this.page.from = made.page_from;
                this.project.appearances.push({ path: plan.path, names: null, from: made.from, prefix: null });
                this.files[plan.path] = fileState(new TextEncoder().encode(text), 'appearance');
                this.choose(this.current);
                if (this.proposal?.kind === 'appearance') this.proposal = null;
                this.setTab('appearance');
                this.say('{0} made, and {1}', [plan.path, made.call]);
                this.wrote(made);
                return true;
            },

            async giveFonts() {
                const preview = this.raw.preview;
                for (const one of this.verdicts.fonts) if (one.verdict.code === 0) preview.font(one.name, null);
                this.verdicts.fonts = [];
                const dir = this.project?.fontDir;
                if (!dir) return;
                const host = this.raw.host;
                const index = textOf(await host.read(`${dir}/${FONTS_INDEX}`)) ?? '';
                this.verdicts.fonts = await preview.fonts(index, (file) => host.read(`${dir}/${file}`));
            },

            // the pictures DGX made by the project's needs, by their index, as the fonts: the panel reads the board's bytes
            async givePictures() {
                const preview = this.raw.preview;
                for (const one of this.verdicts.pictures) if (one.verdict.code === 0) preview.picture(one.name, null);
                this.verdicts.pictures = [];
                const dir = this.project?.imageDir;
                if (!dir) return;
                const host = this.raw.host;
                const index = textOf(await host.read(`${dir}/${IMAGES_INDEX}`)) ?? '';
                this.verdicts.pictures = await preview.pictures(index, (file) => host.read(`${dir}/${file}`));
            },

            // ---- a picture imported: PNG files made a file of DGX by the project's own DGX, through the server ----

            // the import offered: the server makes the file with DGX's writer of the project; a page opened from the disk
            // has no writer
            canImport() {
                return typeof this.raw.host?.image === 'function';
            },

            // PNG files chosen or dropped: [{name, bytes}]; their colours counted, the depth they take, the file made
            async importStart(files) {
                if (!this.canImport()) {
                    this.say('DGX\'s writer of the project makes a picture: open the project through dgx_ui_serve.py or dgx_ui_mcp.py.', [], true);
                    return false;
                }
                if (!files.length) return false;
                this.importCancel();
                const pixelsOf = this.raw.pixelsOf ?? pixelsOfPng;
                const colors = new Set();
                let transparent = false, partly = false;
                for (const file of files) {
                    let pixels;
                    try {
                        pixels = await pixelsOf(file.bytes);
                    } catch (error) {
                        this.say('{0}: not a picture the browser reads: {1}', [file.name, error.message ?? String(error)], true);
                        return false;
                    }
                    for (let at = 0; at < pixels.rgba.length; at += 4) {
                        const alpha = pixels.rgba[at + 3];
                        partly ||= alpha > 0 && alpha < 255;
                        if (alpha < 128) transparent = true;
                        else if (colors.size <= 257) colors.add(pixels.rgba[at] << 16 | pixels.rgba[at + 1] << 8 | pixels.rgba[at + 2]);
                    }
                }
                const taken = new Set(this.namesRows.filter((row) => row.table === 'picture').map((row) => row.words[1]));
                let name = pictureName(files[0].name);
                for (let k = 2; taken.has(name); ++k) name = `${pictureName(files[0].name)}_${k}`;
                const colorsOf = this.raw.look ? valueOf(this.raw.look, 'colors') : null;
                const paper = colorsOf ? stringOf(valueOf(colorsOf, 'paper')) : null;
                const kind = pictureKind(colors.size, transparent, partly);
                this.importing = { files, colors: colors.size, transparent, partly, soft: partly, mask: kind.mask, name, bits: kind.bits, reduce: false,
                                   dither: false, ink: null, background: typeof paper === 'string' && /^#[0-9a-fA-F]{6}$/.test(paper) ? paper.slice(1) : '000000',
                                   made: null, said: null, given: false };
                await this.importMake();
                return true;
            },

            // the file made again by DGX's writer with the options as they are; the panel given its bytes
            async importMake() {
                const one = this.importing;
                if (!one) return;
                const background = one.bits === 16 && one.transparent && !one.soft ? one.background : null;
                try {
                    const made = await this.raw.host.image(one.files.map((file) => file.bytes),
                                                           { bits: one.bits, reduce: one.reduce && !one.soft, dither: one.dither, ink: one.bits === 1 ? one.ink : null,
                                                             background, mask: one.soft && one.mask });
                    if (this.importing !== one) return;
                    one.made = Vue.markRaw(made), one.said = null;
                    const verdict = this.raw.preview.picture(one.name, made);
                    one.given = verdict.code === 0;
                    if (!one.given) one.said = verdict.said;
                } catch (error) {
                    if (this.importing !== one) return;
                    one.made = null, one.said = error.message ?? String(error);
                }
                if (this.current) this.giveAll();
            },

            async importSet(key, value) {
                const one = this.importing;
                if (!one || !['name', 'bits', 'reduce', 'dither', 'ink', 'background', 'soft'].includes(key)) return;
                if (key === 'soft' && !one.partly) return;
                if (key === 'name' && one.given) this.raw.preview.picture(one.name, null), one.given = false;
                one[key] = value;
                if (key === 'soft') Object.assign(one, pictureKind(one.colors, one.transparent, value)); /* the kind and depth its edges take */
                if (key === 'bits' && one.soft && (one.mask ? value !== 4 && value !== 8 : value !== 16)) one.bits = one.mask ? 4 : 16;
                await this.importMake();
            },

            // the widgets of the page that show the picture being imported, and those of them a look other than the
            // soft pictures' draws: a mask and 16 bits with soft edges are drawn by soft_picture alone
            importUsers() {
                const one = this.importing, doc = this.raw.doc;
                if (!one || !doc) return { all: [], other: [] };
                const all = widgets(doc).filter(({ widget }) => stringOf(valueOf(widget, 'picture')) === one.name);
                const other = all.filter(({ widget }) => (stringOf(valueOf(widget, 'look')) ?? kindOf(widget)) !== 'soft_picture');
                return { all: all.map((user) => user.path), other: other.map((user) => user.path) };
            },

            // those widgets given the look soft_picture, and the names file its line when it has none
            importDrawSoft() {
                const paths = this.importUsers().other;
                if (!paths.length) return false;
                if (!this.namesRows.some((row) => row.table === 'look' && row.words[1] === 'soft_picture') && !this.addNamesLine(['look', 'soft_picture'])) return false;
                return this.edit((doc) => {
                    for (const path of paths) description.setKey(doc, path, 'look', 'soft_picture');
                    return [...this.selection];
                });
            },

            // the weight the picture takes: its file in flash, its tables in RAM
            importWeight() {
                const one = this.importing;
                if (!one?.made) return null;
                const count = new DataView(one.made.buffer, one.made.byteOffset).getUint16(8, true);
                return { flash: one.made.length, ram: count * (PICTURE_RAM + (one.made[6] <= 8 || one.soft ? IMAGE_RAM : 0)), count };
            },

            // the import taken: the PNG files beside the file of needs, its line there, the names file's line; written at a
            // save. Refused in words: no file of needs, no names file, a name of no C or taken
            async importAccept() {
                const one = this.importing;
                if (!one?.made) return false;
                const needs = this.project.needsFiles[0];
                if (!needs) {
                    this.say('no file of pictures\' needs: add dgx_image_needs_file(images.txt) to main/CMakeLists.txt, then open the project again', [], true);
                    return false;
                }
                if (!this.page?.names) {
                    this.say('the page has no names file: its line picture {0} @{0} has nowhere to go', [one.name], true);
                    return false;
                }
                if (!/^[A-Za-z_][A-Za-z0-9_]*$/.test(one.name) || one.name.startsWith('dgx_')) {
                    this.say('"{0}": a picture\'s asset is a name of C, not of dgx_', [one.name], true);
                    return false;
                }
                if (!this.files[needs]) this.files[needs] = fileState(await this.raw.host.read(needs), null);
                const file = this.files[needs], folder = needs.split('/').slice(0, -1).join('/');
                const lines = (file.missing ? '' : file.text).split('\n');
                if (lines.some((line) => line.trim().split(/\s+/)[0] === one.name)) {
                    this.say('"{0}": the file of needs has a need of that name already', [one.name], true);
                    return false;
                }
                const quote = (path) => (/\s/.test(path) ? `"${path}"` : path);
                const pngs = one.files.map((_, k) => `images/${one.name}${one.files.length > 1 ? `_${k}` : ''}.png`);
                const words = [one.name, 'PNG', ...pngs.map(quote), 'BITS', String(one.bits)];
                if (one.soft && one.mask) words.push('MASK');
                if (one.reduce && !one.soft) words.push('REDUCE');
                if (one.dither) words.push('DITHER');
                if (one.bits === 1 && one.ink) words.push('INK', one.ink.toUpperCase());
                if (one.bits === 16 && one.transparent && !one.soft) words.push('BACKGROUND', one.background);
                if (!this.addNamesLine(['picture', one.name, '@' + one.name])) return false;
                const before = file.missing ? '' : file.text;
                file.text = before + (before && !before.endsWith('\n') ? '\n' : '') + words.join(' ') + '\n', file.missing = false;
                one.files.forEach((png, k) => (this.raw.pending[joinPath(folder, pngs[k])] = png.bytes));
                this.pendingCount = Object.keys(this.raw.pending).length;
                this.say('picture {0}: its PNG, its need and its name written at a save', [one.name]);
                this.importing = null; // the preview keeps its bytes until the next build gives the board's
                // the widget it was imported for takes it
                const widget = this.importFor && this.raw.doc ? widgetAt(this.raw.doc, this.importFor) : null;
                if (widget && this.raw.format.keys.find((entry) => entry.key === 'picture')?.kinds.includes(kindOf(widget))) {
                    this.select(this.importFor);
                    this.setKey('picture', one.name);
                }
                this.importFor = null;
                return one.name;
            },

            // what an import still lacks before it can begin: the page's names file, a file of pictures' needs
            importNeeds() {
                return [...(this.page?.names ? [] : ['names']), ...(this.project?.needsFiles?.length ? [] : ['images'])];
            },

            // a file of pictures' needs begun, empty, in the page open's component, its call at the end of its CMakeLists
            async addImages() {
                const host = this.raw.host, folder = this.page?.from?.split('/CMakeLists.txt:')[0];
                if (!folder || !this.project.components.includes(folder) || this.project.needsFiles.length) return false;
                let made;
                try {
                    made = host.addImages ? await host.addImages({ folder }) : await addImagesByFiles(host, { folder });
                } catch (error) {
                    this.say('{0}: not made: {1}', [`${folder}/images.txt`, String(error?.message ?? error)], true);
                    return false;
                }
                this.project.needsFiles.push(made.path);
                this.files[made.path] = fileState(new Uint8Array(0), null);
                this.say('{0} begun, and {1} at the end of {2}', [made.path, made.call, `${folder}/CMakeLists.txt`]);
                this.wrote(made);
                return true;
            },

            importCancel() {
                if (this.importing?.given) this.raw.preview.picture(this.importing.name, null);
                this.importing = null;
                if (this.current) this.giveAll();
            },

            async setFontDir(dir) {
                if (!this.project.fontDirs.some((one) => one.dir === dir)) return;
                this.project.fontDir = dir;
                await this.giveFonts();
                if (this.current) this.giveAll();
            },

            // the screen a page is drawn on: the one its description was made for, the board's of the project's preset,
            // the last chosen
            screenFor() {
                const own = builderOf(this.raw.doc ?? { t: 'object', entries: [] }).screen;
                if (validScreen(own)) return { ...own };
                const board = this.project?.boardScreen;
                if (board) return { width: board.width, height: board.height, depth: board.depth, unit: this.screen.unit };
                return { ...this.screen };
            },

            choose(path) {
                const page = this.project?.pages.find((one) => one.path === path);
                if (!page) return false;
                this.example = null, this.startRefused = []; // a page chosen leaves the example looked at
                if (page.appearance !== this.page?.appearance) this.pick = [];
                if (page.names !== this.page?.names) this.namesPick = [];
                this.current = path, this.view = 'page', this.text = 'page', this.cursor = null, this.trying = false, this.events = [];
                this.loadText();
                this.selection = [];
                const screen = this.screenFor();
                this.screen = { width: screen.width, height: screen.height, depth: screen.depth, unit: screen.unit };
                this.giveScreen();
                this.lacks = [];
                this.checkLacks();
                return true;
            },

            // a page read at run time: the names file and appearance it is tried on
            setPageFiles(names, appearance) {
                const page = this.page;
                if (!page || page.from) return;
                page.names = names || null, page.appearance = appearance || null;
                for (const path of [page.names, page.appearance]) if (path && !this.files[path]) this.files[path] = fileState(null, false);
                this.giveAll();
            },

            historyOf(path = this.current) {
                if (!this.raw.histories.has(path)) this.raw.histories.set(path, new History());
                return this.raw.histories.get(path);
            },

            // the page's text read into the document; its spans when it is the builder's writing
            loadText() {
                const file = this.files[this.current];
                this.raw.spans = [];
                if (file.illFormed) {
                    this.raw.doc = null, this.readError = { at: file.illFormed.at, byte: file.illFormed.byte, why: 'not UTF-8' };
                } else if (file.missing && file.text === '') {
                    this.raw.doc = null, this.readError = { at: 0, byte: 0, why: 'no such file' };
                } else {
                    const said = read(file.text);
                    if (said.ok) {
                        this.raw.doc = Vue.markRaw(said.doc), this.readError = null;
                        const written = write(said.doc);
                        if (written.text === file.text) this.raw.spans = written.spans;
                    } else {
                        this.raw.doc = null, this.readError = { at: said.at, byte: said.byte, why: said.why };
                    }
                }
                this.version++;
            },

            // pixels a point on the screen shown: for a rule of dgx_fonts_scale() its scale, a fraction the page grows by with
            // its fonts in pt, as on the board; else the screen's own unit
            unitOf(rule) {
                return (sixteenthsOf(rule, this.screen) ?? this.screen.unit * 16) / 16;
            },

            giveScreen() {
                const { width, height, depth, unit } = this.screen;
                if (this.raw.preview.screen(width, height, depth, this.unitOf(this.project?.scale)) !== 0)
                    this.say('the screen {0}x{1}, depth {2}, {3} a point, not taken', [width, height, depth, unit], true);
                this.giveAll();
            },

            // the names, the appearance and the page given again, in that order; the fonts stay. An appearance made by
            // dgx_ui_appearance() is read on its own names file, or by the rule with none, as dgx_ui_c -a reads it
            giveAll() {
                const page = this.page;
                if (!page || this.example) return; // an example looked at holds the panel until it is left
                const said = this.giveFiles(page);
                this.verdicts.names = said.names, this.verdicts.appearance = said.appearance;
                this.loadAppearance();
                this.givePage();
            },

            // the names file and the appearance of a page given to the module; their verdicts. A picture being imported
            // is given with the line it takes, picture <name> @<name>, when the file has no picture of the name: the panel
            // draws it before it is taken; the file itself is not changed
            giveFiles(page) {
                const preview = this.raw.preview;
                const textAt = (path) => (path && this.files[path] && !this.files[path].missing ? this.files[path].text : null);
                const one = this.importing, namesText = textAt(page.names) ?? (page.names ? '' : null);
                const pending = one?.given && namesText !== null && /^[A-Za-z_][A-Za-z0-9_]*$/.test(one.name) &&
                                !namesText.split('\n').some((line) => { const words = line.trim().split(/\s+/); return words[0] === 'picture' && words[1] === one.name; });
                const names = page.names ? preview.names(pending ? `${namesText.replace(/\n?$/, '\n')}picture ${one.name} @${one.name}\n` : textAt(page.names)) : null;
                if (!page.names) preview.names(null);
                const made = this.project.appearances.find((one) => one.path === page.appearance);
                const itsNames = made && made.from ? (made.names ? textAt(made.names) : null) : undefined;
                if (this.sampling) return { names, appearance: this.giveSample(page, textAt(page.appearance), itsNames) };
                const verdict = page.appearance ? preview.appearance(textAt(page.appearance), itsNames) : (preview.appearance(null), null);
                return { names, appearance: verdict };
            },

            // the appearance of a page given with the font sample first in every style, a copy: with none, the colours of
            // Make an appearance and a style of each name the page uses; the names files given the font's line
            giveSample(page, text, itsNames) {
                const preview = this.raw.preview, line = 'font sample dgx_font_sample\n';
                let doc = null;
                try {
                    doc = text === null ? null : JSON.parse(text);
                } catch {
                    doc = null;
                }
                if (doc && typeof doc === 'object') {
                    for (const style of Object.values(doc.styles ?? {}))
                        if (style && Array.isArray(style.fonts)) style.fonts = ['sample', ...style.fonts.slice(1)];
                } else {
                    const used = Array.isArray(this.tables.style) ? this.tables.style : [];
                    doc = { 'dgx-ui': 1, name: 'sample', colors: { paper: '#12161e', ink: '#e8e8de', fill: '#2c3c56', border: '#44556a', accent: '#f0a03c' },
                            styles: Object.fromEntries(['text', ...used].map((name) => [name, { fonts: ['sample'] }])) };
                }
                if (page.names) {
                    const names = this.files[page.names];
                    preview.names(`${(names && !names.missing ? names.text : '').replace(/\n?$/, '\n')}${line}`);
                }
                return preview.appearance(JSON.stringify(doc), typeof itsNames === 'string' ? `${itsNames.replace(/\n?$/, '\n')}${line}` : itsNames);
            },

            // the appearance of the page open read into its document, what the module says it may say, and the entry its
            // verdict stops in when its text is the builder's writing
            loadAppearance() {
                const path = this.page?.appearance, file = path ? this.files[path] : null;
                this.raw.look = null, this.raw.lookSpans = [], this.appearanceError = null, this.appearanceAt = null;
                this.raw.lookFormat = Vue.markRaw(this.raw.preview.appearanceFormat());
                if (file && file.illFormed) {
                    this.appearanceError = { at: file.illFormed.at, byte: file.illFormed.byte, why: 'not UTF-8' };
                } else if (file && !file.missing) {
                    const said = read(file.text);
                    if (said.ok) {
                        this.raw.look = Vue.markRaw(said.doc);
                        const written = appearance.write(said.doc);
                        if (written.text === file.text) this.raw.lookSpans = written.spans;
                        const verdict = this.verdicts.appearance;
                        if (verdict && verdict.code > 0) this.appearanceAt = appearance.entryAtByte(this.raw.lookSpans, verdict.offset);
                    } else {
                        this.appearanceError = { at: said.at, byte: said.byte, why: said.why };
                    }
                }
                this.version++;
            },

            givePage() {
                const preview = this.raw.preview, file = this.files[this.current];
                if (file.illFormed) {
                    preview.page(null);
                    this.verdicts.page = { code: SYNTAX, offset: file.illFormed.byte, name: '', said: 'not UTF-8' };
                } else {
                    this.verdicts.page = preview.page(file.text);
                }
                this.tables = preview.tables();
                this.fontsSoon();
                const names = this.page?.names ? this.files[this.page.names] : null;
                this.namesMissing = names ? preview.namesMissing(names.missing ? '' : names.text) : [];
                this.notes = preview.notes();
                this.shown = preview.shown();
                this.refusedPath = this.verdicts.page.code > 0 && !file.illFormed ? this.locate(this.verdicts.page) : null;
                this.giveShownValues();
                this.wakeAt = 0, this.box = null;
            },

            // the values for the panel written into the trees loaded, as the program writes its variables: a page given
            // again, or one an action opened, starts them at 0
            giveShownValues() {
                for (const [name, value] of Object.entries(this.shownValues)) this.raw.preview.value(name, value);
            },

            // a value of a name for the panel alone: a whole number within int32, or empty, 0 again; nothing is written
            // into the page
            setShownValue(name, text) {
                const preview = this.raw.preview, typed = String(text).trim();
                if (!preview || typeof name !== 'string' || !name) return false;
                if (typed === '') {
                    delete this.shownValues[name];
                    preview.value(name, 0);
                } else {
                    if (!/^-?[0-9]+$/.test(typed) || Number(typed) > 2147483647 || Number(typed) < -2147483648) return false;
                    this.shownValues[name] = Number(typed);
                    preview.value(name, this.shownValues[name]);
                }
                this.wakeAt = 0;
                return true;
            },

            // the widget a refusal stops in: by the spans of the text as the builder writes it, the text given again
            // in that form when it is in another, as the loader judges both alike
            locate(verdict) {
                const doc = this.raw.doc;
                if (!doc) return null;
                if (this.raw.spans.length) return description.pathAtByte(this.raw.spans, verdict.offset);
                const written = write(doc), preview = this.raw.preview;
                const again = preview.page(written.text);
                preview.page(this.files[this.current].text);
                return again.code === verdict.code ? description.pathAtByte(written.spans, again.offset) : null;
            },

            // an edit of the document: the operation gives the path to select after it, null when it changed nothing
            edit(operation, fold = null) {
                const doc = this.raw.doc;
                if (!doc || !this.current) return false;
                const before = { text: this.files[this.current].text, selection: [...this.selection] };
                let selection;
                try {
                    selection = operation(doc);
                } catch (error) {
                    this.say('{0}', [error.message], true);
                    this.loadText();
                    return false;
                }
                if (!selection) return false;
                this.historyOf().record(before, fold);
                this.selection = selection;
                this.rewrite();
                return true;
            },

            rewrite() {
                const file = this.files[this.current];
                const written = write(this.raw.doc);
                file.text = written.text, file.byBuilder = true, file.illFormed = null;
                this.raw.spans = written.spans, this.readError = null;
                this.version++;
                this.givePage();
            },

            select(path) {
                if (!this.raw.doc || !widgetAt(this.raw.doc, path)) return false;
                this.selection = [...path];
                this.place();
                return true;
            },

            // the widget before or after the selection in the tree's order
            selectNext(by) {
                const tree = this.tree, at = tree.findIndex((one) => samePath(one.path, this.selection));
                const next = tree[Math.max(0, Math.min(tree.length - 1, at + by))];
                return next ? this.select(next.path) : false;
            },

            // the deepest widget drawn under a pixel of the panel, by the boxes of the layout: every widget, not only
            // those that answer to a finger; none while a page an action opened is on the screen
            selectAt(x, y) {
                const preview = this.raw.preview, doc = this.raw.doc;
                if (!doc || this.shown !== '' || this.verdicts.page?.code !== 0) return false;
                const count = preview.count();
                if (count !== widgets(doc).length) return false;
                const boxes = [];
                const inside = (box) => x >= box.x && y >= box.y && x < box.x + box.w && y < box.y + box.h;
                let found = -1;
                for (let i = 0; i < count; ++i) {
                    const one = preview.widget(i);
                    boxes.push(one);
                    let holds = one.shown && inside(one);
                    for (let parent = one.parent; holds && parent >= 0 && parent < i; parent = boxes[parent].parent) holds = inside(boxes[parent]);
                    if (holds) found = i;
                }
                if (found < 0 || !this.select(pathOf(doc, found))) return false;
                this.setTab('properties');
                return true;
            },

            // the selection's box on the panel, as the last layout laid it
            place() {
                const preview = this.raw.preview, doc = this.raw.doc;
                this.box = null;
                if (!doc || this.shown !== '' || this.verdicts.page?.code !== 0) return;
                const index = indexOf(doc, this.selection);
                if (index < 0 || preview.count() !== widgets(doc).length) return;
                const one = preview.widget(index);
                if (one) this.box = { x: one.x, y: one.y, w: one.w, h: one.h, shown: one.shown };
            },

            // the time given: the page drawn where it changed, its events read; true when pixels were written
            paint(now) {
                const preview = this.raw.preview;
                if (!preview || (!this.current && !this.example) || now < this.wakeAt) return false;
                const drew = preview.paint(now);
                this.raw.laid = `${this.version}|${this.screen.width}x${this.screen.height}`; // the layout of the page as it is now
                this.wakeAt = now + Math.min(preview.wake(now), WAKE_MOST);
                // a value changed on the page's own tree: the value it has now, after the word
                const events = preview.events().map((line) => {
                    const changed = /^told (\d+) CHANGED$/.exec(line);
                    return changed ? `${line} ${preview.widget(+changed[1])?.value ?? ''}`.trim() : line;
                });
                if (events.length) {
                    this.events.push(...events);
                    if (this.events.length > EVENTS_KEPT) this.events.splice(0, this.events.length - EVENTS_KEPT);
                }
                const shownNow = preview.shown();
                if (shownNow !== this.shown) this.shown = shownNow, this.notes = preview.notes(), this.giveShownValues();
                this.place();
                if (drew) ++this.drawn;
                return drew;
            },

            image() {
                return this.raw.preview?.image() ?? null;
            },

            // ---- the properties ----

            fold(key) {
                return `${this.current}|${this.selection.join('.')}|${key}`;
            },

            setKey(key, value, fold = null) {
                const path = this.selection;
                return this.edit((doc) => description.setKey(doc, path, key, value), fold);
            },

            removeKey(key) {
                const path = this.selection, widget = this.selected;
                if (!widget || !widget.entries.some(([name]) => name.value === key)) return false;
                return this.edit((doc) => description.removeKey(doc, path, key));
            },

            // a number field: empty, the key removed; a number as JSON writes one, set as typed, or a percent, "50%", a
            // string; anything else waits, nothing set, so that no NaN reaches the document
            setNumber(key, typed, fold = null) {
                const text = String(typed).trim();
                if (text === '') return this.removeKey(key);
                const node = typedNode(text);
                return node === null ? false : this.setKey(key, node, fold);
            },

            // a pair of numbers or percents: both empty, the key removed; one empty or of neither, it waits
            setPair(key, first, second, fold = null) {
                const one = String(first).trim(), two = String(second).trim();
                if (one === '' && two === '') return this.removeKey(key);
                const nodes = [typedNode(one), typedNode(two)];
                return nodes.includes(null) ? false : this.setKey(key, nodes, fold);
            },

            // a number made a percent, or a percent its number: of a field, or of one of a pair's two by index
            togglePercent(key, index = null) {
                const field = this.fields.find((one) => one.key === key);
                if (!field || !field.present) return false;
                const flip = (node) => {
                    if (node?.t === 'number') return `${node.raw}%`;
                    if (node?.t === 'string' && PERCENT.test(node.value)) return typedNode(node.value.slice(0, -1));
                    return null;
                };
                if (index === null) {
                    const flipped = flip(field.raw);
                    return flipped === null ? false : this.setKey(key, flipped);
                }
                if (field.raw?.t !== 'array' || field.raw.items.length !== 2) return false;
                const items = [...field.raw.items], flipped = flip(items[index]);
                if (flipped === null) return false;
                items[index] = flipped;
                return this.setKey(key, items);
            },

            toggleWord(key, word) {
                const now = this.fields.find((field) => field.key === key)?.value;
                const words = Array.isArray(now) ? now.filter((one) => typeof one === 'string') : [];
                // a box lays its widgets in a column or in a row, never both: the one checked takes the other's place
                const other = key === 'flags' && { column: 'row', row: 'column' }[word];
                const next = words.includes(word) ? words.filter((one) => one !== word) : [...words.filter((one) => one !== other), word];
                return next.length ? this.setKey(key, next) : this.removeKey(key);
            },

            // ---- the operations of the tree ----

            // a widget of a kind: a child of the selection when it holds children, else after it in its parent; a kind
            // that takes a text is given its word; one the loader finds no look for is given "look": null in the same
            // step, by the loader's own verdict
            // where Add puts a widget: 'into' the box selected, 'after' the widget selected; nothing: into a box, else after
            // keys: the element's own keys of a start, for a kind (a chart, an own of the look chart); else the kind's starter
            addChild(kind, where = null, keys = null) {
                const doc = this.raw.doc, format = this.raw.format;
                if (!doc || !format.kinds.includes(kind)) return false;
                const box = this.holding.includes(kindOf(this.selected));
                if (where === 'into' && !box) return this.say('{0} holds no widgets: a widget goes after it', [kindOf(this.selected)], true), false;
                if (where === 'after' && !this.selection.length) return this.say('the root has no place after it: a widget goes into it', [], true), false;
                let parent = this.selection, at;
                if (where === 'after' || (where !== 'into' && !box)) {
                    if (!this.selection.length) return false;
                    parent = this.selection.slice(0, -1), at = this.selection[this.selection.length - 1] + 1;
                }
                const takes = (key) => format.keys.find((entry) => entry.key === key)?.kinds.includes(kind);
                const extra = Object.fromEntries(Object.entries(keys ?? STARTERS[kind] ?? (takes('text') ? { text: kind } : {})).filter(([key]) => takes(key)));
                if (!this.edit((doc) => description.addChild(doc, parent, kind, extra, at))) return false;
                this.setTab('properties'); // the widget added shown with its properties
                this.makeFontsNow();
                // a look of the starter's that the page's names or appearance have not: the kind's own, in the same step
                if (this.verdicts.page.code > 0 && samePath(this.refusedPath, this.selection) && typeof extra.look === 'string') {
                    description.removeKey(doc, this.selection, 'look');
                    this.rewrite();
                }
                if (this.verdicts.page.code === NO_LOOK && samePath(this.refusedPath, this.selection)) {
                    description.setKey(doc, this.selection, 'look', null);
                    this.rewrite();
                }
                return true;
            },

            remove() {
                const path = this.selection;
                return path.length ? this.edit((doc) => description.remove(doc, path)) : false;
            },

            move(by) {
                const path = this.selection;
                return path.length ? this.edit((doc) => description.move(doc, path, by)) : false;
            },

            wrap() {
                const path = this.selection;
                return this.edit((doc) => description.wrap(doc, path));
            },

            // the kind of the widget the loader stopped at put right, as one step
            mendKind(kind) {
                const path = this.refusedPath;
                if (!path || !this.raw.format?.kinds.includes(kind)) return false;
                return this.edit((doc) => description.setKey(doc, path, 'kind', kind));
            },

            // where the page's text stops the loader or the reader: {line, column}, both from 1; null when it reads and is taken
            refusedPlace() {
                const file = this.files[this.current];
                if (!file) return null;
                if (this.readError) return dgxUiLineColumn(file.text, this.readError.at);
                if (!(this.verdicts.page?.code > 0)) return null;
                return dgxUiLineColumn(file.text, unitOfByte(file.text, this.verdicts.page.offset));
            },

            // the widget selected copied after itself, its children with it, with no "id": the copy selected
            copy() {
                const path = this.selection;
                if (!path.length) return this.say('the root has no place beside it: it is not copied', [], true), false;
                return this.edit((doc) => description.copy(doc, path));
            },

            undo() {
                const history = this.raw.histories.get(this.current);
                const back = history?.undo({ text: this.files[this.current].text, selection: [...this.selection] });
                return back ? (this.restore(back), true) : false;
            },

            redo() {
                const history = this.raw.histories.get(this.current);
                const ahead = history?.redo({ text: this.files[this.current].text, selection: [...this.selection] });
                return ahead ? (this.restore(ahead), true) : false;
            },

            // the state of a file now, as its history keeps one
            snapshot(path) {
                const text = this.files[path].text;
                if (path === this.current) return { text, selection: [...this.selection] };
                if (path === this.page?.appearance) return { text, selection: [...this.pick] };
                if (path === this.page?.names) return { text, selection: [...this.namesPick] };
                return { text, selection: [] };
            },

            // an undo or a redo of the file the undo goes to; a step of several files in all of them, or in none while
            // one of them was changed after it
            step(way) {
                const path = this.undoPath, history = path ? this.raw.histories.get(path) : null;
                if (!history) return false;
                const link = way === 'undo' ? history.undoLink : history.redoLink;
                if (link === null) {
                    const state = history[way](this.snapshot(path));
                    return state ? (this.restore(path, state), true) : false;
                }
                const paths = this.raw.links.get(link) ?? [path];
                const stale = paths.find((one) => {
                    const its = this.raw.histories.get(one);
                    return (way === 'undo' ? its?.undoLink : its?.redoLink) !== link;
                });
                if (stale !== undefined) {
                    if (way === 'undo') this.say('the step is undone in all its files together, and {0} was edited after it: undo there first', [stale], true);
                    else this.say('the step is done again in all its files together, and {0} was edited after its undo: undo there first', [stale], true);
                    return false;
                }
                for (const one of paths) this.restore(one, this.raw.histories.get(one)[way]({ ...this.snapshot(one), link }), false);
                this.giveAll();
                return true;
            },

            undo() {
                return this.step('undo');
            },

            redo() {
                return this.step('redo');
            },

            restore(path, state, give = true) {
                const file = this.files[path];
                file.text = state.text, file.illFormed = null;
                const said = read(state.text);
                if (path === this.current) {
                    this.loadText();
                    file.byBuilder = this.raw.spans.length > 0;
                    this.selection = this.raw.doc && widgetAt(this.raw.doc, state.selection) ? [...state.selection] : [];
                } else if (this.project.appearances.some((one) => one.path === path) || this.project.pages.some((page) => page.appearance === path)) {
                    file.byBuilder = said.ok && appearance.write(said.doc).text === state.text;
                    if (path === this.page?.appearance) this.pick = [...state.selection];
                } else if (this.project.pages.some((page) => page.path === path)) {
                    file.byBuilder = said.ok && write(said.doc).text === state.text;
                } else if (path === this.page?.names) {
                    this.namesPick = [...state.selection];
                }
                if (give) this.giveAll();
            },

            // ---- the texts, by hand ----

            showText(which) {
                const path = which === 'page' ? this.current : this.page?.[which];
                if (!path) return;
                this.view = 'text', this.text = which;
                this.putCursor();
            },

            // the cursor at the byte a verdict or the reader stops at
            putCursor() {
                const which = this.text, path = this.textPath;
                if (!path) return;
                const text = this.files[path].text;
                if (which === 'page' && this.readError) this.cursor = { text: which, at: this.readError.at };
                else {
                    const verdict = this.verdicts[which];
                    this.cursor = verdict && verdict.code > 0 ? { text: which, at: unitOfByte(text, verdict.offset) } : null;
                }
            },

            setText(which, text) {
                const path = which === 'page' ? this.current : this.page?.[which];
                if (!path) return;
                const file = this.files[path];
                this.historyOf(path).record(this.snapshot(path), `${path}|text`);
                file.text = text, file.illFormed = null, file.missing = false, file.byBuilder = false;
                if (which === 'page') {
                    this.loadText();
                    if (!this.raw.doc || !widgetAt(this.raw.doc, this.selection)) this.selection = [];
                    this.givePage();
                } else {
                    this.giveAll();
                }
            },

            // ---- the appearance by its forms ----

            setTab(tab) {
                this.tab = ['page', 'appearance', 'names'].includes(tab) ? tab : 'properties';
            },

            choosePick(pick) {
                this.pick = Array.isArray(pick) ? [...pick] : [];
            },

            // an edit of the appearance's document: the operation gives the entry to show after it, null when it changed
            // nothing; written back in the builder's form and given to the module, the page drawn on it again
            editAppearance(operation, fold = null) {
                const path = this.page?.appearance, doc = this.raw.look;
                if (!path || !doc) return false;
                const file = this.files[path], before = this.snapshot(path);
                let pick;
                try {
                    pick = operation(doc);
                } catch (error) {
                    this.say('{0}', [error.message], true);
                    pick = null;
                }
                if (!pick) {
                    this.loadAppearance();
                    return false;
                }
                this.historyOf(path).record(before, fold);
                this.pick = pick;
                file.text = appearance.write(doc).text, file.byBuilder = true, file.illFormed = null, file.missing = false;
                this.giveAll();
                return true;
            },

            lookFold(path) {
                return `${this.page?.appearance}|${path.join('.')}`;
            },

            // a value at a path of the appearance, such as ['looks', 'slider', 'params', 'track']; undefined removes it
            setLook(path, value, fold = null) {
                if (value === undefined) return this.editAppearance((doc) => (appearance.removeAt(doc, path) ? path.slice(0, 2) : null));
                return this.editAppearance((doc) => (appearance.setAt(doc, path, value) ? path.slice(0, 2) : null), fold);
            },

            // a number of a field: empty removes it; anything not a number waits
            setLookNumber(path, typed, fold = null) {
                const text = String(typed).trim();
                if (text === '') return this.setLook(path, undefined);
                return JSON_NUMBER.test(text) ? this.setLook(path, { t: 'number', raw: text }, fold) : false;
            },

            insertLookItem(path, index, value) {
                return this.editAppearance((doc) => (appearance.insertAt(doc, path, index, value) ? path.slice(0, 2) : null));
            },

            moveLookItem(path, index, by) {
                return this.editAppearance((doc) => (appearance.moveAt(doc, path, index, by) ? path.slice(0, 2) : null));
            },

            removeLookItem(path, index) {
                return this.editAppearance((doc) => (appearance.removeAt(doc, [...path, index]) ? path.slice(0, 2) : null));
            },

            // a colour: "#rrggbb", "rrggbb" or a name of DGX's colours, written as "#rrggbb"; anything else waits
            setColor(name, typed, fold = null) {
                const hex = appearance.colorOf(typed, window.DgxUiPreview.colorNames());
                return hex ? this.setLook(['colors', name], hex, fold) : false;
            },

            // a name the program's C may hold of a colour renamed or deleted
            sayColorOutside(name) {
                const prefix = this.lookPrefix;
                if (prefix && appearance.C_NAME.test(prefix) && appearance.C_NAME.test(name))
                    this.say('the program may name the colour {1} as {0}_color_{1}, and dgx_ui_appearance_color() finds it by "{1}"', [prefix, name]);
                else this.say('the program may find the colour {0} by dgx_ui_appearance_color(): it finds none of that name now', [name]);
            },

            addEntry(section, name, value) {
                const doc = this.raw.look;
                if (!doc || !name) return false;
                if (appearance.namesOf(doc, section).includes(name)) {
                    this.say('"{0}": the appearance has one of that name already', [name], true);
                    return false;
                }
                if (!this.editAppearance((doc) => (appearance.setAt(doc, [section, name], value) ? [section, name] : null))) return false;
                if (section === 'looks' && this.raw.format.kinds.includes(name))
                    this.say('"{0}" is the word of a kind: every widget of the kind that names no look takes it', [name]);
                return true;
            },

            // a new look of a draw: its parameters the library's look's of the draw's word, as the module gives them
            addLook(name, draw) {
                const described = this.raw.lookFormat?.draws.find((one) => one.draw === draw);
                if (!described) return false;
                const look = { draw };
                if (described.fields.length) look.params = this.defaultsOf(described);
                return this.addEntry('looks', name, look);
            },

            // a draw's library defaults as a look's parameters: a field of pictures, which the library gives none of, the
            // first of the names' pictures of as many as it needs, else left out for the loader to say so at it
            defaultsOf(described) {
                const params = { ...(described.defaults ?? {}) };
                for (const field of described.fields.filter((one) => one.type === 'picture')) {
                    const fits = (this.raw.lookFormat?.pictures ?? []).find((picture) => picture.count >= field.min);
                    if (fits) params[field.name] = fits.name;
                    else delete params[field.name];
                }
                return params;
            },

            // a look given another draw: each field of the same name and kind kept, the others the new draw's defaults; a
            // draw the module does not describe keeps the parameters as they are
            setDraw(name, draw) {
                const format = this.raw.lookFormat;
                const after = format?.draws.find((one) => one.draw === draw);
                if (!after) return false;
                return this.editAppearance((doc) => {
                    const look = appearance.nodeAt(doc, ['looks', name]);
                    if (!look || look.t !== 'object') return null;
                    const beforeDraw = stringOf(valueOf(look, 'draw'));
                    const before = format.draws.find((one) => one.draw === beforeDraw);
                    appearance.setAt(doc, ['looks', name, 'draw'], draw);
                    if (after.own) return ['looks', name];
                    const params = valueOf(look, 'params'), kept = { t: 'object', entries: [] };
                    for (const field of after.fields) {
                        const old = before && !before.own && before.fields.find((one) => one.name === field.name && one.type === field.type);
                        const value = old && params && params.t === 'object' ? valueOf(params, field.name) : undefined;
                        if (value !== undefined) kept.entries.push([{ t: 'string', value: field.name }, value]);
                        else if (after.defaults && field.name in this.defaultsOf(after))
                            kept.entries.push([{ t: 'string', value: field.name }, description.plain(this.defaultsOf(after)[field.name])]);
                    }
                    if (kept.entries.length) appearance.setAt(doc, ['looks', name, 'params'], kept);
                    else appearance.removeAt(doc, ['looks', name, 'params']);
                    return ['looks', name];
                });
            },

            // what a rename of a look or a style would change: the widgets of the pages on the appearance that name it,
            // the pages that do not read, the words to say first
            renamePlan(section, from, to) {
                const key = section === 'looks' ? 'look' : 'style', doc = this.raw.look;
                const plan = { pages: [], refused: [], warnings: [], taken: !!doc && appearance.namesOf(doc, section).includes(to) };
                if (section === 'colors') return plan;
                for (const path of this.pagesOn) {
                    const file = this.files[path], said = file && !file.missing && !file.illFormed ? read(file.text) : { ok: false };
                    if (!said.ok) {
                        plan.refused.push(path);
                        continue;
                    }
                    const named = widgets(said.doc).filter(({ widget }) => stringOf(valueOf(widget, key)) === from).map((one) => one.path);
                    if (named.length) plan.pages.push({ path, widgets: named });
                }
                const kinds = this.raw.format.kinds;
                if (section === 'looks' && kinds.includes(from))
                    plan.warnings.push({ text: '"{0}" is the word of a kind: the widgets of the kind that name no look take the library\'s look after it', values: [from] });
                if (section === 'looks' && kinds.includes(to))
                    plan.warnings.push({ text: '"{0}" is the word of a kind: every widget of the kind that names no look takes it', values: [to] });
                if (section === 'styles' && doc && appearance.namesOf(doc, 'styles')[0] === from)
                    plan.warnings.push({ text: '"{0}" is the first style: the texts that name none take it, under its new name too', values: [from] });
                return plan;
            },

            // a colour renamed in the appearance, every look that names it with it; a look or a style renamed in the
            // appearance and in every widget of the pages on it that names it, one step of all those files
            renameEntry(section, from, to) {
                const path = this.page?.appearance, doc = this.raw.look;
                if (!path || !doc || !to || from === to) return false;
                const plan = this.renamePlan(section, from, to);
                if (plan.taken) {
                    this.say('"{0}": the appearance has one of that name already', [to], true);
                    return false;
                }
                if (section === 'colors') {
                    let renamed = null;
                    const done = this.editAppearance((doc) => {
                        renamed = appearance.renameColor(doc, from, to, this.raw.lookFormat);
                        return renamed ? ['colors', to] : null;
                    });
                    if (!done) return false;
                    if (renamed.own.length) this.say('the parameters of {0} are of a draw of the program\'s own: a colour named in them is not renamed', [renamed.own.join(', ')]);
                    this.sayColorOutside(from);
                    return true;
                }
                if (plan.refused.length) {
                    this.say('"{0}" not renamed: these pages on the appearance do not read: {1}', [from, plan.refused.join(', ')], true);
                    return false;
                }
                const key = section === 'looks' ? 'look' : 'style', link = ++this.raw.linkCount, now = Date.now();
                const file = this.files[path];
                this.historyOf(path).record(this.snapshot(path), null, now, link);
                if (!appearance.renameKey(doc, [section], from, to)) return false;
                file.text = appearance.write(doc).text, file.byBuilder = true;
                this.pick = [section, to];
                for (const page of plan.pages) {
                    const its = this.files[page.path], said = read(its.text);
                    this.historyOf(page.path).record(this.snapshot(page.path), null, now, link);
                    for (const widget of page.widgets) description.setKey(said.doc, widget, key, to);
                    its.text = write(said.doc).text, its.byBuilder = true;
                    if (page.path === this.current) this.loadText();
                }
                this.raw.links.set(link, [path, ...plan.pages.map((page) => page.path)]);
                for (const { text, values } of plan.warnings) this.say(text, values);
                if (plan.pages.length) this.say('renamed in {0} widget(s) of {1}', [plan.pages.reduce((sum, page) => sum + page.widgets.length, 0),
                                                                                    plan.pages.map((page) => page.path).join(', ')]);
                this.giveAll();
                return true;
            },

            // an entry deleted: a look or a style a widget of a page on the appearance names is not, and the widgets are
            // said; a colour is, the loader judging the looks that name it
            removeEntry(section, name) {
                if (section !== 'colors') {
                    const plan = this.renamePlan(section, name, name);
                    if (plan.pages.length) {
                        const named = plan.pages.map((page) => `${page.path}: ${page.widgets.map((widget) => widget.join('.') || 'tree').join(', ')}`);
                        this.say('"{0}" not deleted: widgets name it: {1}', [name, named.join('; ')], true);
                        return false;
                    }
                }
                if (!this.editAppearance((doc) => (appearance.removeAt(doc, [section, name]) ? [section] : null))) return false;
                if (section === 'colors') this.sayColorOutside(name);
                else if (section === 'looks' && this.raw.format.kinds.includes(name))
                    this.say('"{0}" is the word of a kind: the widgets of the kind that name no look take the library\'s look after it', [name]);
                else if (section === 'styles' && this.raw.look && appearance.namesOf(this.raw.look, 'styles').length &&
                         this.verdicts.appearance?.code === 0)
                    this.say('the texts that name no style take the first style now, "{0}"', [appearance.namesOf(this.raw.look, 'styles')[0]]);
                return true;
            },

            // ---- the names file by its forms ----

            // an edit of the names file: the change gives its new text and the line to show, null when it changes nothing;
            // given to the module, the page read on it again. A names file a call names and the disk has not yet is
            // edited from nothing, and written at a save
            editNames(change, fold = null) {
                const path = this.page?.names;
                if (!path) return false;
                const file = this.files[path], before = this.snapshot(path);
                const done = change(file.missing ? '' : file.text);
                if (!done || done.text === (file.missing ? '' : file.text)) return false;
                this.historyOf(path).record(before, fold);
                file.text = done.text, file.missing = false, file.illFormed = null;
                if (done.pick) this.namesPick = done.pick;
                this.giveAll();
                return true;
            },

            namesFold(table, name, k) {
                return `${this.page?.names}|${table}.${name}.${k}`;
            },

            // the words of a line set: a word of white space or '#' waits, as it would split the line
            setNamesLine(number, words, fold = null) {
                if (words.some((word) => !word || /[\s#]/.test(word))) return false;
                return this.editNames((text) => {
                    const changed = namesFile.setLine(text, number, words);
                    return changed === null ? null : { text: changed, pick: [words[0], words[1]] };
                }, fold);
            },

            // a line added after the last of its table; refused when its table has the name already
            addNamesLine(words) {
                if (words.length < 2 || words.some((word) => !word || /[\s#]/.test(word))) return false;
                if (this.namesRows.some((row) => row.table === words[0] && row.words[1] === words[1])) {
                    this.say('"{0}": the names file has a {1} of that name already', [words[1], words[0]], true);
                    return false;
                }
                return this.editNames((text) => ({ text: namesFile.addLine(text, words).text, pick: [words[0], words[1]] }));
            },

            // the line of a name the page uses and the file has not, with the expression the rule gives it
            missingLine(entry) {
                const words = [entry.table, entry.name];
                if (!entry.bare) {
                    if (!entry.c) return null;
                    words.push(entry.c);
                    if (entry.count) words.push(String(entry.count));
                    if (entry.number) words.push('number');
                    if (entry.page) words.push('page');
                }
                return words;
            },

            addMissing(entry) {
                const words = this.missingLine(entry);
                if (!words) {
                    this.say('"{0}": the rule makes no C of it; add it with an expression of the program\'s', [entry.name], true);
                    return false;
                }
                return this.addNamesLine(words);
            },

            // every name missing that the rule makes C of, in one step
            addAllMissing() {
                const lines = this.namesMissing.map((entry) => this.missingLine(entry)).filter(Boolean);
                if (!lines.length) return false;
                return this.editNames((text) => ({ text: namesFile.addLines(text, lines), pick: [] }));
            },

            // who names a name of the names file: the widgets of the pages on it by the key of its table, a look of a
            // kind's word by the widgets of the kind that name none, a draw, a font or a hand by the appearances on it;
            // with name null, the names of the file no one names ("table name")
            namesUsers(table, name = null) {
                const format = this.raw.namesFormat, kinds = this.raw.format?.kinds ?? [];
                const users = [], seen = new Set();
                const note = (one, what) => seen.add(`${one} ${what}`);
                const firstStyle = this.page?.names && this.files[this.page.names]
                    ? namesFile.rows(this.files[this.page.names].text, format).find((row) => row.table === 'style')?.words[1] ?? null : null;
                for (const path of this.pagesOnNames) {
                    const file = this.files[path], said = file && !file.missing && !file.illFormed ? read(file.text) : { ok: false };
                    if (!said.ok) continue;
                    // a text that names no style takes the first: the appearance's when it has styles, else the file's
                    const its = this.project.pages.find((page) => page.path === path)?.appearance;
                    const look = its && this.files[its] && !this.files[its].missing ? read(this.files[its].text) : { ok: false };
                    const appearanceStyles = look.ok ? appearance.namesOf(look.doc, 'styles').length : 0;
                    for (const { path: at, widget } of widgets(said.doc)) {
                        if ((valueOf(widget, 'text') || valueOf(widget, 'text_size')) && !valueOf(widget, 'style') && !appearanceStyles && firstStyle)
                            note('style', firstStyle);
                        format.tables.forEach((one, k) => {
                            const value = stringOf(valueOf(widget, format.keys[k]));
                            if (value === null) return;
                            note(one, value);
                            if (one === table && value === name) users.push({ path, at, key: format.keys[k] });
                        });
                        const kind = kindOf(widget);
                        if (typeof kind === 'string' && kinds.includes(kind) && !valueOf(widget, 'look')) note('look', kind);
                    }
                }
                for (const path of this.appearancesOnNames) {
                    const file = this.files[path], said = file && !file.missing && !file.illFormed ? read(file.text) : { ok: false };
                    if (!said.ok) continue;
                    const looks = valueOf(said.doc, 'looks'), styles = valueOf(said.doc, 'styles');
                    for (const [key, look] of looks?.t === 'object' ? looks.entries : []) {
                        const draw = stringOf(valueOf(look, 'draw'));
                        if (draw === null) continue;
                        note('draw', draw);
                        if (table === 'draw' && draw === name) users.push({ path, at: ['looks', key.value, 'draw'] });
                        // a field of pictures of the draw names a picture of the file, as a page's widget does
                        const fields = this.raw.lookFormat?.draws.find((one) => one.draw === draw)?.fields ?? [];
                        const params = valueOf(look, 'params');
                        for (const field of fields.filter((one) => one.type === 'picture')) {
                            const picture = params?.t === 'object' ? stringOf(valueOf(params, field.name)) : null;
                            if (picture === null) continue;
                            note('picture', picture);
                            if (table === 'picture' && picture === name) users.push({ path, at: ['looks', key.value, 'params', field.name] });
                        }
                    }
                    for (const [key, style] of styles?.t === 'object' ? styles.entries : []) {
                        const fonts = valueOf(style, 'fonts');
                        (fonts?.t === 'array' ? fonts.items : []).forEach((variant, k) => {
                            const font = variant.t === 'string' ? variant.value : stringOf(valueOf(variant, 'font'));
                            const hand = variant.t === 'object' ? stringOf(valueOf(variant, 'hand')) : null;
                            if (font !== null) note('font', font);
                            if (hand !== null) note('hand', hand);
                            if (table === 'font' && font === name)
                                users.push({ path, at: variant.t === 'string' ? ['styles', key.value, 'fonts', k] : ['styles', key.value, 'fonts', k, 'font'] });
                            if (table === 'hand' && hand === name) users.push({ path, at: ['styles', key.value, 'fonts', k, 'hand'] });
                        });
                    }
                }
                const unused = new Set();
                const path = this.page?.names;
                if (path && this.files[path] && (this.pagesOnNames.length || this.appearancesOnNames.length))
                    for (const row of namesFile.rows(this.files[path].text, format))
                        if (row.known && row.words.length > 1 && !seen.has(`${row.table} ${row.words[1]}`)) unused.add(`${row.table} ${row.words[1]}`);
                return { users, unused };
            },

            // what a rename of a name would change: the pages and appearances on the file that name it, those that do not
            // read, the words to say first
            namesPlan(table, from, to) {
                const plan = { files: [], refused: [], warnings: [], taken: this.namesRows.some((row) => row.table === table && row.words[1] === to) };
                const users = this.namesUsers(table, from).users;
                for (const path of [...this.pagesOnNames, ...this.appearancesOnNames]) {
                    const file = this.files[path];
                    if (!file || file.missing || file.illFormed || !read(file.text).ok) plan.refused.push(path);
                }
                for (const user of users) {
                    let one = plan.files.find((each) => each.path === user.path);
                    if (!one) plan.files.push((one = { path: user.path, places: [] }));
                    one.places.push(user);
                }
                const kinds = this.raw.format.kinds;
                if (table === 'look' && kinds.includes(from))
                    plan.warnings.push({ text: '"{0}" is the word of a kind: the widgets of the kind that name no look are refused after it, for want of one', values: [from] });
                if (table === 'look' && kinds.includes(to))
                    plan.warnings.push({ text: '"{0}" is the word of a kind: every widget of the kind that names no look takes it', values: [to] });
                if (['value', 'picture', 'on_event', 'take', 'ctx', 'id', 'style', 'look', 'font', 'draw'].includes(table))
                    plan.warnings.push({ text: 'the C expression stays as it is, the program\'s: only the name the pages and appearances use changes', values: [] });
                return plan;
            },

            // a name renamed in the names file and in every page and appearance on it that names it, one step of all
            // those files
            renameName(table, from, to) {
                const path = this.page?.names;
                if (!path || !to || from === to || /[\s#]/.test(to)) return false;
                const plan = this.namesPlan(table, from, to);
                if (plan.taken) {
                    this.say('"{0}": the names file has a {1} of that name already', [to, table], true);
                    return false;
                }
                if (plan.refused.length) {
                    this.say('"{0}" not renamed: these files on the names file do not read: {1}', [from, plan.refused.join(', ')], true);
                    return false;
                }
                const row = this.namesRows.find((one) => one.table === table && one.words[1] === from);
                if (!row) return false;
                const words = this.renamedWords(row.words, to);
                if (!words) {
                    this.say('a hand is the library\'s, by its word alone: not renamed', [], true);
                    return false;
                }
                const link = ++this.raw.linkCount, now = Date.now(), file = this.files[path];
                this.historyOf(path).record(this.snapshot(path), null, now, link);
                file.text = namesFile.setLine(file.text, row.number, words);
                this.namesPick = [table, to];
                for (const one of plan.files) {
                    const its = this.files[one.path], said = read(its.text);
                    this.historyOf(one.path).record(this.snapshot(one.path), null, now, link);
                    const isPage = this.project.pages.some((page) => page.path === one.path);
                    for (const place of one.places) {
                        if (isPage) description.setKey(said.doc, place.at, place.key, to);
                        else appearance.setAt(said.doc, place.at, to);
                    }
                    its.text = isPage ? write(said.doc).text : appearance.write(said.doc).text, its.byBuilder = true;
                    if (one.path === this.current) this.loadText();
                }
                this.raw.links.set(link, [path, ...plan.files.map((one) => one.path)]);
                for (const { text, values } of plan.warnings) this.say(text, values);
                if (plan.files.length) this.say('renamed in {0} place(s) of {1}', [plan.files.reduce((sum, one) => sum + one.places.length, 0),
                                                                                  plan.files.map((one) => one.path).join(', ')]);
                this.giveAll();
                return true;
            },

            // the words of a line renamed, its C kept: a name that went with no expression, whose C its name gave, given
            // that C now, as dgx_ui_c gives it ("look button" is &dgx_ui_look_button, "font small" &dgx_font_small); a
            // hand, the library's word alone, none
            renamedWords(words, to) {
                const [table, from, ...rest] = words;
                if (table === 'hand') return null;
                if (table === 'font' && (!rest.length || rest[0] === 'handwritten')) return [table, to, `dgx_font_${from}`, ...rest];
                if (rest.length) return [table, to, ...rest];
                if (table === 'look') return [table, to, `&dgx_ui_look_${from}`];
                if (table === 'on_event') return [table, to, `dgx_ui_action_${from}`];
                if (table === 'draw') return [table, to, `dgx_ui_draw_${from}`, `&dgx_ui_params_${from}`];
                return [table, to];
            },

            // a line deleted: a name a widget or an appearance names is not, and they are said
            removeName(table, name) {
                const users = this.namesUsers(table, name).users;
                if (users.length) {
                    const said = [...new Set(users.map((user) => user.path))].map((path) =>
                        `${path}: ${users.filter((user) => user.path === path).map((user) => user.at.join('.') || 'tree').join(', ')}`);
                    this.say('"{0}" not deleted: these name it: {1}', [name, said.join('; ')], true);
                    return false;
                }
                const row = this.namesRows.find((one) => one.table === table && one.words[1] === name);
                if (!row) return false;
                return this.editNames((text) => ({ text: namesFile.removeLine(text, row.number), pick: [] }));
            },

            // the pages on an appearance or a names file among the files a save writes, loaded on them by the module, one
            // pass each: the appearance or the names file where it is refused itself, and the pages refused, {path,
            // verdict}; the page open given again after
            brokenPages(paths) {
                const looks = new Set(paths.filter((path) => this.project.appearances.some((one) => one.path === path) ||
                                                              this.project.pages.some((page) => page.appearance === path)));
                const vocabularies = new Set(paths.filter((path) => this.project.pages.some((page) => page.names === path)));
                if (!looks.size && !vocabularies.size) return [];
                const broken = [], judged = new Set();
                for (const page of this.project.pages.filter((one) => looks.has(one.appearance) || vocabularies.has(one.names))) {
                    const said = this.giveFiles(page);
                    if (page.names && !judged.has(page.names) && said.names && said.names.code !== 0)
                        broken.push({ path: page.names, verdict: { ...said.names } });
                    if (page.appearance && !judged.has(page.appearance) && said.appearance && said.appearance.code !== 0)
                        broken.push({ path: page.appearance, verdict: { ...said.appearance } });
                    judged.add(page.appearance), judged.add(page.names);
                    const file = this.files[page.path];
                    const verdict = file.illFormed || file.missing ? { code: SYNTAX, offset: file.illFormed?.byte ?? 0, name: '', said: '' }
                                                                   : this.raw.preview.page(file.text);
                    if (verdict.code !== 0) broken.push({ path: page.path, verdict: { ...verdict } });
                }
                this.giveAll();
                return broken;
            },

            // ---- an agent beside the builder (tools/dgx_ui_mcp.py) ----

            startAgent(link) {
                if (!this.agentAllowed) return link?.stop?.(); /* the page's own agent: nothing polls /agent/* */
                this.raw.agentLink = Vue.markRaw(link);
                this.agent = true;
            },

            agentSay(text) {
                if (!text.trim() || !this.raw.agentLink) return false;
                this.raw.agentLink.say(text);
                return true;
            },

            // a verdict as the agent reads it: the loader's code by its name, the byte, the name; null none
            verdictOf(verdict) {
                if (!verdict) return null;
                if (verdict.code === 0) return { taken: true };
                return { code: verdict.code > 0 ? `DGX_UI_LOAD_${LOAD_CODES[verdict.code] ?? verdict.code}` : verdict.code, byte: verdict.offset,
                         name: verdict.name || undefined, said: verdict.said || undefined };
            },

            agentVerdicts() {
                return { page: this.readError ? { code: 'not read', byte: this.readError.byte, said: this.readError.why } : this.verdictOf(this.verdicts.page),
                         names: this.verdictOf(this.verdicts.names), appearance: this.verdictOf(this.verdicts.appearance),
                         fonts: this.verdicts.fonts.filter((one) => one.verdict.code !== 0).map((one) => ({ name: one.name, said: one.verdict.said })),
                         widget: this.refusedPath, appearance_entry: this.appearanceAt, names_line: this.namesAt };
            },

            // what the agent asks, answered: the builder now, the panel, a file's text, an edit, a page and widget shown, the
            // formats
            async agentAnswer(kind, args) {
                if (kind === 'state') {
                    return { pages: this.project?.pages.map((page) => ({ path: page.path, names: page.names, appearance: page.appearance, made_by: page.from })) ?? [],
                             names_files: this.project?.namesFiles.map((one) => one.path) ?? [], appearances: this.project?.appearances.map((one) => one.path) ?? [],
                             open: this.current, selected: this.selection, verdicts: this.agentVerdicts(), notes: this.notes, missing_names: this.namesMissing,
                             edited: this.dirty, screen: this.screen, tab: this.tab };
                }
                if (kind === 'image') {
                    const image = typeof document === 'undefined' ? null : this.image(); // a page's, not Node's
                    if (!image) return { error: 'no panel drawn' };
                    const canvas = document.createElement('canvas');
                    canvas.width = image.width, canvas.height = image.height;
                    canvas.getContext('2d').putImageData(image, 0, 0);
                    return { png: canvas.toDataURL('image/png').replace(/^data:image\/png;base64,/, ''), width: image.width, height: image.height };
                }
                if (kind === 'read') {
                    const file = this.files[args.path];
                    return file ? { path: args.path, text: file.missing ? null : file.text, edited: this.dirty.includes(args.path) }
                                : { error: `${args.path}: not a file the builder holds: ${Object.keys(this.files).join(', ')}` };
                }
                if (kind === 'edit') {
                    if (typeof args.why === 'string' && args.why.trim()) this.agentWhys = [...this.agentWhys.slice(-9), args.why.trim()];
                    return this.agentEdit(args.path, args.text);
                }
                if (kind === 'select') {
                    if (!this.choose(args.path)) return { error: `${args.path}: no page of the project` };
                    if (args.widget && !this.select(args.widget)) return { error: `no widget at ${JSON.stringify(args.widget)}`, open: this.current };
                    return { open: this.current, selected: this.selection };
                }
                if (kind === 'propose_page' || kind === 'propose_font' || kind === 'propose_appearance') return this.agentPropose(kind.slice(8), args);
                if (kind === 'examples') {
                    if (this.examples === null) return { error: 'no pool of examples here: the builder\'s server gives them' };
                    return { examples: this.examples.map(({ key, name, say, code, needs, least, pages }) => ({ key, name, say, code, needs: needs ?? [], least: least ?? null, pages })) };
                }
                if (kind === 'propose_example') {
                    const key = typeof args.key === 'string' ? args.key : '';
                    if (!(this.examples ?? []).some((one) => one.key === key))
                        return { error: `${key || 'no key'}: no such example`, keys: (this.examples ?? []).map((one) => one.key) };
                    const why = typeof args.why === 'string' ? args.why.trim() : '';
                    if (!(await this.lookAt(key))) return { error: `${key}: not drawn: ${JSON.stringify(this.verdicts.page)}` };
                    this.proposal = { n: (this.proposal?.n ?? 0) + 1, kind: 'example', values: { key }, why };
                    if (why) this.agentWhys = [...this.agentWhys.slice(-9), why];
                    return { shown: true, writes: this.startPlan.map((row) => row.path), the_person: 'the example is on the panel with its sheet: the person presses Start from this example' };
                }
                if (kind === 'formats') return { page: this.raw.format, appearance: this.raw.lookFormat ?? this.raw.preview.appearanceFormat(), names: this.raw.namesFormat };
                return { error: `no such request: ${kind}` };
            },

            // a form of the builder filled by the agent, the page's, a font's or an appearance's, shown for the person to press
            // its button: what it would write, or why it would not. Nothing is written here
            async agentPropose(kind, args) {
                const english = (wrong) => wrong[0].replace(/\{(\d+)\}/g, (all, k) => String(wrong[1 + +k] ?? all));
                const name = typeof args.name === 'string' ? args.name.trim() : '';
                const why = typeof args.why === 'string' ? args.why.trim() : '';
                const offer = (values, said) => {
                    this.proposal = { n: (this.proposal?.n ?? 0) + 1, kind, values, why };
                    if (why) this.agentWhys = [...this.agentWhys.slice(-9), why];
                    return { shown: true, ...said, the_person: 'the form is filled in the builder: the person presses its button' };
                };
                if (kind === 'page') {
                    if (!this.canAddPage) return { error: 'no page can be made here: the project has no component, or its files are not written in place' };
                    const folders = this.project.components, folder = typeof args.folder === 'string' && args.folder ? args.folder : folders[0];
                    if (!folders.includes(folder)) return { error: `${folder}: not a component of the project: ${folders.join(', ')}` };
                    const plan = this.newPagePlan(name, folder);
                    if (plan.wrong) return { error: english(plan.wrong) };
                    this.openGallery({ name, folder });
                    return offer({ name, folder }, { writes: [plan.path, `${plan.call} at the end of ${plan.lists}`] });
                }
                if (kind === 'font') {
                    if (!this.canAddFont) return { error: 'no font can be added here: the project has no component, or its files are not written in place' };
                    await this.loadFaces();
                    const postscript = typeof args.postscript === 'string' ? args.postscript : '';
                    if (!(this.faces ?? []).some((one) => one.postscript === postscript)) {
                        const words = postscript.toLowerCase().split(/[^a-z0-9]+/).filter(Boolean);
                        const near = (this.faces ?? []).filter((one) => words.some((word) => one.postscript.toLowerCase().includes(word))).slice(0, 20);
                        return { error: `${postscript || 'no postscript'}: no face of this computer by that PostScript name`, faces_near: near.map((one) => one.postscript) };
                    }
                    const unit = ['px', 'width', 'height', 'pt'].includes(args.unit) ? args.unit : 'px';
                    const value = Number(args.size), bits = [1, 2, 4].includes(args.bits) ? args.bits : 4;
                    const letters = typeof args.letters === 'string' ? args.letters : '0123456789';
                    const sized = this.sizePlan({ value, unit });
                    if (sized.wrong) return { error: english(sized.wrong) };
                    const folder = this.project.components[0];
                    const plan = this.newFontPlan({ name, postscript, size: sized.size, percent: sized.percent, ...(sized.unit === 'pt' ? { unit: 'pt', pixels: sized.pixels } : {}),
                                                    bits, letters, folder });
                    if (plan.wrong) return { error: english(plan.wrong) };
                    const values = { name, postscript, size: { value, unit }, bits, letters };
                    await this.openFontForm({ ...values, size: { ...values.size }, filter: postscript });
                    return offer(values, { writes: [`${plan.call} at the end of ${plan.lists}`], pixels: sized.size });
                }
                if (!this.page) return { error: 'no page open: select one first' };
                const plan = this.newAppearancePlan(name);
                if (plan.wrong) return { error: english(plan.wrong) };
                this.setTab('appearance');
                return offer({ name }, { writes: [plan.path, `${plan.call} before the page's line`], style_font: this.project.fontNeeds[0]?.name ?? null });
            },

            // the whole text of a file of the project put in as one step of its history, the page it is of or that uses it
            // opened and the tab of its kind shown, as the person would undo it; the verdicts after
            agentEdit(path, text) {
                const file = this.files[path];
                if (!file || typeof text !== 'string')
                    return { error: `${path}: not a description, names file or appearance of the project: ${Object.keys(this.files).join(', ')}` };
                const page = this.project.pages.find((one) => one.path === path) ??
                             (this.page && (this.page.names === path || this.page.appearance === path) ? this.page : null) ??
                             this.project.pages.find((one) => one.names === path || one.appearance === path);
                if (!page) return { error: `${path}: no page of the project uses it` };
                if (page.path !== this.current) this.choose(page.path);
                const kind = path === page.path ? 'page' : path === page.names ? 'names' : 'appearance';
                this.setTab(kind === 'page' ? 'properties' : kind);
                this.historyOf(path).record(this.snapshot(path));
                file.text = text, file.missing = false, file.illFormed = null, file.byBuilder = false;
                if (kind === 'page') {
                    this.loadText();
                    if (!this.raw.doc || !widgetAt(this.raw.doc, this.selection)) this.selection = [];
                }
                this.giveAll();
                this.makeFontsNow();
                return { path, verdicts: this.agentVerdicts() };
            },

            // ---- the screen and the view ----

            // the screen chosen: written into the description's "editor" entry, the page made for it
            setScreen(screen) {
                const chosen = { width: +screen.width, height: +screen.height, depth: +screen.depth, unit: +screen.unit };
                if (!validScreen(chosen)) return false;
                this.raw.preferences.set(PREFERENCES.screen, JSON.stringify(chosen));
                const own = this.raw.doc ? builderOf(this.raw.doc).screen : null;
                const same = own && ['width', 'height', 'depth', 'unit'].every((key) => own[key] === chosen[key]);
                this.screen = chosen;
                if (this.raw.doc && !same) {
                    const selection = this.selection;
                    this.edit((doc) => (description.setBuilder(doc, { ...builderOf(doc), screen: chosen }), selection));
                }
                this.giveScreen();
                // fonts in pt are of the scale, which the screen changes: made again for it
                if (this.project?.fontNeeds.some((need) => need.unit === 'pt')) this.makeFontsNow();
                return true;
            },

            setZoom(zoom) {
                if (!ZOOMS.includes(+zoom)) return;
                this.zoom = +zoom, this.zoomChosen = true;
                this.raw.preferences.set(PREFERENCES.zoom, String(this.zoom));
            },

            // the largest zoom whose panel is as wide as the room given at most, 1 when none is; nothing while the person
            // has chosen a zoom. Kept for the moment only: no preference written
            fitZoom(room) {
                if (this.zoomChosen || !(room > 0)) return;
                this.zoom = [...ZOOMS].reverse().find((zoom) => this.screen.width * zoom <= room) ?? ZOOMS[0];
            },

            setLanguage(language) {
                this.language = language;
                this.raw.preferences.set(PREFERENCES.language, language);
            },

            // ---- trying the page ----

            setTrying(on) {
                this.trying = !!on;
            },

            pointer(x, y, down, now) {
                if (!this.trying) return;
                this.raw.preview.pointer(x, y, down, now);
                this.wakeAt = 0;
            },

            key(key) {
                this.raw.preview.key(key);
                this.wakeAt = 0;
            },

            // the page an action opened closed: the page given again
            back() {
                this.givePage();
            },

            // the description of a page by its name, as the action page finds it: the one whose "name" it is, else the
            // one whose file is <name>.json
            pageOfName(name) {
                for (const page of this.project?.pages ?? []) {
                    const said = read(this.files[page.path]?.text ?? '');
                    if (said.ok && stringOf(valueOf(said.doc, 'name')) === name) return page.path;
                }
                return this.project?.pages.find((page) => page.path.split('/').pop() === `${name}.json`)?.path ?? null;
            },

            pageTextOf(name) {
                const path = this.pageOfName(name);
                return path && !this.files[path].illFormed ? this.files[path].text : null;
            },

            openShown() {
                const path = this.shown ? this.pageOfName(this.shown) : null;
                return path ? this.choose(path) : false;
            },

            // ---- saving ----

            // the files edited, of the page open (its names file and appearance with it) or all; a description first
            // written in the builder's form waits for a word, once a file
            async save(all = false, confirmed = false) {
                const own = [this.current, this.page?.names, this.page?.appearance, ...(this.project?.needsFiles ?? [])];
                const paths = this.dirty.filter((path) => all || own.includes(path));
                if (!paths.length && !Object.keys(this.raw.pending).length) return [];
                const reformatting = paths.filter((path) => !this.files[path].formed && this.files[path].byBuilder && !this.reformatted[path]);
                const broken = confirmed ? [] : this.brokenPages(paths);
                if ((reformatting.length || broken.length) && !confirmed) {
                    this.asking = { paths: reformatting, broken, all };
                    return null;
                }
                for (const path of reformatting) this.reformatted[path] = true;
                this.asking = null;
                const done = [];
                // the pictures imported first: a need that names a PNG not yet there would stop the build. One not
                // written keeps back every text of the save, the file of needs and the names that name it among them
                let picturesWritten = true;
                for (const [path, bytes] of Object.entries(this.raw.pending)) {
                    try {
                        await this.raw.host.writeBinary(path, bytes);
                        delete this.raw.pending[path];
                        this.pendingCount = Object.keys(this.raw.pending).length;
                        done.push(path);
                        this.say('saved {0}', [path]);
                    } catch (error) {
                        picturesWritten = false;
                        this.say('{0} not saved: {1}', [path, error?.message ?? String(error)], true);
                    }
                }
                if (!picturesWritten) {
                    if (paths.length) this.say('{0}: not saved while a picture is not written, so the build finds every file its needs name', [paths.join(', ')], true);
                    return done;
                }
                for (const path of paths) {
                    const text = this.files[path].text;
                    try {
                        const inPlace = await this.raw.host.write(path, text);
                        this.files[path].saved = text, this.files[path].missing = false;
                        done.push(path);
                        if (inPlace) this.say('saved {0}', [path]);
                        else this.say('downloaded {0}: put it in place of the file in the project', [path]);
                    } catch (error) {
                        this.say('{0} not saved: {1}', [path, error.message], true);
                    }
                }
                if (done.includes(this.current)) await this.followPage();
                return done;
            },

            // the source the builder wrote for the open page, kept in step with it after a save: the stubs of what the page
            // names and the source lacks appended while the source is the builder's; nothing taken out of it, ever
            async followPage() {
                const host = this.raw.host;
                if (typeof host?.codeAdd !== 'function') return;
                await this.loadCode();
                const source = this.pageSource;
                if (source?.whose !== 'ours' || !this.lacks.length) return;
                const names = [...this.lacks];
                try {
                    await host.codeAdd(source.path, this.lacksText);
                } catch (error) {
                    this.say('{0} not added to {1}: {2}', [names.join(', '), source.path, String(error?.message ?? error)], true);
                    return;
                }
                this.say('Added {0} to {1}.', [names.join(', '), source.path]);
                await this.loadCode();
            },

            cancelSave() {
                this.asking = null;
            },
        },
    });
    return Object.assign(store, { SCREENS, ZOOMS, DEPTHS, LOAD_CODES, STARTERS, STAND_INS, ICONS_FACE, ICON_FAMILY, cmakeCalls, sizedNeed, textsInFont, stylesFonts, fontsNamed, readProject, joinPath, pictureBits, pictureKind, pictureName, pageCall });
})();
