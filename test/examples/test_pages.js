/*
 * node test_pages.js <dgx-ui dir>: the page of every example of examples/ (a folder with an example.json), loaded by
 * the preview's module as the builder's panel loads it, at 320 x 240, 320 x 480 standing, 480 x 320 and 800 x 480 of 16
 * bits, a point the fraction of pixels its dgx_fonts_scale(FIT <frame> FRACTION) gives there, which each declares: its
 * names file when its call names one, its appearance and every page taken, verdict 0; every widget but a box shown,
 * unless it starts hidden, and of an area; none outside the screen; the picture not of one colour. What a box of
 * "scroll" holds is held across the screen alone, as it lies below the window when it is scrolled out; at 320 x 240 the
 * box has more than it shows, or it would not be there. A clock's time, as the page is loaded and before the program
 * sets any, reads as hours and minutes. Every file of an example that git knows is in the package, a line of "include"
 * of idf_component.yml, but those of an example HELD_OUT. A program in Tcl, dgx_ui_tcl_program(), has its appearance taken
 * too, LOOK's or the one dgx-ui brings, and its pages, PAGE's, are held as the others. With no example the check holds
 * over nothing.
 */
'use strict';
const fs = require('fs');
const path = require('path');

const root = path.resolve(process.argv[2] ?? path.join(__dirname, '..', '..'));
const DgxUiPreview = require(path.join(root, 'editor', 'preview', 'dgx_ui_preview.js'));
const description = require(path.join(root, 'editor', 'description.js'));
const SCREENS = [[320, 240], [320, 480], [480, 320], [800, 480]];
// examples kept out of the package, and why: their files must not be in it
const HELD_OUT = { weather: 'it reads the sensors by calls boards has not released yet' };
let failures = 0, checks = 0;
const check = (held, what) => {
    ++checks;
    if (!held) console.error('  failed: ' + what), ++failures;
    return held;
};
global.ImageData = class { constructor(data, width, height) { this.data = data, this.width = width, this.height = height; } };

// the calls of a list, a word of each: dgx_ui_appearance() and dgx_ui_tree(), each with its NAMES
function callsOf(text) {
    const clean = text.replace(/#[^\n]*/g, '');
    const words = (call) => [...clean.matchAll(new RegExp(`(?<![A-Za-z0-9_])${call}\\s*\\(([^)]*)\\)`, 'g'))].map((one) => one[1].trim().split(/\s+/));
    const withNames = (one) => ({ file: one[0], names: one.includes('NAMES') ? one[one.indexOf('NAMES') + 1] : null });
    const fit = /(?<![A-Za-z0-9_])dgx_fonts_scale\s*\(\s*FIT\s+([0-9]+)\s+([0-9]+)\s+FRACTION\s*\)/.exec(clean);
    // a program in Tcl: its appearance LOOK names, else the one dgx-ui brings; its pages PAGE names; FIT 320 240 FRACTION
    // when the list declares no scale
    const tcl = words('dgx_ui_tcl_program')[0];
    if (tcl) {
        const after = (word) => (tcl.includes(word) ? tcl.indexOf(word) + 1 : -1);
        const pages = [];
        for (let k = after('PAGE'); k > 0 && k < tcl.length && tcl[k] !== 'LOOK'; ++k) pages.push(tcl[k]);
        const look = after('LOOK') > 0 ? tcl[after('LOOK')] : path.join(root, 'looks', 'default_look.json');
        return { tcl: true, appearances: [{ file: look, names: null }], trees: pages.map((file) => ({ file, names: null })), frame: fit ? [+fit[1], +fit[2]] : [320, 240] };
    }
    return { appearances: words('dgx_ui_appearance').map(withNames), trees: words('dgx_ui_tree').map(withNames), frame: fit ? [+fit[1], +fit[2]] : null };
}

// pixels a point of a page in points of a frame on a screen, as DGX works the scale out in sixteenths: the smaller of
// the two sides, a pixel at least
const unitOn = (frame, width, height) => Math.max(16, Math.min(Math.floor((width * 16) / frame[0]), Math.floor((height * 16) / frame[1]))) / 16;

// the files of the package: the lines of "include" of the manifest, each a glob of the component manager's
function packaged(manifest) {
    const lines = [], block = manifest.split(/\n(?=\s*include:)/)[1] ?? '';
    for (const line of block.split('\n').slice(1)) {
        const one = /^\s*-\s*"([^"]+)"/.exec(line);
        if (one) lines.push(one[1]);
        else if (/^\s*[a-z_]+:/.test(line)) break;
    }
    const pattern = (glob) => new RegExp('^' + glob.replace(/[.+^${}()|[\]\\]/g, '\\$&').replace(/\*\*\//g, '\u0001').replace(/\*/g, '[^/]*').replace(/\u0001/g, '(?:.*/)?') + '$');
    const patterns = lines.map(pattern);
    return (file) => patterns.some((one) => one.test(file));
}

(async () => {
    const pool = path.join(root, 'examples');
    const keys = fs.readdirSync(pool).filter((key) => fs.existsSync(path.join(pool, key, 'example.json'))).sort();
    // what git knows of each example, against the package
    const inPackage = packaged(fs.readFileSync(path.join(root, 'idf_component.yml'), 'utf8'));
    // the files git knows; in a tree of no git (a package unpacked) those on the disk but what a build leaves
    let known;
    try {
        known = require('child_process').execFileSync('git', ['-C', root, 'ls-files', '-z', 'examples'], { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] })
            .split('\0').filter(Boolean);
    } catch {
        const walk = (at) => fs.readdirSync(path.join(root, at), { withFileTypes: true }).flatMap((one) =>
            one.isDirectory() ? (['build', 'managed_components'].includes(one.name) ? [] : walk(`${at}/${one.name}`)) : [`${at}/${one.name}`]);
        known = walk('examples');
    }
    for (const key of keys) {
        const files = known.filter((file) => file.startsWith(`examples/${key}/`));
        if (HELD_OUT[key]) for (const file of files) check(!inPackage(file), `${key}, held out as ${HELD_OUT[key]}: ${file} not in the package`);
        else for (const file of files) check(inPackage(file), `${key}: ${file} in the package, a line of "include" of idf_component.yml`);
    }
    const preview = await DgxUiPreview.create({ pageText: (name) => {
        for (const key of keys) {
            const file = path.join(pool, key, 'main', `${name}.json`);
            if (fs.existsSync(file)) return fs.readFileSync(file, 'utf8');
        }
        return null;
    }, log: () => {} });
    let now = 1000;
    for (const key of keys) {
        const main = path.join(pool, key, 'main');
        const calls = callsOf(fs.readFileSync(path.join(main, 'CMakeLists.txt'), 'utf8'));
        check(calls.tcl || calls.trees.length > 0, `${key}: a page made by dgx_ui_tree()`);
        if (calls.tcl) { // the appearance of a program in Tcl taken, whether a page of JSON is drawn on it or the script's
            const look = calls.appearances[0].file;
            check(preview.appearance(fs.readFileSync(path.resolve(main, look), 'utf8'), null).code === 0, `${key}: its appearance, ${look}, taken`);
        }
        check(calls.frame !== null, `${key}: its page in points of a frame, dgx_fonts_scale(FIT <width> <height> FRACTION)`);
        for (const [width, height] of SCREENS) {
            const unit = calls.frame ? unitOn(calls.frame, width, height) : 1;
            check(preview.screen(width, height, 16, unit) === 0, `${key}: the screen ${width}x${height}, ${unit} pixels a point`);
            for (const tree of calls.trees) {
                const at = `${key}, ${tree.file}, ${width}x${height}`;
                const names = tree.names ? fs.readFileSync(path.join(main, tree.names), 'utf8') : null;
                preview.names(names);
                // the appearance on its own names file, or by the rule when its call names none, as the builder loads it
                const made = calls.appearances[0];
                const look = made ? fs.readFileSync(path.resolve(main, made.file), 'utf8') : null;
                const appearance = look === null ? (preview.appearance(null), { code: 0 })
                    : preview.appearance(look, made.names ? fs.readFileSync(path.join(main, made.names), 'utf8') : null);
                check(appearance.code === 0, `${at}: the appearance taken: ${JSON.stringify(appearance)}`);
                const text = fs.readFileSync(path.join(main, tree.file), 'utf8');
                const verdict = preview.page(text);
                if (!check(verdict.code === 0, `${at}: the page taken: ${JSON.stringify(verdict)}`)) continue;
                preview.paint((now += 1000));
                const doc = description.read(text).doc;
                const all = description.widgets(doc);
                check(preview.count() === all.length, `${at}: every widget laid`);
                const flagsOf = (widget) => [description.shown(description.valueOf(widget, 'flags'))].flat();
                const scrolls = all.filter(({ widget }) => flagsOf(widget).includes('scroll')).map(({ path: where }) => where.join());
                const inScroll = (where) => scrolls.some((one) => where.join().startsWith(one + ','));
                all.forEach(({ path: where, widget }, i) => {
                    const box = preview.widget(i), kind = description.shown(description.valueOf(widget, 'kind'));
                    const hidden = [description.shown(description.valueOf(widget, 'state'))].flat().includes('hidden');
                    if (flagsOf(widget).includes('scroll') && width === SCREENS[0][0] && height === SCREENS[0][1]) {
                        const lowest = Math.max(...all.map((one, k) => (inScroll(one.path) && one.path.join().startsWith(where.join() + ',') ? preview.widget(k).y + preview.widget(k).h : 0)));
                        check(lowest > box.y + box.h, `${at}: the box of scroll [${where}] holds more than it shows: ${lowest} under ${box.y + box.h}`);
                    }
                    if (inScroll(where)) {
                        if (kind !== 'box') check(box.w > 0 && box.h > 0, `${at}: ${kind} [${where}] of an area: ${JSON.stringify(box)}`);
                        check(box.x >= 0 && box.x + box.w <= width, `${at}: ${kind} [${where}] across the screen: ${JSON.stringify(box)}`);
                        return;
                    }
                    if (kind !== 'box' && !hidden) check(box?.shown, `${at}: ${kind} [${where}] shown: ${JSON.stringify(box)}`);
                    if (!box || !box.shown) return;
                    if (kind !== 'box') check(box.w > 0 && box.h > 0, `${at}: ${kind} [${where}] of an area: ${JSON.stringify(box)}`);
                    check(box.x >= 0 && box.y >= 0 && box.x + box.w <= width && box.y + box.h <= height, `${at}: ${kind} [${where}] inside the screen: ${JSON.stringify(box)}`);
                    const id = description.shown(description.valueOf(widget, 'id'));
                    if (id === 'time') check(/^\d\d:\d\d$/.test(box.text), `${at}: the time before the program sets it: "${box.text}"`);
                });
                const frame = preview.frame(), colours = new Set();
                for (let k = 0; k < frame.length; k += 4) colours.add((frame[k] << 16) | (frame[k + 1] << 8) | frame[k + 2]);
                check(colours.size > 1, `${at}: not of one colour`);
            }
        }
    }
    console.log(`test_pages.js: ${checks - failures} of ${checks} checks of ${keys.length} example(s) held`);
    process.exit(failures ? 1 : 0);
})().catch((error) => (console.error(error), process.exit(1)));
