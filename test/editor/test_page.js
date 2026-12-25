/*
 * node test_page.js <font files directory> <screenshot.png> <DGX>: the builder's page, editor/index.html opened from the disk
 * in a headless Chrome, driven by the DevTools protocol over Node's own WebSocket, with no other package. The page is
 * given a project in memory, as its host gives one with no File System Access; then it is worked as a person works it:
 * a click on the panel selects the widget under it and its outline lies on its box, a property typed, Ctrl+Z, Delete,
 * the arrows of the tree, Ctrl+S and the word the page asks before writing a description in its own form; the
 * appearance by its forms: a colour typed, by a name of DGX's and by the picker, on the panel at once and the time of a
 * pass measured, Ctrl+Z, a look added of a draw, a frame of nine pictures chosen from the names file and refused in the
 * words of its need, a look renamed in the page that names it; the names file by its forms:
 * an expression typed, a name the page misses added, a rename carried into the page and Ctrl+Z, a file not on the disk
 * made of the names its page misses and written by the server; the language changed; a screenshot is kept. The page
 * under the server's Content-Security-Policy, a fetch and an image of another host blocked. Then the same project beside
 * an agent, tools/dgx_ui_mcp.py driven over stdio: the link, the state, an edit and a refusal by the loader's code, the
 * person's Ctrl+Z, the panel as a PNG, the dialog both ways, nothing saved by the agent. Then the same project on the disk through tools/dgx_ui_serve.py, by the link it prints:
 * opened at once, a description saved into its file, a CMakeLists.txt refused; a project of no page, its first page
 * made by New page, on the disk with its line in main/CMakeLists.txt; a font added by its form and made by the project's
 * DGX, the one given third, at once; an appearance made of it; a number of points or percent by its switch, chosen
 * before the number is typed, a pair given one number; a value of the names given for the panel alone, a level bar
 * filled by it and no page written; a look of null given a new name; the size of a font of a percent
 * of the screen, counted anew for another. No error may reach the console.
 *
 * Chrome is CHROME, else google-chrome, chromium or chromium-browser on the PATH. With none, the test fails, saying so,
 * unless BUILDER_PAGE_NO_CHROME=skip, for a machine that has none.
 */
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFileSync, spawn } = require('child_process');
const ROOT = path.join(__dirname, '../..');
const [fontDirectory, screenshot, dgxGiven] = process.argv.slice(2);
let failures = 0, checks = 0, passMs = null;
const check = (held, what) => {
    ++checks;
    if (!held) console.error('  failed: ' + what), ++failures;
    return held;
};
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
const { chrome, devtools } = require('./chrome');

(async () => {
    const binary = chrome();
    if (!binary) {
        if (process.env.BUILDER_PAGE_NO_CHROME === 'skip') {
            console.log('test_page.js: no Chrome on this machine; passed by, as BUILDER_PAGE_NO_CHROME=skip asks');
            return;
        }
        console.error('test_page.js: no Chrome: CHROME=<its path>, or BUILDER_PAGE_NO_CHROME=skip on a machine that has none');
        process.exit(1);
    }
    const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'dgx-ui-builder-page-'));
    const flags = ['--headless=new', `--user-data-dir=${profile}`, '--remote-debugging-port=0', '--no-first-run', '--no-default-browser-check',
                   '--disable-gpu', '--disable-extensions', '--window-size=1400,900', 'about:blank'];
    const browser = spawn(binary, flags, { stdio: 'ignore' });
    let protocol = null, server = null;
    try {
        let port = null;
        for (let k = 0; k < 600 && !port; ++k) {
            await sleep(100);
            try {
                port = fs.readFileSync(path.join(profile, 'DevToolsActivePort'), 'utf8').split('\n');
            } catch {
                /* not yet */
            }
        }
        if (!port) throw new Error('Chrome told no port of DevTools in 60 s');
        protocol = devtools(`ws://127.0.0.1:${port[0]}${port[1]}`);
        await protocol.opened;
        const { targetId } = await protocol.send('Target.createTarget', { url: 'about:blank' });
        const { sessionId } = await protocol.send('Target.attachToTarget', { targetId, flatten: true });
        const send = (method, params) => protocol.send(method, params, sessionId);
        const errors = [];
        protocol.listen((said) => {
            if (said.sessionId !== sessionId) return;
            // the question of a page left with files not saved: answered "leave"
            if (said.method === 'Page.javascriptDialogOpening' && said.params.type === 'beforeunload')
                send('Page.handleJavaScriptDialog', { accept: true }).catch(() => {});
            const thrown = said.params?.exceptionDetails;
            if (said.method === 'Runtime.exceptionThrown') errors.push(thrown.exception?.description ?? thrown.text);
            if (said.method === 'Runtime.consoleAPICalled' && (said.params.type === 'error' || said.params.type === 'warning'))
                errors.push(said.params.args.map((arg) => arg.value ?? arg.description).join(' '));
            // the browser's own word when the page asks before a leave it made with no click of a person: the test's navigation
            if (said.method === 'Log.entryAdded' && said.params.entry.level === 'error' && !/favicon/.test(said.params.entry.url ?? '') &&
                !said.params.entry.text.startsWith("Blocked attempt to show a 'beforeunload' confirmation panel"))
                errors.push(`${said.params.entry.text} ${(said.params.entry.url ?? '').replace(/#.*|\?.*/, '')}`);
        });
        await send('Runtime.enable'), await send('Page.enable'), await send('Log.enable');
        await send('Emulation.setDeviceMetricsOverride', { width: 1400, height: 900, deviceScaleFactor: 1, mobile: false });
        await send('Page.navigate', { url: 'file://' + path.join(ROOT, 'editor', 'index.html') });
        const evaluate = async (expression) => {
            const said = await send('Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true });
            const thrown = said.exceptionDetails;
            if (thrown) throw new Error(`${expression.slice(0, 80)}: ${thrown.exception?.description ?? thrown.text}`);
            return said.result.value;
        };
        const until = async (expression, what, ms = 10000) => {
            for (const end = Date.now() + ms; Date.now() < end; await sleep(50)) {
                try {
                    if (await evaluate(expression)) return check(true, what);
                } catch {
                    /* the page not there yet */
                }
            }
            return check(false, `${what}: not in ${ms} ms`);
        };
        const store = 'dgxUiBuilderStore()';
        await until(`typeof dgxUiBuilderStore === 'function' && ${store}.ready`, 'the module started in the page');
        check(await evaluate(`!!document.querySelector('.dgx-ui-builder header h1') && !${store}.failed`), 'the page drawn');

        /* a project in memory, as a host gives one with no File System Access */
        const files = {
            'CMakeLists.txt': 'project(demo)\n',
            'main/CMakeLists.txt': 'dgx_ui_appearance(look.json NAMES names.txt)\ndgx_ui_tree(home.json NAMES names.txt APPEARANCE look.json)\n' +
                                   'dgx_ui_tree(other.json NAMES fresh.txt)\n',
            'main/other.json': '{"dgx-ui": 1, "tree": {"kind": "box", "children": [{"kind": "slider", "value": "level", "max": 5}, ' +
                               '{"kind": "button", "text": "Back", "on_event": "back"}]}}\n',
            'main/names.txt': 'look slider\nlook button\nvalue volume &volume\nfont small TerminusTTFMedium12\ndraw text\ndraw slider\ndraw switch\n' +
                              'draw nine\npicture one one_piece\npicture card card_pieces 9\n',
            'main/look.json': '{"dgx-ui": 1, "name": "day", "colors": {"paper": "#102030", "ink": "#ffffff", "fill": "#304060", "border": "#8090a0", ' +
                              '"accent": "#f0a03c"}, "styles": {"body": {"fonts": ["small"]}}, "looks": {"caption": {"draw": "text", ' +
                              '"params": {"ink": "ink", "paper": null}}, "slider": {"draw": "slider", "params": {"track": "accent", "fill": "accent", ' +
                              '"knob": "ink", "focused": "ink", "disabled": "border", "track_h": 4}}}}\n',
            'main/home.json': '{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "flags": ["column"], "pad": 6, "gap": 6, "children": [\n' +
                              ' {"kind": "label", "text": "Hello", "look": "caption", "style": "body", "want": [0, 40]},\n' +
                              ' {"kind": "slider", "value": "volume", "min": 0, "max": 100, "want": [0, 24]},\n' +
                              ' {"kind": "button", "text": "Go", "style": "body", "want": [0, 30]}]}}\n',
        };
        const encoded = Object.fromEntries(Object.entries(files).map(([where, text]) => [where, Buffer.from(text).toString('base64')]));
        encoded['build/dgx_fonts/dgx_fonts-files.txt'] = Buffer.from('TerminusTTFMedium12 TerminusTTFMedium12.dgxf\n').toString('base64');
        const font = fs.readFileSync(path.join(fontDirectory, 'TerminusTTFMedium12.dgxf'));
        encoded['build/dgx_fonts/TerminusTTFMedium12.dgxf'] = font.toString('base64');
        await evaluate(`(async () => {
            const given = ${JSON.stringify(encoded)}, files = {};
            for (const [where, text] of Object.entries(given)) files[where] = Uint8Array.from(atob(text), (c) => c.charCodeAt(0));
            window.savedByTest = {};
            await ${store}.open(dgxUiMemoryHost('demo', files, (where, text) => ((window.savedByTest[where] = text), true)));
        })()`);
        check(await evaluate(`${store}.current === 'main/home.json' && ${store}.verdicts.page.code === 0 &&
                              ${store}.verdicts.fonts[0].verdict.code === 0`),
              'the project open, its page and font taken');
        await until(`${store}.drawn > 0`, 'the panel drawn');
        await sleep(300);
        const lit = await evaluate(`(() => {
            const canvas = document.querySelector('.dgx-ui-builder canvas');
            const data = canvas.getContext('2d').getImageData(0, 0, canvas.width, canvas.height).data;
            const seen = new Set();
            const count = new Map();
            for (let k = 0; k < data.length; k += 4) {
                const colour = data[k] << 16 | data[k + 1] << 8 | data[k + 2];
                seen.add(colour), count.set(colour, (count.get(colour) ?? 0) + 1);
            }
            const most = [...count].sort((a, b) => b[1] - a[1])[0][0];
            return [canvas.width, canvas.height, seen.size, [most >> 16, most >> 8 & 255, most & 255]];
        })()`);
        /* the paper the most of it, #102030 as a panel of 16 bits gives it back, the ink and the fill beside it */
        check(lit[0] === 320 && lit[1] === 240 && lit[2] >= 3 && [0x10, 0x20, 0x30].every((value, k) => Math.abs(lit[3][k] - value) < 8),
              'the canvas holds the page, in its colours: ' + JSON.stringify(lit));

        /* a click on the button: selected, its outline on its box; at a zoom of 2 its point read in the panel's pixels is
           far from its point on the page */
        const click = async (x, y) => {
            await send('Input.dispatchMouseEvent', { type: 'mouseMoved', x, y });
            await send('Input.dispatchMouseEvent', { type: 'mousePressed', x, y, button: 'left', clickCount: 1 });
            await send('Input.dispatchMouseEvent', { type: 'mouseReleased', x, y, button: 'left', clickCount: 1 });
        };
        const label = await evaluate(`(() => {
            const store = ${store};
            store.select([2]);
            const box = store.box, canvas = document.querySelector('.dgx-ui-builder canvas').getBoundingClientRect();
            store.select([]);
            return JSON.stringify({box, left: canvas.left, top: canvas.top, zoom: store.zoom});
        })()`).then(JSON.parse);
        check(label.box && label.box.h === 30 && label.zoom === 2, 'the button laid: ' + JSON.stringify(label));
        await click(label.left + (label.box.x + label.box.w / 2) * label.zoom, label.top + (label.box.y + label.box.h / 2) * label.zoom);
        await until(`JSON.stringify(${store}.selection) === '[2]'`, 'a click on the button selects it');
        await sleep(100);
        const outline = await evaluate(`(() => {
            const box = document.querySelector('.dgx-ui-builder .outline').getBoundingClientRect();
            return [box.left, box.top, box.width, box.height];
        })()`);
        const { box, zoom } = label;
        const expected = [label.left + box.x * zoom, label.top + box.y * zoom, box.w * zoom, box.h * zoom];
        check(outline.every((value, k) => Math.abs(value - expected[k]) < 1.5), `the outline on the button's box: ${outline}, ${expected}`);
        check(await evaluate(`document.querySelector('.dgx-ui-builder .widgets .node.here').textContent.startsWith('Button')`), 'the tree marks it');
        /* Try: the panel where it was, its keys in the row that is always there; a press of the button said in words */
        const stageTop = () => evaluate(`document.querySelector('.dgx-ui-builder .stage').getBoundingClientRect().top`);
        const topInSelect = await stageTop();
        const namesBefore = await evaluate(`${store}.files['main/names.txt'].text`);
        await evaluate(`(${store}.addNamesLine(['on_event', 'go', 'go']), ${store}.setKey('on_event', 'go'))`);
        await until(`${store}.verdicts.page.code === 0`, 'the button told of by a function of the names file');
        await evaluate(`document.querySelectorAll('.dgx-ui-builder .toolbar input[type=radio]')[1].click()`);
        await until(`${store}.trying && document.querySelectorAll('.dgx-ui-builder .keys-row .keys button').length === 6`, 'Try: its six keys');
        check(await stageTop() === topInSelect, `the panel where it was in Select: ${await stageTop()}, ${topInSelect}`);
        await click(label.left + (label.box.x + label.box.w / 2) * label.zoom, label.top + (label.box.y + label.box.h / 2) * label.zoom);
        await until(`(document.querySelector('.dgx-ui-builder .events .event:last-child')?.textContent ?? '') === 'Button “Go”: activated'`,
                    'the press said in words: ' + await evaluate(`${store}.events.join('|')`));
        await evaluate(`document.querySelectorAll('.dgx-ui-builder .toolbar input[type=radio]')[0].click()`);
        await until(`!${store}.trying && (document.querySelector('.dgx-ui-builder .keys-row')?.textContent ?? '').includes('A click on the panel selects')`,
                    'Select: what a click does, in the same row');
        await evaluate(`(${store}.undo(), ${store}.setText('names', ${store}.files['main/names.txt'].saved ?? ''))`);
        check(await evaluate(`${store}.files['main/names.txt'].text`) === namesBefore && await evaluate(`${store}.verdicts.page.code === 0`), 'the names file and page as before');
        await evaluate(`${store}.select([0])`);

        /* its text typed in the properties */
        const original = await evaluate(`${store}.files['main/home.json'].text`);
        await evaluate(`(() => {
            const field = document.querySelector('.dgx-ui-builder .field[data-key="text"]');
            const input = field.querySelector('input'); input.focus(); input.select();
        })()`);
        await send('Input.insertText', { text: 'Hi there' });
        await until(`${store}.files['main/home.json'].text.includes('"text": "Hi there"')`, 'the text typed reaches the description');
        check(await evaluate(`${store}.verdicts.page.code === 0 && ${store}.dirty.includes('main/home.json')`), 'taken, and the file edited');

        /* Ctrl+Z, outside a field */
        const key = (keyName, code, keyCode, modifiers = 0) => [
            send('Input.dispatchKeyEvent', { type: 'rawKeyDown', key: keyName, code, windowsVirtualKeyCode: keyCode, modifiers }),
            send('Input.dispatchKeyEvent', { type: 'keyUp', key: keyName, code, windowsVirtualKeyCode: keyCode, modifiers }),
        ];
        await evaluate('document.activeElement.blur()');
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await until(`${store}.files['main/home.json'].text === ${JSON.stringify(original)}`, 'Ctrl+Z gives the file back');
        /* Delete on the selection, then Ctrl+Y and Ctrl+Z */
        await evaluate(`${store}.select([1])`);
        await Promise.all(key('Delete', 'Delete', 46));
        await until(`${store}.tree.length === 3 && !${store}.files['main/home.json'].text.includes('slider')`, 'Delete removes the selection');
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await until(`${store}.tree.length === 4`, 'Ctrl+Z brings it back');
        await Promise.all(key('y', 'KeyY', 89, 2));
        await until(`${store}.tree.length === 3`, 'Ctrl+Y removes it again');
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await until(`${store}.tree.length === 4`, 'and Ctrl+Z once more');
        /* the arrows of the tree */
        await evaluate(`(${store}.select([0]), document.querySelector('.dgx-ui-builder .widgets').focus())`);
        await Promise.all(key('ArrowDown', 'ArrowDown', 40));
        await until(`JSON.stringify(${store}.selection) === '[1]'`, 'ArrowDown: the next widget');
        await Promise.all(key('ArrowUp', 'ArrowUp', 38));
        await until(`JSON.stringify(${store}.selection) === '[0]'`, 'ArrowUp: the one before');

        /* Ctrl+S: a description by hand, so a word first, then the file */
        await evaluate(`${store}.setNumber('want', '')`);
        await evaluate(`(${store}.select([0]), ${store}.setPair('want', '0', '44'))`);
        await Promise.all(key('s', 'KeyS', 83, 2));
        await until(`!!document.querySelector('.dgx-ui-builder .asking')`, 'Ctrl+S asks before writing in the builder\'s form');
        check(await evaluate('Object.keys(window.savedByTest).length === 0'), 'nothing written before the word');
        await evaluate(`document.querySelector('.dgx-ui-builder .asking button').click()`);
        await until(`(window.savedByTest['main/home.json'] || '').includes('"want": [0, 44]')`, 'saved after it');
        check(await evaluate(`!${store}.dirty.length && !document.querySelector('.dgx-ui-builder .asking')`), 'nothing edited after');

        /* the text of the page, refused: the verdict and the cursor */
        await evaluate(`${store}.setText('page', ${store}.files['main/home.json'].text.replace('"max": 100', '"max": 100, "pad": 1'))`);
        await evaluate(`${store}.showText('page')`);
        await until(`document.activeElement && document.activeElement.tagName === 'TEXTAREA'`, 'the view of the text, the cursor in it');
        const cursor = await evaluate(`(() => {
            const area = document.activeElement;
            return area.value.slice(area.selectionStart, area.selectionStart + 5);
        })()`);
        check(cursor === '"pad"', 'the cursor at the key the loader refuses: ' + JSON.stringify(cursor));
        check(await evaluate(`document.querySelector('.dgx-ui-builder .verdict').textContent.includes('DGX_UI_LOAD_FIELD')`), 'the verdict in words');
        await evaluate(`(${store}.undo(), ${store}.view = 'page')`);

        /* Ctrl+Z within a field is the field's: the builder's history untouched */
        const steps = `${store}.raw.histories.get('main/home.json').past.length`;
        const before = await evaluate(steps);
        await evaluate(`(() => {
            const field = document.querySelector('.dgx-ui-builder .field[data-key="text"]');
            field.querySelector('input').focus();
        })()`);
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await sleep(200);
        check((await evaluate(steps)) === before, 'Ctrl+Z in a field leaves the builder\'s history: ' + before);
        await evaluate('document.activeElement.blur()');

        /* the appearance by its forms: a colour typed reaches the panel at once, as the board's depth shows it; Ctrl+Z */
        const sliderAt = await evaluate(`(() => { const store = ${store}; store.select([1]); const box = store.box; store.select([]);
                                                 return [Math.round(box.x + box.w * 3 / 4), Math.round(box.y + box.h / 2)]; })()`);
        const pixelAt = (x, y) => evaluate(`(() => {
            const canvas = document.querySelector('.dgx-ui-builder canvas');
            return [...canvas.getContext('2d').getImageData(${x}, ${y}, 1, 1).data.slice(0, 3)];
        })()`);
        const canvasNow = () => evaluate(`(() => {
            const canvas = document.querySelector('.dgx-ui-builder canvas');
            return Array.from(canvas.getContext('2d').getImageData(0, 0, canvas.width, canvas.height).data).join();
        })()`);
        const shownAt16 = async (hex) => evaluate(`(() => { const at = DgxUiAppearance.colorAtDepth('${hex}', 16);
                                                          return [1, 3, 5].map((k) => parseInt(at.slice(k, k + 2), 16)); })()`);
        const pixelIs = async (expected, what) => {
            for (const end = Date.now() + 5000; Date.now() < end; await sleep(50))
                if (JSON.stringify(await pixelAt(...sliderAt)) === JSON.stringify(expected)) return check(true, what);
            return check(false, `${what}: ${await pixelAt(...sliderAt)}, not ${expected}`);
        };
        await pixelIs(await shownAt16('#f0a03c'), 'the slider\'s track in the accent');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .tabs button')].find((one) => one.textContent.trim() === 'Appearance').click()`);
        await until(`!!document.querySelector('.dgx-ui-builder .appearance .color')`, 'the Appearance tab open, its colours listed');
        const rowOf = (name) => `[...document.querySelectorAll('.dgx-ui-builder .appearance .color')].find((row) => row.querySelector('.entry-name').value === '${name}')`;
        await evaluate(`(() => { const input = ${rowOf('accent')}.querySelector('.hex'); input.focus(); input.select(); })()`);
        await send('Input.insertText', { text: '#00ff00' });
        await until(`${store}.files['main/look.json'].text.includes('"accent": "#00ff00"')`, 'a hex typed reaches the appearance');
        await pixelIs([0, 255, 0], 'and the panel at once');
        const passes = await evaluate(`(() => {
            const store = ${store}, times = [];
            for (let k = 0; k < 20; ++k) {
                const at = performance.now();
                store.setColor('accent', k % 2 ? '#00ff00' : '#00fe00', store.lookFold(['colors', 'accent']));
                store.paint(performance.now() + 100000 + k);
                times.push(performance.now() - at);
            }
            times.sort((a, b) => a - b);
            return [times[10], times[19]];
        })()`);
        passMs = passes;
        check(passes[0] < 16, `a colour's pass, the appearance and the page loaded again and drawn: ${passes[0].toFixed(2)} ms, at most ${passes[1].toFixed(2)}`);
        await evaluate('document.activeElement.blur()');
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await until(`${store}.files['main/look.json'].text === ${JSON.stringify(files['main/look.json'])}`, 'Ctrl+Z gives the appearance back');
        await pixelIs(await shownAt16('#f0a03c'), 'and the panel');
        check(await evaluate(`${store}.files['main/home.json'].text === ${JSON.stringify(files['main/home.json'])} || !${store}.dirty.includes('main/home.json')`),
              'the page untouched by it');
        await evaluate(`(() => { const input = ${rowOf('border')}.querySelector('.hex'); input.focus(); input.select(); })()`);
        await send('Input.insertText', { text: 'gainsboro' });
        await until(`${store}.files['main/look.json'].text.includes('"border": "#dcdcdc"') &&
                     ${rowOf('border')}.querySelector('.named').textContent.trim() === 'gainsboro'`, 'a name of DGX\'s typed: hex written, the name shown');
        await evaluate(`(() => { const picker = ${rowOf('accent')}.querySelector('input[type=color]'); picker.value = '#0000ff';
                                 picker.dispatchEvent(new Event('input', { bubbles: true })); })()`);
        await until(`${store}.files['main/look.json'].text.includes('"accent": "#0000ff"')`, 'the picker\'s colour taken at the next frame');
        await pixelIs(await shownAt16('#0000ff'), 'and drawn');
        check(await evaluate(`(() => { const swatches = ${rowOf('accent')}.querySelectorAll('.swatch');
                                       return swatches.length === 2 && swatches[1].title.includes('16'); })()`), 'its swatch twice, the second at 16 bits');

        /* a look added from its draw: its fields the module's description of the draw */
        await evaluate(`(() => {
            const add = [...document.querySelectorAll('.dgx-ui-builder .appearance .add')].find((one) => one.querySelector('select'));
            const name = add.querySelector('input'); name.value = 'toggle'; name.dispatchEvent(new Event('input', { bubbles: true }));
            const draw = add.querySelector('select'); draw.value = 'switch'; draw.dispatchEvent(new Event('change', { bubbles: true }));
        })()`);
        await sleep(50);
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .appearance .add')].find((one) => one.querySelector('select')).querySelector('button').click()`);
        await until(`JSON.stringify([...document.querySelectorAll('.dgx-ui-builder .appearance .form .field .key')].map((one) => one.textContent.trim())) ===
                     JSON.stringify(['name', 'draw', 'fill', 'params', 'track', 'fill', 'knob', 'focused', 'disabled'])`, 'a look of a switch: its fields as the docs list them');
        check(await evaluate(`${store}.verdicts.appearance.code === 0 && JSON.parse(${store}.files['main/look.json'].text).looks.toggle.draw === 'switch'`),
              'taken, written');

        /* a look of the frame of nine pictures under the word "button": the names' pictures to choose, the first of nine
           given; one of fewer refused in the words of the need; the button Go framed by the pieces given */
        const canvasPlain = await canvasNow();
        await evaluate(`(() => {
            const add = [...document.querySelectorAll('.dgx-ui-builder .appearance .add')].find((one) => one.querySelector('select'));
            const name = add.querySelector('input'); name.value = 'button'; name.dispatchEvent(new Event('input', { bubbles: true }));
            const draw = add.querySelector('select'); draw.value = 'nine'; draw.dispatchEvent(new Event('change', { bubbles: true }));
        })()`);
        await sleep(50);
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .appearance .add')].find((one) => one.querySelector('select')).querySelector('button').click()`);
        const pieces = `[...document.querySelectorAll('.dgx-ui-builder .appearance .form .field')].find((one) => one.querySelector('.key').textContent.trim() === 'pieces')`;
        await until(`!!${pieces} && ${pieces}.querySelector('select').value === 'card'`, 'a look of the frame: its pieces the first picture of nine');
        check(await evaluate(`JSON.stringify([...${pieces}.querySelectorAll('option')].map((one) => one.textContent.trim())) ===
                              JSON.stringify(['—', 'one (1, fewer than 9)', 'card (9)'])`), 'the names\' pictures to choose, with their counts');
        await sleep(300);
        const canvasFramed = await canvasNow();
        check(canvasFramed !== canvasPlain, 'the button framed by the pieces');
        await evaluate(`(() => { const select = ${pieces}.querySelector('select'); select.value = 'one'; select.dispatchEvent(new Event('change', { bubbles: true })); })()`);
        await until(`(document.querySelector('.dgx-ui-builder .appearance .verdict') || {}).textContent === 'pieces: 9 pictures needed, the table\\'s "one" has 1'`,
                    'one picture for nine: refused in the words of the need');
        await evaluate(`(() => { const select = ${pieces}.querySelector('select'); select.value = 'card'; select.dispatchEvent(new Event('change', { bubbles: true })); })()`);
        await until(`${store}.verdicts.appearance.code === 0 && !document.querySelector('.dgx-ui-builder .appearance .verdict')`, 'card again: taken');
        await sleep(300);
        check((await canvasNow()) === canvasFramed, 'the panel framed again, the same');
        await evaluate(`${store}.removeEntry('looks', 'button')`);
        await sleep(300);
        check((await canvasNow()) === canvasPlain, 'the look deleted: the panel as it was');

        /* a look renamed from its form: the page that names it carried, the panel the same; Ctrl+Z in both */
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .appearance .entries .node')].find((one) => one.textContent.trim() === 'caption').click()`);
        await until(`(document.querySelector('.dgx-ui-builder .appearance .form .entry-name') || {}).value === 'caption'`, 'the look picked');
        const canvasBefore = await canvasNow(), homeBefore = await evaluate(`${store}.files['main/home.json'].text`);
        await evaluate(`(() => { const name = document.querySelector('.dgx-ui-builder .appearance .form .entry-name'); name.value = 'title';
                                 name.dispatchEvent(new Event('change', { bubbles: true })); })()`);
        await until(`!!document.querySelector('.dgx-ui-builder .appearance .asking')`, 'the rename says first what it changes');
        check(await evaluate(`document.querySelector('.dgx-ui-builder .appearance .asking').textContent.includes('main/home.json')`), 'the page named');
        await evaluate(`document.querySelector('.dgx-ui-builder .appearance .asking button').click()`);
        await until(`${store}.files['main/home.json'].text.includes('"look": "title"') && ${store}.files['main/look.json'].text.includes('"title": {')`,
                    'renamed in the appearance and in the page');
        await sleep(200);
        check((await canvasNow()) === canvasBefore, 'the panel the same');
        await evaluate('document.activeElement.blur()');
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await until(`${store}.files['main/home.json'].text === ${JSON.stringify(homeBefore)} && ${store}.files['main/look.json'].text.includes('"caption": {')`,
                    'Ctrl+Z gives both back');
        await evaluate(`${store}.setTab('properties')`);

        /* the names file by its forms: an expression typed, a name the page misses added, a rename carried into the
           page and undone in both */
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .tabs button')].find((one) => one.textContent.trim() === 'Names').click()`);
        await until(`document.querySelectorAll('.dgx-ui-builder .names .name-row').length === 10`, 'the Names tab, its ten lines');
        const nameRow = (name) => `[...document.querySelectorAll('.dgx-ui-builder .names .name-row')].find((row) => row.querySelector('.entry-name').value === '${name}')`;
        await evaluate(`(() => { const input = ${nameRow('volume')}.querySelector('.expr'); input.focus(); input.select(); })()`);
        await send('Input.insertText', { text: '&room_volume' });
        await until(`${store}.files['main/names.txt'].text.includes('value volume &room_volume\\n') && ${store}.verdicts.names.code === 0`,
                    'an expression typed reaches the names file');
        await evaluate('document.activeElement.blur()');
        await evaluate(`(${store}.setTab('properties'), ${store}.select([1]), ${store}.setKey('value', 'bass'), ${store}.setTab('names'))`);
        await until(`${store}.verdicts.page.code > 0 && !!document.querySelector('.dgx-ui-builder .names .missing')`, 'a value the file has not: missing, listed');
        await evaluate(`document.querySelector('.dgx-ui-builder .names .missing button').click()`);
        await until(`/^value +bass +&bass$/m.test(${store}.files['main/names.txt'].text) && ${store}.verdicts.page.code === 0 &&
                     !document.querySelector('.dgx-ui-builder .names .missing')`, 'added from the list: the page taken');
        const homeNow = await evaluate(`${store}.files['main/home.json'].text`), namesNow = await evaluate(`${store}.files['main/names.txt'].text`);
        await evaluate(`(() => { const name = ${nameRow('bass')}.querySelector('.entry-name'); name.value = 'low';
                                 name.dispatchEvent(new Event('change', { bubbles: true })); })()`);
        await until(`!!document.querySelector('.dgx-ui-builder .names .asking')`, 'the rename says first what it changes');
        await evaluate(`document.querySelector('.dgx-ui-builder .names .asking button').click()`);
        await until(`${store}.files['main/home.json'].text.includes('"value": "low"') && /^value +low +&bass$/m.test(${store}.files['main/names.txt'].text)`,
                    'renamed in the file and the page, its C kept');
        await evaluate('document.activeElement.blur()');
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await until(`${store}.files['main/home.json'].text === ${JSON.stringify(homeNow)} && ${store}.files['main/names.txt'].text === ${JSON.stringify(namesNow)}`,
                    'Ctrl+Z gives both back');
        await evaluate(`${store}.setTab('properties')`);

        /* the language */
        await evaluate(`${store}.setLanguage('ru')`);
        await until(`document.querySelector('.dgx-ui-builder h1').textContent === 'Построитель dgx-ui'`, 'the page in Russian');
        await evaluate(`${store}.setLanguage('en')`);

        await sleep(200);
        const shot = await send('Page.captureScreenshot', { format: 'png' });
        fs.writeFileSync(screenshot, Buffer.from(shot.data, 'base64'));
        check(fs.statSync(screenshot).size > 10000, 'a screenshot kept: ' + screenshot);

        /* a builder mounted by another page, as boards' page mounts it: the project's host given opened, opened at once; the
           line that points to boards' page shown by default where the project has boards, not with boardsLine false; no
           agent with agent false */
        const mountedOut = await evaluate(`(async () => {
            const files = { 'CMakeLists.txt': new TextEncoder().encode('dgx_ui_tree(main/home.json)\\n'),
                            'main/home.json': new TextEncoder().encode('{"dgx-ui": 1, "tree": {"kind": "box"}}\\n'),
                            'managed_components/jef-sure__boards/tools/boards_mcp.py': new TextEncoder().encode('#\\n') };
            const said = {};
            const link = () => ({ stop: () => {}, say: () => {} }); // an agent's link that polls nothing
            for (const [key, options] of [['plain', {}], ['boards', { agent: false, boardsLine: false }],
                                          ['hosted', { agent: true, dialog: false, boardsLine: false, languageSelector: false, start: { language: 'ru' } }],
                                          ['own', { agent: true }]]) {
                const element = document.createElement('div');
                document.body.appendChild(element);
                const host = dgxUiMemoryHost('b', files, () => true);
                host.agent = (store) => ((window.agentAsked = (window.agentAsked ?? 0) + 1), link()); // as a server's host gives it
                const mounted = await dgxUiBuilderMount(element, { host, start: { language: 'en' }, ...options });
                const store = mounted.store;
                await new Promise((done) => setTimeout(done, 100));
                if (!options.agent) store.startAgent(link());
                const line = element.querySelector('.boards');
                said[key] = { current: store.current, line: line ? line.textContent.trim() : null, agent: store.agent, picker: !!element.querySelector('input[webkitdirectory]'),
                              dialog: !!element.querySelector('.agent'), selector: !!element.querySelector('select[aria-label]') &&
                              [...element.querySelectorAll('select')].some((one) => [...one.options].some((option) => option.value === 'ru')),
                              language: store.language };
                if (key === 'hosted') {
                    mounted.setLanguage('en');
                    await new Promise((done) => setTimeout(done, 50));
                    said[key].languageAfter = store.language;
                }
                element.remove();
            }
            return said;
        })()`);
        check(mountedOut.plain.current === 'main/home.json' && mountedOut.boards.current === 'main/home.json' && !mountedOut.boards.picker,
              'a host given opened: the project opened at once, no folder to choose: ' + JSON.stringify(mountedOut));
        check(mountedOut.plain.line?.includes('managed_components/jef-sure__boards/tools/boards_mcp.py --serve') && mountedOut.plain.agent === true,
              'by default: the line to boards\' page, an agent may start: ' + JSON.stringify(mountedOut.plain));
        check(mountedOut.boards.line === null && mountedOut.boards.agent === false, 'boardsLine false, agent false: no line, no agent: ' + JSON.stringify(mountedOut.boards));
        check(mountedOut.hosted.agent === true && !mountedOut.hosted.dialog && !mountedOut.hosted.selector && mountedOut.hosted.language === 'ru' &&
              mountedOut.hosted.languageAfter === 'en', 'agent true, dialog false, languageSelector false: the host\'s agent started, no dialog, no selector, ' +
              'the page\'s language, setLanguage(): ' + JSON.stringify(mountedOut.hosted));
        check(mountedOut.own.agent === true && mountedOut.own.dialog && mountedOut.own.selector, 'agent true by default: the dialog and the selector: ' +
              JSON.stringify(mountedOut.own));

        /* a project that does not open: said in the page, where no project is, with no dialog too */
        const failedOpen = await evaluate(`(async () => {
            const element = document.createElement('div');
            document.body.appendChild(element);
            await dgxUiBuilderMount(element, { open: async () => { throw new Error('the folder is gone'); }, dialog: false, start: { language: 'en' } });
            await new Promise((done) => setTimeout(done, 100));
            const said = element.querySelector('.open-error')?.textContent.trim() ?? null;
            element.remove();
            return said;
        })()`);
        check(failedOpen === 'The project did not open: the folder is gone', 'a project that did not open, said: ' + failedOpen);

        /* the same project on the disk, through tools/dgx_ui_serve.py: the page by the link it prints opens the project at
           once, with nothing to choose; a description saved goes to the file, and a file the build reads is refused,
           saying why */
        const folder = fs.mkdtempSync(path.join(os.tmpdir(), 'dgx-ui-served-')), project = path.join(folder, 'demo');
        for (const [where, text] of Object.entries(encoded)) {
            fs.mkdirSync(path.dirname(path.join(project, where)), { recursive: true });
            fs.writeFileSync(path.join(project, where), Buffer.from(text, 'base64'));
        }
        server = spawn('python3', [path.join(ROOT, 'tools', 'dgx_ui_serve.py'), '--project', project, '--port', '0'], { stdio: ['ignore', 'pipe', 'inherit'] });
        const link = await new Promise((done, fail) => {
            let out = '';
            server.stdout.on('data', (data) => {
                out += data;
                const found = out.match(/^(http:\/\/127\.0\.0\.1:\d+\/editor\/#project=[\w-]+)$/m);
                if (found) done(found[1]);
            });
            server.once('exit', () => fail(new Error('the server stopped: ' + out)));
            setTimeout(() => fail(new Error('no link from the server in 20 s: ' + out)), 20000);
        });
        await send('Page.navigate', { url: link });
        await until(`typeof dgxUiBuilderStore === 'function' && ${store}.ready && ${store}.project?.name === 'demo' && ${store}.current === 'main/home.json'`,
                    'the served page opens its project at once', 20000);
        check(await evaluate(`![...document.querySelectorAll('.dgx-ui-builder header button')].some((one) => one.textContent.includes('Open a project')) &&
                              !document.querySelector('.dgx-ui-builder input[type=file]')`), 'no folder to choose on the served page');
        await until(`${store}.drawn > 0`, 'its panel drawn');
        check(await evaluate(`(async () => { const host = ${store}.raw.host;
                                             return (await host.read('main/none.json')) === null && (await host.list('nothing')) === null &&
                                                    (await host.list('main')).some((entry) => entry.name === 'home.json'); })()`),
              'a file and a folder not there: null, as the host of the disk gives them');
        /* nothing edited: leaving asks nothing; a page edited: its dot, Save names the count, leaving asks first */
        const leaving = `(() => { const event = new Event('beforeunload', { cancelable: true }); window.dispatchEvent(event); return event.defaultPrevented; })()`;
        check(!(await evaluate(leaving)), 'nothing edited: leaving asks nothing');
        await evaluate(`(${store}.select([0]), ${store}.setPair('want', '0', '48'))`);
        await until(`!!document.querySelector('.dgx-ui-builder .pages .node.here .dot') &&
                     document.querySelector('.dgx-ui-builder header button.save').textContent.trim() === 'Save 1 file'`, 'the page edited: its dot, Save 1 file');
        check(await evaluate(leaving), 'a page edited: leaving asks first');
        await evaluate(`${store}.setColor('accent', '#123456')`);
        await until(`document.querySelector('.dgx-ui-builder header button.save').textContent.trim() === 'Save 2 files'`, 'and its appearance: Save 2 files');
        await evaluate(`${store}.save(true)`);
        await until(`!!document.querySelector('.dgx-ui-builder .asking')`, 'the word asked before writing in the builder\'s form');
        await evaluate(`document.querySelector('.dgx-ui-builder .asking button').click()`);
        const home = path.join(project, 'main', 'home.json');
        let written = '';
        for (const end = Date.now() + 10000; Date.now() < end && !written.includes('"want": [0, 48]'); await sleep(100)) written = fs.readFileSync(home, 'utf8');
        check(written.includes('"want": [0, 48]'), 'saved to the file on the disk: ' + written.slice(0, 200));
        check(fs.readFileSync(path.join(project, 'main', 'look.json'), 'utf8') === await evaluate(`${store}.files['main/look.json'].text`) &&
              fs.readFileSync(path.join(project, 'main', 'look.json'), 'utf8').includes('"accent": "#123456"'), 'the appearance saved with it, in its form');
        check(await evaluate(`!${store}.dirty.length && ${store}.raw.host.inPlace`), 'nothing edited after, written in place');
        check(!(await evaluate(leaving)) && await evaluate(`!document.querySelector('.dgx-ui-builder .pages .dot')`), 'saved: no dot, leaving asks nothing');
        /* a names file a call names, not on the disk yet: made of the names its page misses, written by the server */
        await evaluate(`(${store}.choose('main/other.json'), ${store}.setTab('names'))`);
        await until(`${store}.files['main/fresh.txt']?.missing && document.querySelectorAll('.dgx-ui-builder .names .missing').length >= 3`,
                    'the Names tab on a file not there, the names its page misses listed');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .names button')].find((one) => one.textContent.trim() === 'Add all').click()`);
        await until(`${store}.verdicts.page.code === 0 && ${store}.verdicts.names.code === 0`, 'all added: the page taken');
        await evaluate(`${store}.save(true)`);
        const fresh = path.join(project, 'main', 'fresh.txt');
        for (const end = Date.now() + 10000; Date.now() < end && !fs.existsSync(fresh); await sleep(100));
        check(fs.existsSync(fresh) && fs.readFileSync(fresh, 'utf8') === await evaluate(`${store}.files['main/fresh.txt'].text`) &&
              fs.readFileSync(fresh, 'utf8').includes('value') && fs.readFileSync(fresh, 'utf8').includes('level'), 'the names file written on the disk');
        /* under the server's Content-Security-Policy a page sends nothing to another host, by fetch nor by an image */
        const blockedBefore = errors.length;
        const out = await evaluate(`(async () => {
            const seen = [];
            document.addEventListener('securitypolicyviolation', (event) => seen.push(event.violatedDirective));
            const fetched = await fetch('http://example.com/leak?x=1').then(() => 'sent', () => 'blocked');
            const image = new Image();
            const loaded = await new Promise((done) => { image.onload = () => done('sent'); image.onerror = () => done('blocked'); image.src = 'http://example.com/leak.png'; });
            await new Promise((done) => setTimeout(done, 200));
            return { fetched, loaded, seen };
        })()`);
        check(out.fetched === 'blocked' && out.loaded === 'blocked' && out.seen.some((one) => one.startsWith('connect-src')) &&
              out.seen.some((one) => one.startsWith('img-src')), 'a fetch and an image of another host blocked by the policy: ' + JSON.stringify(out));
        errors.splice(blockedBefore); // the browser's own lines of the two refusals, the errors expected
        const errorsBefore = errors.length;
        const refusal = await evaluate(`${store}.raw.host.write('main/CMakeLists.txt', 'spoiled').then(() => 'written', (error) => error.message)`);
        await sleep(200);
        /* the browser's own line of the answer refused, the one error expected */
        const refused = errors.splice(errorsBefore).filter((line) => !/status of 400/.test(line));
        errors.push(...refused);
        check(/build's own/.test(refusal) && fs.readFileSync(path.join(project, 'main', 'CMakeLists.txt'), 'utf8') === files['main/CMakeLists.txt'],
              'a CMakeLists.txt refused, saying why: ' + refusal);
        server.kill('SIGKILL');
        server = null;

        /* a project of no page, served: the page says so with the form of New page open; a name typed and the page made
           on the disk, its line at the end of main/CMakeLists.txt; the page open, its box selected, Add at hand */
        const empty = path.join(folder, 'empty');
        fs.mkdirSync(path.join(empty, 'main'), { recursive: true });
        fs.writeFileSync(path.join(empty, 'CMakeLists.txt'), 'cmake_minimum_required(VERSION 3.16)\nproject(empty)\n');
        fs.writeFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'idf_component_register(SRCS "main.c")\n');
        fs.writeFileSync(path.join(empty, 'main', 'main.c'), 'void app_main(void) {}\n');
        // the DGX given as the project's copy of the registry, its CHECKSUMS.json written as the component manager writes it
        const dgxCopy = path.join(empty, 'managed_components', 'jef-sure__dgx');
        const notCopied = /(^|\/)(\.git|build|__pycache__|CHECKSUMS\.json)$/;
        if (fs.existsSync(path.join(dgxGiven, '.git'))) {
            // a checkout: the files git keeps or would, not the builds of its examples, gigabytes, copied and hashed in time
            const kept = execFileSync('git', ['-C', dgxGiven, 'ls-files', '-z', '-co', '--exclude-standard'], { encoding: 'utf8' }).split('\0');
            for (const rel of kept.filter((rel) => rel && !notCopied.test('/' + rel))) {
                const from = path.join(dgxGiven, rel);
                if (!fs.existsSync(from) || !fs.statSync(from).isFile()) continue; // deleted and not yet committed
                fs.mkdirSync(path.dirname(path.join(dgxCopy, rel)), { recursive: true });
                fs.copyFileSync(from, path.join(dgxCopy, rel));
            }
        } else fs.cpSync(dgxGiven, dgxCopy, { recursive: true, filter: (from) => !notCopied.test(from.slice(dgxGiven.length)) });
        const sums = [];
        const sum = (at) => {
            for (const entry of fs.readdirSync(at, { withFileTypes: true })) {
                const full = path.join(at, entry.name);
                if (entry.isDirectory()) sum(full);
                else sums.push({ path: path.relative(dgxCopy, full).split(path.sep).join('/'), size: fs.statSync(full).size,
                                 hash: require('crypto').createHash('sha256').update(fs.readFileSync(full)).digest('hex') });
            }
        };
        sum(dgxCopy);
        fs.writeFileSync(path.join(dgxCopy, 'CHECKSUMS.json'), JSON.stringify({ version: '1.0', algorithm: 'sha256', files: sums }));
        server = spawn('python3', [path.join(ROOT, 'tools', 'dgx_ui_serve.py'), '--project', empty, '--port', '0', '--examples', path.join(ROOT, 'test', 'host', 'examples')],
                       { stdio: ['ignore', 'pipe', 'inherit'], env: { ...process.env, XDG_CACHE_HOME: path.join(folder, 'cache') } });
        const emptyLink = await new Promise((done, fail) => {
            let out = '';
            server.stdout.on('data', (data) => {
                out += data;
                const found = out.match(/^(http:\/\/127\.0\.0\.1:\d+\/editor\/#project=[\w-]+)$/m);
                if (found) done(found[1]);
            });
            server.once('exit', () => fail(new Error('the server stopped: ' + out)));
            setTimeout(() => fail(new Error('no link from the server in 20 s: ' + out)), 20000);
        });
        await send('Page.navigate', { url: emptyLink });
        await until(`typeof dgxUiBuilderStore === 'function' && ${store}.ready && ${store}.project?.name === 'empty' && !!document.querySelector('.dgx-ui-builder .new-page input')`,
                    'a project of no page: the form of New page open', 20000);
        check(await evaluate(`document.querySelector('.dgx-ui-builder .pages').textContent.includes('No page yet')`), 'no page yet, said');
        /* a project of no page opens on the gallery: the examples of the pool, each a button by its name and its page drawn,
           and an empty page last; an example looked at stands on the panel, tried, until Esc gives the gallery back */
        await until(`[...document.querySelectorAll('.dgx-ui-builder .gallery .card')].map((one) => one.querySelector('.card-name').textContent.trim()).join('|') === 'Tiny|Second|An empty page' &&
                     !document.querySelector('.dgx-ui-builder .properties')`, 'the gallery: two examples and an empty page, no properties');
        check(await evaluate(`document.querySelector('.dgx-ui-builder .gallery .card .card-name').tagName === 'BUTTON'`), 'an example\'s name is its button');
        await until(`${store}.thumbsDrawn >= 2`, 'the pictures of the examples drawn', 30000);
        await evaluate(`document.querySelector('.dgx-ui-builder .gallery .card .card-name').click()`);
        await until(`${store}.example?.key === 'tiny' && !document.querySelector('.dgx-ui-builder .gallery') && !!document.querySelector('.dgx-ui-builder .stage canvas')`,
                    'an example on the panel');
        check(await evaluate(`(document.querySelector('.dgx-ui-builder .toolbar .all-examples')?.textContent ?? '').trim() === '‹ All examples' &&
                              ${store}.trying && document.querySelector('.dgx-ui-builder .start-from .node.here').textContent.trim() === 'Tiny'`),
              'the bar: back to all examples; Try; the pool at the left, the one open marked');
        const planned = await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .sheet .plan code')].map((one) => one.textContent).join('|')`);
        check(planned === 'main/tiny.c|main/tiny.json|main/tiny_look.json|main/display.c|main/CMakeLists.txt|main/main.c', 'the sheet: what starting writes: ' + planned);
        check(await evaluate(`document.querySelector('.dgx-ui-builder .sheet .plan [data-what="main"] .note').textContent.startsWith('yours')`) &&
              await evaluate(`document.querySelector('.dgx-ui-builder .sheet').textContent.includes('boards gives the display')`), 'a main source of the person\'s; no boards, said');
        fs.writeFileSync(path.join(empty, 'main', 'tiny.c'), 'int mine;\n');
        const errorsBeforeStart = errors.length;
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .sheet button')].find((one) => one.textContent.trim() === 'Start from this example').click()`);
        await until(`(document.querySelector('.dgx-ui-builder .sheet .refusal')?.textContent ?? '').includes('main/tiny.c is yours')`, 'a file of the person\'s in the way: named');
        check(await evaluate(`!${store}.project.pages.length`) && !fs.existsSync(path.join(empty, 'main', 'tiny.json')) &&
              fs.readFileSync(path.join(empty, 'main', 'tiny.c'), 'utf8') === 'int mine;\n', 'nothing written');
        fs.rmSync(path.join(empty, 'main', 'tiny.c'));
        errors.splice(errorsBeforeStart, errors.length, ...errors.slice(errorsBeforeStart).filter((line) => !/status of 400.*\/project\/example/.test(line))); // the refusal, expected
        await evaluate(`document.querySelector('.dgx-ui-builder .stage canvas').dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true }))`);
        await until(`!${store}.example && !!document.querySelector('.dgx-ui-builder .gallery')`, 'Esc: the gallery again');
        await evaluate(`(() => { const input = document.querySelector('.dgx-ui-builder .new-page input');
                                 input.value = 'menu', input.dispatchEvent(new Event('input')); })()`);
        await until(`document.querySelector('.dgx-ui-builder .new-page .note').textContent.includes('dgx_ui_tree(menu.json)')`, 'what it makes, said before');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .new-page button')].find((one) => one.textContent.trim() === 'Make the page').click()`);
        await until(`${store}.current === 'main/menu.json' && ${store}.verdicts.page.code === 0 && !!document.querySelector('.dgx-ui-builder .operations')`,
                    'the page made and open, its box selected, Add at hand');
        check(fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8') === 'idf_component_register(SRCS "main.c")\ndgx_ui_tree(menu.json)\n' &&
              JSON.parse(fs.readFileSync(path.join(empty, 'main', 'menu.json'), 'utf8')).name === 'menu', 'the page and its line on the disk');
        /* what the form wrote, said at the foot with Undo: taken back on the disk, made again */
        await until(`(document.querySelector('.dgx-ui-builder footer .last-write')?.textContent ?? '').includes('main/menu.json made')`, 'the write said at the foot');
        await evaluate(`document.querySelector('.dgx-ui-builder footer .last-write button').click()`);
        await until(`${store}.current === null && !${store}.lastWrite && !!document.querySelector('.dgx-ui-builder .new-page input')`, 'taken back: no page again');
        check(fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8') === 'idf_component_register(SRCS "main.c")\n' &&
              !fs.existsSync(path.join(empty, 'main', 'menu.json')), 'the disk as before the page');
        await evaluate(`(() => { const input = document.querySelector('.dgx-ui-builder .new-page input');
                                 input.value = 'menu', input.dispatchEvent(new Event('input')); })()`);
        await until(`[...document.querySelectorAll('.dgx-ui-builder .new-page button')].some((one) => one.textContent.trim() === 'Make the page' && !one.disabled)`, 'the form again');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .new-page button')].find((one) => one.textContent.trim() === 'Make the page').click()`);
        await until(`${store}.current === 'main/menu.json' && ${store}.verdicts.page.code === 0`, 'the page made again');
        /* a page of nothing but its box: what to do next said on the panel, Add named by where it puts a widget, a font
           asked before the appearance, the details of the page's call folded */
        // where the palette says a widget goes, the palette opened and closed again
        const addText = async () => {
            await evaluate(`document.querySelector('.dgx-ui-builder .add-button').click()`);
            await until(`!!document.querySelector('.dgx-ui-builder .palette')`, 'the palette open');
            const said = await evaluate(`[...document.querySelector('.dgx-ui-builder .palette .where').children].filter((one) => !one.classList.contains('close'))
                                         .map((one) => one.textContent.replace(/\\s+/g, ' ').trim()).join(' ')`);
            await evaluate(`document.querySelector('.dgx-ui-builder .palette button').dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape', bubbles: true }))`);
            await until(`!document.querySelector('.dgx-ui-builder .palette')`, 'Esc closes the palette');
            return said;
        };
        await until(`!!document.querySelector('.dgx-ui-builder .stage .empty-page')`, 'an empty page: what to do said on the panel');
        check(await addText() === 'It goes: Into Box', 'the palette says where: into the root, which has no place after it: ' + await addText());
        /* four tabs, none closed: Widget begins with its kind; Page names the page's files, and its text by Edit as text;
           Appearance, with none, its form, a font asked first; Names, with no names file, what one is for */
        const tab = (word) => evaluate(`[...document.querySelectorAll('.dgx-ui-builder .tabs button')].find((one) => one.textContent.trim() === '${word}').click()`);
        check(await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .tabs button')].map((one) => one.textContent.trim() + (one.disabled ? '!' : '')).join('|')`) ===
              'Widget|Page|Appearance|Names', 'four tabs, none disabled');
        check(await evaluate(`document.querySelector('.dgx-ui-builder .widget-tab .field .key')?.textContent.trim()`) === 'Kind', 'Widget begins with the kind');
        await tab('Page');
        await until(`(document.querySelector('.dgx-ui-builder .page-tab')?.textContent ?? '').includes('made by main/CMakeLists.txt:2')`, 'Page: the page\'s call');
        await evaluate(`document.querySelector('.dgx-ui-builder .page-tab .as-text button').click()`);
        await until(`${store}.view === 'text' && ${store}.text === 'page'`, 'Edit as text: the page\'s text');
        await evaluate(`${store}.view = 'page'`);
        await tab('Appearance');
        await until(`!!document.querySelector('.dgx-ui-builder .files .font-first button') && !!document.querySelector('.dgx-ui-builder .files .new-page input')`,
                    'Appearance: the form to make one, a font asked first');
        await tab('Names');
        await until(`(document.querySelector('.dgx-ui-builder .names-none')?.textContent ?? '').includes('no names file')`, 'Names: what a names file is for');
        /* a names file begun from its tab, the lines shown before; taken back at the foot */
        await until(`(document.querySelector('.dgx-ui-builder .names-none .writes')?.textContent ?? '').includes('dgx_ui_tree(menu.json NAMES names.txt)')`,
                    'what Begin a names file writes, shown before');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .names-none button')].find((one) => one.textContent.trim() === 'Begin a names file').click()`);
        await until(`${store}.page.names === 'main/names.txt' && !!document.querySelector('.dgx-ui-builder .names') && ${store}.verdicts.page.code === 0`,
                    'the names file begun: the Names tab holds it, the page taken');
        check(fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8').includes('dgx_ui_tree(menu.json NAMES names.txt)') &&
              fs.existsSync(path.join(empty, 'main', 'names.txt')), 'its file and its call on the disk');
        await evaluate(`document.querySelector('.dgx-ui-builder footer .last-write button').click()`);
        await until(`!${store}.page?.names && !!document.querySelector('.dgx-ui-builder .names-none')`, 'taken back: no names file again');
        check(!fs.existsSync(path.join(empty, 'main', 'names.txt')) &&
              fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8') === 'idf_component_register(SRCS "main.c")\ndgx_ui_tree(menu.json)\n', 'the disk as before');
        await evaluate(`${store}.choose('main/menu.json')`);
        await until(`${store}.tab === 'names'`, 'a tab chosen holds over the page chosen again');
        await tab('Widget');
        /* the screen and the zoom in the panel's bar: the screen's fields open over the panel and move nothing */
        await send('Emulation.setDeviceMetricsOverride', { width: 1100, height: 900, deviceScaleFactor: 1, mobile: false });
        const heights = `[document.querySelector('.dgx-ui-builder header').getBoundingClientRect().height,
                          document.querySelector('.dgx-ui-builder .stage').getBoundingClientRect().top]`;
        const closed = await evaluate(heights);
        await evaluate(`document.querySelector('.dgx-ui-builder .toolbar .screen-button').click()`);
        await until(`document.querySelectorAll('.dgx-ui-builder .toolbar .screen-controls select').length === 2`, 'the screen\'s fields under its button');
        check(JSON.stringify(await evaluate(heights)) === JSON.stringify(closed), 'the header and the panel where they were: ' + JSON.stringify([closed, await evaluate(heights)]));
        await evaluate(`document.querySelector('.dgx-ui-builder .toolbar .screen-button').click()`);
        await until(`!document.querySelector('.dgx-ui-builder .toolbar .screen-controls')`, 'and folded again');
        await send('Emulation.setDeviceMetricsOverride', { width: 1400, height: 900, deviceScaleFactor: 1, mobile: false });
        check(await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .stage .empty-page button')].map((one) => one.textContent.trim()).join('|')`) ===
              'Add a label|Add a button|All kinds…', 'the empty page offers its first step');
        await evaluate(`${store}.setTab('names')`);
        await evaluate(`document.querySelector('.dgx-ui-builder .stage .empty-page button').click()`);
        await until(`!document.querySelector('.dgx-ui-builder .stage .empty-page') && ${store}.tab === 'properties' && ${store}.tree.length === 2`,
                    'Add a label on the panel: the line gone, the label added, its properties shown');
        /* a picture with no file chosen: a dashed place naming its kind and what it lacks, which selects it; none in Try */
        await evaluate(`${store}.addChild('picture')`);
        await until(`document.querySelectorAll('.dgx-ui-builder .stage .stand-in').length === 1`, 'a picture of no file: its stand-in');
        check(await evaluate(`document.querySelector('.dgx-ui-builder .stage .stand-in').textContent.trim()`) === 'Picture · no picture chosen yet',
              'the stand-in names its kind and what it lacks');
        await evaluate(`${store}.select([0])`);
        await evaluate(`document.querySelector('.dgx-ui-builder .stage .stand-in').click()`);
        await until(`${store}.selection.join() === '1'`, 'a click on the stand-in selects the picture');
        await evaluate(`${store}.setTrying(true)`);
        await until(`!document.querySelector('.dgx-ui-builder .stage .stand-in')`, 'in Try: the page as the board draws it, no stand-in');
        await evaluate(`(${store}.setTrying(false), ${store}.remove())`);
        await until(`${store}.tree.length === 2 && !document.querySelector('.dgx-ui-builder .stage .stand-in')`, 'the picture removed');
        await evaluate(`${store}.select([0])`);
        check(await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .widgets .node')].map((one) => one.textContent.trim()).join('|') === 'Box|Label "Text"'`),
              'the tree in words: the kinds, the text');
        check(await addText() === 'It goes: After Label', 'the palette says where: after the label selected: ' + await addText());
        /* the palette: thirteen kinds and the chart at once; a click adds one there and closes it; the tree's buttons above the tree */
        await evaluate(`document.querySelector('.dgx-ui-builder .add-button').click()`);
        await until(`document.querySelectorAll('.dgx-ui-builder .palette .kinds button').length === 14`, 'the palette: thirteen kinds and the chart');
        await evaluate(`document.querySelector('.dgx-ui-builder .palette .kinds button[data-kind="slider"]').click()`);
        await until(`${store}.tree.length === 3 && ${store}.tree[2].kind === 'slider' && !document.querySelector('.dgx-ui-builder .palette')`, 'a slider added after the label, the palette closed');
        check(await evaluate(`(() => { const tools = document.querySelector('.dgx-ui-builder .operations'), first = document.querySelector('.dgx-ui-builder .widgets .node');
                                        return tools.getBoundingClientRect().bottom <= first.getBoundingClientRect().top; })()`), 'the tree\'s buttons above the tree');
        await evaluate(`${store}.undo()`);
        await until(`${store}.tree.length === 2`, 'the slider undone');
        await evaluate(`${store}.select([0])`);
        /* a page refused: why in words with its line and column over the panel, the nearest kind offered and put right in one
           press; the kind's select says the word is no kind; a text that does not read: no kind offered, Undo takes it back */
        const good = await evaluate(`${store}.files[${store}.current].text`);
        await evaluate(`${store}.setText('page', ${JSON.stringify(good.replace('"kind": "label"', '"kind": "lable"'))})`);
        await until(`(document.querySelector('.dgx-ui-builder .refusal')?.textContent ?? '').includes('“lable” is not a kind of widget. The nearest kind is “label”.')`,
                    'a kind mistyped: why, in words');
        check(/Line \d+, column \d+:/.test(await evaluate(`document.querySelector('.dgx-ui-builder .refusal').textContent`)), 'where: a line and a column');
        check(await evaluate(`(document.querySelector('.dgx-ui-builder footer .wrong')?.textContent ?? '').trim()`) === 'This page can’t be drawn', 'the foot says it short');
        await evaluate(`${store}.select([0])`);
        await until(`document.querySelector('.dgx-ui-builder .field[data-key="kind"] select')?.options[0]?.textContent === 'lable — not a kind'`,
                    'the kind\'s select says the word is no kind, and stays usable');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .refusal button')].find((one) => one.textContent.trim() === 'Change it to label').click()`);
        await until(`${store}.verdicts.page.code === 0 && !document.querySelector('.dgx-ui-builder .refusal')`, 'put right in one press: the page drawn');
        await evaluate(`${store}.setText('page', '{')`);
        await until(`!!document.querySelector('.dgx-ui-builder .refusal') && !document.querySelector('.dgx-ui-builder .refusal .primary')`,
                    'a text that does not read: said, no kind offered');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .refusal button')].find((one) => one.textContent.trim() === 'Undo the last change').click()`);
        await until(`${store}.verdicts.page.code === 0 && !${store}.readError && !document.querySelector('.dgx-ui-builder .refusal')`, 'Undo the last change: the page back');
        await evaluate(`${store}.select([0])`);
        /* the properties in groups by what a person is doing, the code's folded saying what is set; every field labelled,
           the numbers of a pair by what they are */
        await evaluate(`${store}.setKey('id', 'title')`);
        await until(`(document.querySelector('.dgx-ui-builder .group.code summary')?.textContent ?? '').includes('name title')`, 'the code\'s group says the name set');
        check(await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .widget-tab .group-heading')].map((one) => one.textContent.trim()).join('|')`) ===
              'Content|Layout|Look', 'the groups in their order');
        check(await evaluate(`document.querySelector('.dgx-ui-builder .group.code summary').textContent.replace(/\\s+/g, ' ').trim()`) ===
              'For the program’s code · name title', 'the code\'s group folded, saying what is set');
        check(await evaluate(`!document.querySelector('.dgx-ui-builder .group.code').open`), 'folded');
        const unlabelled = await evaluate(`JSON.stringify([...document.querySelectorAll('.dgx-ui-builder .properties input, .dgx-ui-builder .properties select')]
            .filter((one) => !one.labels?.length && !one.getAttribute('aria-label') && !one.getAttribute('aria-labelledby')).map((one) => one.outerHTML.slice(0, 80)))`);
        check(unlabelled === '[]', 'every field of the pane labelled: ' + unlabelled);
        check(await evaluate(`document.querySelector('.dgx-ui-builder .field[data-key="want"] .one .axis').textContent.trim()`) === '↔ wide', 'the first number of Size: ↔ wide');
        await evaluate(`${store}.removeKey('id')`);
        const flagWords = await evaluate(`JSON.stringify([...document.querySelectorAll('.dgx-ui-builder .field[data-key="flags"] label[data-word]')].map((one) => one.dataset.word))`);
        check(flagWords === '["stretch","canvas","rest"]', 'a label in a column: the flags that work on it alone: ' + flagWords);
        const stretchWord = `document.querySelector('.dgx-ui-builder .field[data-key="flags"] label[data-word="stretch"]')?.textContent.trim()`;
        check(await evaluate(stretchWord) === 'to the full width', 'stretch in a column: to the full width');
        await evaluate(`(() => { const label = ${store}.selection; ${store}.select(label.slice(0, -1)); ${store}.toggleWord('flags', 'row'); ${store}.select(label); })()`);
        await until(`${stretchWord} === 'to the full height'`, 'stretch in a row: to the full height');
        await evaluate(`(() => { const label = ${store}.selection; ${store}.undo(); ${store}.select(label); })()`);
        await until(`${stretchWord} === 'to the full width'`, 'the column back');
        check(await evaluate(`(() => { const id = document.querySelector('.dgx-ui-builder .field[data-key="id"] .key');
                                        return id.textContent.trim() === 'Name for the program' && id.title.startsWith('id: '); })()`),
              'a property by its name, its key in the title');
        await until(`[...document.querySelectorAll('.dgx-ui-builder footer .note')].some((one) => one.textContent.startsWith('a text with no style: here in Terminus 12') &&
                                                                                         one.title.startsWith('style of a text that names none'))`,
                    'a note of the preview in words, its own in the title');
        await evaluate(`${store}.setKey('flags', ['drag'])`);
        await until(`document.querySelector('.dgx-ui-builder .field[data-key="flags"] label[data-word="drag"]')?.classList.contains('idle')`,
                    'a flag said that works not on a label: shown, struck out');
        await evaluate(`${store}.removeKey('flags')`);
        /* a font added by its form, the face of the computer DejaVuSans, made by the project's DGX and drawn at once; an
           appearance made for the page, its style of the font: the label drawn in it */
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .fonts button')].find((one) => one.textContent.trim() === 'Add a font').click()`);
        await until(`!!document.querySelector('.dgx-ui-builder .properties .font-form') && !document.querySelector('.dgx-ui-builder .properties .tabs') &&
                     !!document.querySelector('.dgx-ui-builder .widgets')`, 'Add a font: its form where the tabs were, the tree in view');
        await until(`${store}.faces?.length > 0 && document.querySelector('.dgx-ui-builder .font-form select[size]').value === 'DejaVuSans'`,
                    'the form of a font, the faces of the computer listed, DejaVuSans chosen', 20000);
        await until(`(document.querySelector('.dgx-ui-builder .caption.sampling')?.textContent ?? '').includes('16 px') && ${store}.sampling?.face.startsWith('DejaVu Sans')`,
                    'the panel draws the page in the face chosen, said under it', 30000);
        /* the unit before the number: a number typed and the unit chosen after it keeps the number */
        const sizeOf = `document.querySelector('.dgx-ui-builder .font-form .font-size')`;
        check(await evaluate(`${sizeOf}.firstElementChild.tagName === 'SELECT'`), 'the unit first, then the number');
        await evaluate(`(() => { const input = ${sizeOf}.querySelector('input'); input.value = '31.25', input.dispatchEvent(new Event('input')); })()`);
        await evaluate(`(() => { const unit = ${sizeOf}.querySelector('select'); unit.value = 'width', unit.dispatchEvent(new Event('change')); })()`);
        await until(`${sizeOf}.querySelector('input').value === '31.25' && document.querySelector('.dgx-ui-builder .font-form .size-said').textContent.includes('100 px')`,
                    '31.25 typed, then % of the width: 31.25 % kept, 100 px said');
        await evaluate(`(() => { const unit = ${sizeOf}.querySelector('select'); unit.value = 'px', unit.dispatchEvent(new Event('change')); })()`);
        await until(`${sizeOf}.querySelector('select').value === 'px'`, 'back to pixels');
        await evaluate(`(() => { const input = ${sizeOf}.querySelector('input'); input.value = '16', input.dispatchEvent(new Event('input')); })()`);
        await until(`document.querySelector('.dgx-ui-builder .font-form .writes').textContent.split('\\n').some((line) => line.startsWith('dgx_font_need(body SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS \${body_texts}'))`,
                    'its line said before');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .font-form button')].find((one) => one.textContent.trim() === 'Add the font').click()`);
        await until(`${store}.fontsNow.body?.state === 'made'`, 'the font made by the project\'s DGX, on the panel', 60000);
        await evaluate(`${store}.fontsNow.body = { state: 'making', said: '' }`);
        await until(`(document.querySelector('.dgx-ui-builder .stage .making')?.textContent ?? '').includes('the font body is being made')`, 'a font being made: said on the panel');
        await evaluate(`${store}.fontsNow.body = { state: 'made', said: '' }`);
        check(/dgx_ui_texts\(body_texts body\)\ndgx_font_need\(body SIZE 16px BITS 4 POSTSCRIPT DejaVuSans TEXTS \$\{body_texts\} LETTERS "0123456789"\)\ndgx_fonts_files\(\)\n$/
              .test(fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8')), 'its need and dgx_fonts_files() on the disk');
        /* the form filled as the agent fills it: the name typed in it before replaced, the form marked */
        await evaluate(`${store}.setTab('appearance')`);
        await evaluate(`(() => { const input = document.querySelector('.dgx-ui-builder .files .new-page input'); input.value = 'other', input.dispatchEvent(new Event('input')); })()`);
        const offered = await evaluate(`${store}.agentAnswer('propose_appearance', { name: 'look', why: 'colours for the page' })`);
        check(offered.shown && offered.writes[0] === 'main/look.json' && offered.style_font === 'body', 'an appearance proposed: its file and its style\'s font said');
        await until(`document.querySelector('.dgx-ui-builder .files .new-page.proposed input')?.value === 'look' &&
                     !!document.querySelector('.dgx-ui-builder .files .proposed-note')`, 'the form of an appearance filled and marked');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .files button')].find((one) => one.textContent.trim() === 'Make an appearance').click()`);
        await until(`${store}.page.appearance === 'main/look.json' && ${store}.verdicts.appearance?.code === 0 && ${store}.verdicts.page.code === 0`,
                    'the appearance made, the page drawn on it');
        check(fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8').startsWith('idf_component_register(SRCS "main.c")\n' +
              'dgx_ui_appearance(look.json)\ndgx_ui_tree(menu.json APPEARANCE look.json)\n') &&
              JSON.parse(fs.readFileSync(path.join(empty, 'main', 'look.json'), 'utf8')).styles.text.fonts[0] === 'body', 'the appearance and its lines on the disk');
        /* Remove of a font a style names: refused, the style named, nothing taken out */
        const listsNow = fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .fonts .font-need')].find((one) => one.querySelector('.font-name').textContent === 'body')
                        .querySelector('.remove-font').click()`);
        await until(`(document.querySelector('.dgx-ui-builder footer .said-last.wrong')?.textContent ?? '').includes('main/look.json: text')`,
                    'Remove of a font a style names: refused, the style named');
        check(fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8') === listsNow, 'nothing taken out');
        /* a style's font: a list of the project's fonts; Add a font… from it opens the form under Fonts, and the font added
           goes into the style */
        await evaluate(`(${store}.setTab('appearance'), ${store}.choosePick(['styles', 'text']))`);
        const fontSelect = `document.querySelector('.dgx-ui-builder .appearance .variant select')`;
        await until(`!!${fontSelect} && ${fontSelect}.value === 'body'`, 'the style\'s font: body, of a list');
        check(await evaluate(`[...${fontSelect}.options].map((one) => one.textContent.trim()).join('|')`) === 'body — DejaVuSans 16px|Add a font…',
              'the list: the project\'s fonts by face and size, and Add a font…');
        await evaluate(`(() => { const select = ${fontSelect}; select.value = '\\u0000font'; select.dispatchEvent(new Event('change')); })()`);
        await until(`!!document.querySelector('.dgx-ui-builder .font-form input') && ${store}.files['main/look.json'].text.includes('"fonts": ["body"]')`,
                    'Add a font… opens the form in place of the pane, the style keeps its font');
        check(await evaluate(`!!document.querySelector('.dgx-ui-builder .widgets') && !!document.querySelector('.dgx-ui-builder .stage')`), 'the tree and the panel stay in view');
        await evaluate(`(() => { const inputs = document.querySelectorAll('.dgx-ui-builder .font-form input');
                                 inputs[0].value = 'title', inputs[0].dispatchEvent(new Event('input'));
                                 const size = document.querySelector('.dgx-ui-builder .font-form input[type=number]'); size.value = '24', size.dispatchEvent(new Event('input')); })()`);
        await until(`(document.querySelector('.dgx-ui-builder .font-form .writes')?.textContent ?? '').includes('dgx_font_need(title SIZE 24px')`, 'the new font\'s line said');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .font-form button')].find((one) => one.textContent.trim() === 'Add the font').click()`);
        await until(`${store}.fontsNow.title?.state === 'made' && ${store}.files['main/look.json'].text.includes('"fonts": ["title"]') && ${fontSelect}.value === 'title'`,
                    'the font added and made goes into the style that asked', 60000);
        await evaluate(`${store}.setTab('properties')`);

        /* the size of a font there already: a percent of the screen typed, the pixels said; another screen gives another
           number, said under the font, and Recount writes it */
        await evaluate(`${store}.setScreen({ width: 320, height: 480, depth: 16, unit: 1 })`);
        const fontRow = `[...document.querySelectorAll('.dgx-ui-builder .font-need')].find((one) => one.querySelector('.font-name').textContent === 'title')`;
        const listedNow = () => fs.readFileSync(path.join(empty, 'main', 'CMakeLists.txt'), 'utf8');
        await evaluate(`${fontRow}.querySelector('.size-button').click()`);
        await until(`${fontRow}.querySelector('.sizing input')?.value === '24' && ${fontRow}.querySelector('.sizing select').value === 'px'`, 'its size open: 24 pixels');
        await evaluate(`(() => { const unit = ${fontRow}.querySelector('.sizing select'); unit.value = 'width', unit.dispatchEvent(new Event('change', { bubbles: true })); })()`);
        await until(`${fontRow}.querySelector('.sizing input').value === '7.5' && ${fontRow}.querySelector('.size-said').textContent.includes('24 px on this screen, 320x480')`,
                    'a percent of the width: the same size, 7.5%, its pixels said');
        await evaluate(`(() => { const input = ${fontRow}.querySelector('.sizing input'); input.value = '10', input.dispatchEvent(new Event('input', { bubbles: true })); })()`);
        await until(`${fontRow}.querySelector('.size-said').textContent.includes('32 px')`, '10% typed: 32 pixels');
        await evaluate(`[...${fontRow}.querySelectorAll('.sizing button')].find((one) => one.textContent.trim() === 'Apply').click()`);
        await until(`!${fontRow}.querySelector('.sizing') && ${fontRow}.textContent.includes('32px (10% of the width)') && ${store}.fontsNow.title?.state === 'made'`, 'applied', 60000);
        check(/dgx_font_need\(title SIZE 32px [^\n]*\)  # size: 10% of the width\n/.test(listedNow()), 'on the disk: ' + listedNow());
        await evaluate(`${store}.setScreen({ width: 800, height: 1280, depth: 16, unit: 1 })`);
        await until(`(${fontRow}.querySelector('.size-here')?.textContent ?? '').includes('80 px on this screen, 800x1280')`, 'another screen: the number it gives said under the font');
        check(/title SIZE 32px/.test(listedNow()), 'a screen looked at: nothing written');
        await evaluate(`${fontRow}.querySelector('.size-here button').click()`);
        await until(`!${fontRow}.querySelector('.size-here') && ${store}.fontsNow.title?.state === 'made'`, 'counted anew', 60000);
        check(/title SIZE 80px [^\n]*\)  # size: 10% of the width\n/.test(listedNow()), 'the number of that screen on the disk: ' + listedNow());
        await evaluate(`${store}.setScreen({ width: 320, height: 240, depth: 16, unit: 1 })`);

        /* points or percent: the switch chosen before a number is typed; one number of a pair, the other 0; a percent typed
           back to points by the switch */
        await evaluate(`(${store}.setTab('properties'), ${store}.select([0]))`);
        const row = (key) => `document.querySelector('.dgx-ui-builder .properties .field[data-key="${key}"]')`;
        await until(`!!(${row('at')})`, 'the label selected, its at shown');
        check(await evaluate(`${row('at')}.querySelector('.one .axis').textContent.trim() === '↔ across' && ${row('at')}.querySelector('input').value === ''`),
              'an empty number of a pair: named by what it is');
        await evaluate(`${row('at')}.querySelectorAll('.one')[1].querySelectorAll('.units button')[1].click()`);
        await evaluate(`(() => { const input = ${row('at')}.querySelectorAll('.one')[1].querySelector('input'); input.value = '50'; input.dispatchEvent(new Event('input')); })()`);
        await until(`JSON.stringify(${store}.selected && ${store}.fields.find((one) => one.key === 'at')?.value) === '[0,"50%"]'`,
                    '% chosen before, 50 typed: at [0, "50%"], the other 0');
        check(await evaluate(`${row('at')}.querySelectorAll('.one')[1].querySelector('input').value === '50' &&
                              ${row('at')}.querySelectorAll('.one')[1].querySelector('.units .here').textContent.trim() === '%'`), 'the number alone shown, % lit');
        await evaluate(`${row('at')}.querySelectorAll('.one')[1].querySelectorAll('.units button')[0].click()`);
        await until(`JSON.stringify(${store}.fields.find((one) => one.key === 'at')?.value) === '[0,50]'`, 'the switch back to points: at [0, 50]');
        check(await evaluate(`(${row('at')}.querySelector('.at-note')?.textContent ?? '').includes('only the first number is used')`),
              'in a column: said that at places it across alone');
        await evaluate(`(${store}.setKey('text', 'Привет'), ${store}.setKey('text_size', 8))`);
        await until(`(${row('text_size')}?.querySelector('.text-size-note')?.textContent ?? '').includes('takes 13 bytes') &&
                     !!${row('text_size')}.querySelector('.text-size-note .wrong')`, 'text_size: in bytes, the text now 13 of them, 8 marked too few');
        await until(`(${row('id')}?.querySelector('.id-note')?.textContent ?? '').includes('nothing writes it')`, 'a buffer and nothing to reach it: said under id');
        await evaluate(`(${store}.setKey('id', 'greeting'), ${store}.removeKey('text_size'))`);
        await until(`(${row('id')}?.querySelector('.id-note')?.textContent ?? '').includes('constant')`, 'an id and no buffer: said the text is constant');
        await evaluate(`${store}.setKey('text_size', 16)`);
        await until(`!${row('id')}?.querySelector('.id-note')`, 'both: nothing said');
        await evaluate(`(${store}.removeKey('text_size'), ${store}.setKey('tick_ms', 1000))`);
        await until(`(${row('tick_ms')}?.querySelector('.tick-note.wrong')?.textContent ?? '').includes('Nobody hears its tick')`, 'a tick and no handler: said');
        await evaluate(`${store}.setKey('on_event', 'clock_tick')`);
        await until(`(${row('tick_ms')}?.querySelector('.tick-note.wrong')?.textContent ?? '').includes('Its text is constant')`, 'a tick and a constant text: said');
        await evaluate(`${store}.setKey('text_size', 16)`);
        await until(`!${row('tick_ms')}?.querySelector('.tick-note.wrong')`, 'a tick, a handler, a buffer: nothing wrong');
        await evaluate(`(${store}.removeKey('on_event'), ${store}.setKey('ctx', 5))`);
        await until(`${row('ctx')}?.classList.contains('unused') && (${row('ctx')}.querySelector('.unused-note')?.textContent ?? '').includes('no on_event')`,
                    'a ctx with no on_event: struck out, said it does nothing');
        await evaluate(`${store}.setKey('on_event', 'clock_tick')`);
        await until(`!${row('ctx')}?.classList.contains('unused') && !${row('ctx')}.querySelector('.unused-note')`, 'a ctx with an on_event: in use');
        await evaluate(`${store}.addChild('button')`);
        await until(`${store}.selected && ${store}.fields.some((one) => one.key === 'look') && !!(${row('look')})`, 'a button added, its look shown');
        const looks = await evaluate(`JSON.stringify([...${row('look')}.querySelectorAll('select > option')].map((one) => one.textContent.trim()))`);
        check(looks.startsWith('["— by default: Button","Button","Button with a picture","none: not drawn"'),
              'a button\'s looks: its default, those of a button by name, none, the others apart: ' + looks);
        /* a value for the panel alone: a level bar of a value of the names, empty at 0; 42 typed under its value fills
           its left part and writes nothing into the page; emptied, 0 again */
        const buttonPath = await evaluate(`JSON.stringify(${store}.selection)`);
        await evaluate(`(${store}.select([]), ${store}.addChild('own'), ${store}.setKey('look', 'level'), ${store}.setKey('value', 'progress'),
                         ${store}.setKey('max', 100), ${store}.setPair('want', '100', '8'))`);
        await until(`!!${row('value')}?.querySelector('.shown-value input') && !!${store}.box`, 'a level bar of a value of the names: the field of its value on the panel');
        const barAt = await evaluate(`(() => { const box = ${store}.box; const y = Math.round(box.y + box.h / 2);
                                              return [[Math.round(box.x + box.w * 0.2), y], [Math.round(box.x + box.w * 0.8), y]]; })()`);
        const barPixels = async () => JSON.stringify([await pixelAt(...barAt[0]), await pixelAt(...barAt[1])]);
        const pageBefore = await evaluate(`${store}.files[${store}.current].text`);
        await sleep(200);
        const barEmpty = await barPixels();
        const typeShown = (text) => evaluate(`(() => { const input = ${row('value')}.querySelector('.shown-value input');
                                                      input.value = '${text}', input.dispatchEvent(new Event('input', { bubbles: true })); })()`);
        await typeShown('42');
        let filled = barEmpty;
        for (let k = 0; k < 40 && filled === barEmpty; ++k) await sleep(50), filled = await barPixels();
        const [left, right] = JSON.parse(filled);
        check(filled !== barEmpty && JSON.stringify(left) !== JSON.stringify(right) && JSON.stringify(right) === JSON.stringify(JSON.parse(barEmpty)[1]),
              '42 on the panel: the left part filled, the right as it was: ' + barEmpty + ' then ' + filled);
        check((await evaluate(`${store}.files[${store}.current].text`)) === pageBefore, 'the value for the panel written into no page');
        await evaluate(`${store}.setKey('max', 200)`); /* the page given again: the value given with it, 21 of 200 */
        let halved = filled;
        for (let k = 0; k < 40 && JSON.parse(halved)[0].join() !== left.join(); ++k) await sleep(50), halved = await barPixels();
        await sleep(200), halved = await barPixels();
        check(JSON.parse(halved)[0].join() === left.join() && halved === filled, 'the page given again keeps it: 21 of 200 still fills the left part: ' + halved);
        await evaluate(`${store}.setKey('max', 100)`);
        await typeShown('4.5');
        check(await evaluate(`${row('value')}.querySelector('.shown-value input').classList.contains('wrong') && ${store}.shownValues.progress === 42`),
              'a value that is no whole number: marked, the last kept');
        await typeShown('');
        let again = filled;
        for (let k = 0; k < 40 && again !== barEmpty; ++k) await sleep(50), again = await barPixels();
        check(again === barEmpty && !(await evaluate(`'progress' in ${store}.shownValues`)), 'emptied: 0 again, the bar empty');
        /* a mark on the ring: its field shown for a look that draws one alone; 50 of 100 on the panel, a dot at the ring's top;
           with a look that draws no ring struck out, said it does nothing */
        check(await evaluate(`!${row('mark')}`), 'a level bar: no field of a mark');
        await evaluate(`(${store}.setKey('look', 'ring'), ${store}.setPair('want', '40', '40'))`);
        await until(`!!${row('mark')} && ${store}.box?.h === 40`, 'a ring scale: a field of its mark');
        await evaluate(`${store}.setKey('mark', 'room')`);
        await until(`!!${row('mark')}?.querySelector('.shown-value input') && !${row('mark')}.classList.contains('unused') && ${store}.box?.h === 40`, 'a mark named: the field of its value on the panel');
        const dotAt = await evaluate(`(() => { const box = ${store}.box; return [Math.round(box.x + box.w / 2), Math.round(box.y + 1)]; })()`);
        await sleep(200);
        const undotted = JSON.stringify(await pixelAt(...dotAt));
        await evaluate(`(() => { const input = ${row('mark')}.querySelector('.shown-value input');
                                 input.value = '50', input.dispatchEvent(new Event('input', { bubbles: true })); })()`);
        let dotted = undotted;
        for (let k = 0; k < 40 && dotted === undotted; ++k) await sleep(50), dotted = JSON.stringify(await pixelAt(...dotAt));
        check(dotted !== undotted, 'the mark at 50 of 100: a dot at the top of the ring: ' + undotted + ' then ' + dotted);
        await evaluate(`${store}.setKey('look', 'level')`);
        await until(`${row('mark')}?.classList.contains('unused') && (${row('mark')}.querySelector('.unused-note')?.textContent ?? '').includes('only a ring scale')`,
                    'a mark and a look of no ring: struck out, said it does nothing');
        await evaluate(`(${store}.removeKey('mark'), ${store}.setPair('want', '100', '8'))`);
        await until(`!${row('mark')}`, 'the mark removed: its field gone');
        await evaluate(`${store}.select(${buttonPath})`);
        await evaluate(`${store}.addChild('own')`);
        await until(`${store}.fields.find((one) => one.key === 'look')?.value === null && ${row('look')}?.querySelector('select').value === '\\u0000null'`,
                    'a widget of the program\'s own added, its look null');
        await evaluate(`(() => {
            const select = ${row('look')}.querySelector('select');
            select.value = '\\u0000new', select.dispatchEvent(new Event('change', { bubbles: true }));
        })()`);
        await until(`!!${row('look')}?.querySelector('input')`, 'a new name in place of null: its input open');
        check(await evaluate(`${store}.fields.find((one) => one.key === 'look').value === null`), 'the look null until a name is typed');
        await evaluate(`(() => {
            const input = ${row('look')}.querySelector('input');
            input.value = 'sign', input.dispatchEvent(new Event('input', { bubbles: true }));
        })()`);
        await until(`${store}.fields.find((one) => one.key === 'look').value === 'sign' && ${row('look')}.querySelector('input').value === 'sign'`,
                    'the name typed is the look');
        /* a PNG imported where the picture is chosen: what the import lacks first, begun by its buttons; a PNG dropped and
           taken gives the picture to the widget, its stand-in gone */
        await evaluate(`(${store}.select([]), ${store}.addChild('picture', 'into'))`);
        const pictureRow = `document.querySelector('.dgx-ui-builder .properties .field[data-key="picture"]')`;
        await until(`(${pictureRow}?.querySelector('.drop')?.textContent ?? '').includes('Begin a names file')`, 'a picture, no names file: what the import lacks');
        check(await evaluate(`[...${pictureRow}.querySelectorAll('option')].at(-1).textContent.trim() === 'Import a PNG…'`), 'the last entry of the select: Import a PNG…');
        for (const word of ['Begin a file of pictures', 'Begin a names file'])
            await evaluate(`[...${pictureRow}.querySelectorAll('.drop button')].find((one) => one.textContent.trim() === '${word}').click()`), await sleep(300);
        await until(`!!${pictureRow}?.querySelector('.drop .import')`, 'both begun, the picture still selected: the place to drop a PNG');
        const standIns = await evaluate(`document.querySelectorAll('.dgx-ui-builder .stage .stand-in').length`);
        await evaluate(`(async () => {
            const canvas = document.createElement('canvas');
            canvas.width = canvas.height = 4;
            const paint = canvas.getContext('2d');
            paint.fillStyle = '#ff0000', paint.fillRect(0, 0, 4, 4), paint.fillStyle = '#0000ff', paint.fillRect(0, 0, 2, 2);
            const blob = await new Promise((done) => canvas.toBlob(done, 'image/png'));
            const carried = new DataTransfer();
            carried.items.add(new File([blob], 'mark.png', { type: 'image/png' }));
            ${pictureRow}.querySelector('.drop .import').dispatchEvent(new DragEvent('drop', { dataTransfer: carried, bubbles: true, cancelable: true }));
            return true;
        })()`);
        await until(`!!${store}.importing?.made`, 'the PNG dropped: made by the project\'s DGX', 30000);
        await evaluate(`[...${pictureRow}.querySelectorAll('.drop button')].find((one) => one.textContent.trim() === 'Take it').click()`);
        await until(`${store}.fields.find((one) => one.key === 'picture')?.value === 'mark' &&
                     document.querySelectorAll('.dgx-ui-builder .stage .stand-in').length === ${standIns} - 1`, 'taken: the widget\'s picture, one stand-in fewer');
        /* the texts typed above make the fonts again a moment later: the server stays till they are made */
        await sleep(2500);
        await until(`!${store}.fontsBusy && Object.values(${store}.fontsNow).every((one) => one.state !== 'making')`, 'the fonts of the texts typed made', 60000);
        server.kill('SIGKILL');
        server = null;

        /* the same project beside an agent: tools/dgx_ui_mcp.py over stdio, as a client of MCP speaks it */
        /* its main a component, so that the agent's forms of a page and a font may be filled for it */
        const mainLists = path.join(project, 'main', 'CMakeLists.txt');
        fs.writeFileSync(mainLists, 'idf_component_register(SRCS "main.c")\n' + fs.readFileSync(mainLists, 'utf8'));
        server = spawn('python3', [path.join(ROOT, 'tools', 'dgx_ui_mcp.py'), '--project', project, '--port', '0', '--examples', path.join(ROOT, 'test', 'host', 'examples')],
                       { stdio: ['pipe', 'pipe', 'inherit'] });
        let rows = '', ident = 0;
        const waiting = new Map();
        server.stdout.on('data', (data) => {
            rows += data;
            for (let end; (end = rows.indexOf('\n')) >= 0; rows = rows.slice(end + 1)) {
                const answer = JSON.parse(rows.slice(0, end));
                waiting.get(answer.id)?.(answer), waiting.delete(answer.id);
            }
        });
        const mcp = (method, params = {}) => new Promise((done) => {
            waiting.set(++ident, done);
            server.stdin.write(JSON.stringify({ jsonrpc: '2.0', id: ident, method, params }) + '\n');
        });
        const tool = async (name, args = {}) => {
            const answer = await mcp('tools/call', { name, arguments: args });
            return answer.result.content;
        };
        const valueOf = (content) => JSON.parse(content[0].text);
        await mcp('initialize', { protocolVersion: '2025-06-18', capabilities: {} });
        const agentLink = valueOf(await tool('page_link')).link;
        check(/^http:\/\/127\.0\.0\.1:\d+\/editor\/#project=[\w-]+&agent=1$/.test(agentLink), 'the agent gives the link: ' + agentLink);
        await send('Page.navigate', { url: agentLink });
        await until(`typeof dgxUiBuilderStore === 'function' && ${store}.agent && ${store}.current === 'main/home.json' && ${store}.drawn > 0`,
                    'the builder beside the agent, its dialog shown', 20000);
        await until(`!!document.querySelector('.dgx-ui-builder .agent textarea')`, 'the dialog on the page');
        let state = valueOf(await tool('page_state'));
        for (let k = 0; k < 20 && state.error; ++k) await sleep(300), (state = valueOf(await tool('page_state')));
        check(state.open === 'main/home.json' && state.verdicts.page.taken && state.pages.some((one) => one.path === 'main/home.json'),
              'page_state: the page open, taken: ' + JSON.stringify(state).slice(0, 200));
        const agentBefore = await evaluate(`${store}.files['main/home.json'].text`);
        const changed = agentBefore.replace('"text": "Hello"', '"text": "Hello from the agent"');
        const edited = valueOf(await tool('edit_file', { path: 'main/home.json', text: changed, why: 'the greeting longer' }));
        check(edited.verdicts.page.taken && (await evaluate(`${store}.files['main/home.json'].text`)) === changed, 'edit_file: in the builder, taken');
        const spoiled = valueOf(await tool('edit_file', { path: 'main/home.json', text: changed.replace('"kind": "slider"', '"kind": "slidr"'), why: 'a try' }));
        check(spoiled.verdicts.page.code === 'DGX_UI_LOAD_KIND' && Array.isArray(spoiled.verdicts.widget), 'a refusal said by the loader\'s code and its widget: ' +
              JSON.stringify(spoiled.verdicts.page));
        await evaluate('document.activeElement && document.activeElement.blur()');
        await Promise.all(key('z', 'KeyZ', 90, 2));
        await until(`${store}.files['main/home.json'].text === ${JSON.stringify(changed)} && ${store}.verdicts.page.code === 0`, 'Ctrl+Z undoes the agent\'s edit');
        check(valueOf(await tool('read_file', { path: 'main/home.json' })).text === changed, 'read_file: the text as the builder holds it');
        check(valueOf(await tool('read_file', { path: 'main/secrets.h' })).error, 'read_file of no file of the builder: said');
        const picture = await tool('page_image');
        const bytes = Buffer.from(picture[0].data, 'base64');
        check(picture[0].type === 'image' && bytes.readUInt32BE(16) === 320 && bytes.readUInt32BE(20) === 240, 'page_image: a PNG of the screen\'s size');
        await tool('say', { text: 'The greeting is longer now.' });
        await until(`[...document.querySelectorAll('.dgx-ui-builder .agent .messages p.agent')].some((one) => one.textContent.includes('The greeting is longer now.'))`,
                    'say shown in the dialog');
        await evaluate(`(() => { const area = document.querySelector('.dgx-ui-builder .agent textarea'); area.focus(); })()`);
        await send('Input.insertText', { text: 'Thank you' });
        await Promise.all(key('Enter', 'Enter', 13));
        const heard = valueOf(await tool('wait_for_person', { seconds: 10 }));
        check(heard.messages.includes('Thank you'), 'the person\'s message to wait_for_person: ' + JSON.stringify(heard));
        check(!fs.readFileSync(path.join(project, 'main', 'home.json'), 'utf8').includes('from the agent'), 'nothing saved by the agent');
        check(await evaluate(`${store}.agentWhys.includes('the greeting longer')`), 'the why of an edit kept for the foot of a hosted builder');
        /* the forms the agent fills: a page's, pressed by the person and made; a font's of no face refused with the faces
           near it, then one filled, its unit before its number; an appearance's of the new page; nothing written by the agent */
        const listsBefore = fs.readFileSync(path.join(project, 'main', 'CMakeLists.txt'), 'utf8');
        const pageOffer = valueOf(await tool('propose_page', { name: 'second', why: 'a page for the settings' }));
        check(pageOffer.shown && pageOffer.writes[0] === 'main/second.json', 'propose_page: what its button writes: ' + JSON.stringify(pageOffer));
        await until(`document.querySelector('.dgx-ui-builder .new-page.proposed input')?.value === 'second' &&
                     !!document.querySelector('.dgx-ui-builder .new-page.proposed .proposed-note')`, 'the form of a page filled and marked');
        check(fs.readFileSync(path.join(project, 'main', 'CMakeLists.txt'), 'utf8') === listsBefore && !fs.existsSync(path.join(project, 'main', 'second.json')),
              'nothing written before the person presses');
        check(valueOf(await tool('propose_page', { name: 'dgx_page', why: 'a try' })).error, 'a name of dgx_ refused');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .new-page.proposed button')].find((one) => one.textContent.trim() === 'Make the page').click()`);
        await until(`${store}.current === 'main/second.json' && !${store}.proposal`, 'pressed: the page made and open, the offer gone');
        const noFace = valueOf(await tool('propose_font', { name: 'big', postscript: 'DejaVuSans-Nothing', size: 10, unit: 'width', why: 'a try' }));
        check(noFace.error && noFace.faces_near.includes('DejaVuSans'), 'a face not of this computer: refused, the faces near it given: ' + JSON.stringify(noFace).slice(0, 200));
        const fontOffer = valueOf(await tool('propose_font', { name: 'big', postscript: 'DejaVuSans', size: 10, unit: 'width', why: 'the time large' }));
        check(fontOffer.shown && fontOffer.pixels === 32 && /dgx_font_need\(big SIZE 32px/.test(fontOffer.writes[0]), 'propose_font: its line said: ' + JSON.stringify(fontOffer));
        await until(`(() => { const form = document.querySelector('.dgx-ui-builder .font-form.proposed');
                              return form && form.querySelector('input').value === 'big' && form.querySelector('select[size]').value === 'DejaVuSans' &&
                                     form.querySelector('.font-size select').value === 'width' && form.querySelector('.font-size input').value === '10'; })()`,
                    'the form of a font filled: its name, its face, 10 % of the width');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .font-form button')].find((one) => one.textContent.trim() === 'Cancel').click()`);
        await until(`!document.querySelector('.dgx-ui-builder .font-form') && !${store}.proposal`, 'cancelled: the form and the offer gone');
        const lookOffer = valueOf(await tool('propose_appearance', { name: 'second_look', why: 'colours for the page' }));
        check(/no appearance/.test(lookOffer.error ?? ''), 'propose_appearance for a page that has one: refused: ' + JSON.stringify(lookOffer));
        /* the pool to the agent: its examples listed; one proposed stands on the panel with its sheet and why, for the person to
           start from; a key not of the pool answered with the keys there are */
        const pool = valueOf(await tool('examples'));
        check(pool.examples?.map((one) => one.key).join() === 'tiny,second', 'the examples listed: ' + JSON.stringify(pool).slice(0, 200));
        const exampleOffer = valueOf(await tool('propose_example', { key: 'tiny', why: 'a clock, as you asked' }));
        check(exampleOffer.shown && exampleOffer.writes.includes('main/tiny.json'), 'propose_example: what starting writes: ' + JSON.stringify(exampleOffer));
        await until(`${store}.example?.key === 'tiny' && (document.querySelector('.dgx-ui-builder .sheet.proposed')?.textContent ?? '').includes('a clock, as you asked')`,
                    'the example on the panel, its sheet marked with why');
        const noExample = valueOf(await tool('propose_example', { key: 'nothing', why: 'a try' }));
        check(noExample.error && noExample.keys?.join() === 'tiny,second', 'an unknown key: the keys there are: ' + JSON.stringify(noExample));
        await evaluate(`${store}.leaveExample()`);
        /* the fonts an edit makes again, at once or two seconds after the page is given: the server stays till they are made */
        await sleep(2500);
        await until(`!${store}.fontsBusy && Object.values(${store}.fontsNow).every((one) => one.state !== 'making')`, 'the fonts of the agent\'s edits made', 60000);
        server.stdin.end();
        server.kill('SIGKILL');
        server = null;

        /* a start from an example in a project of ESP-IDF's empty program: its page open, the foot with Undo, the tab Page;
           taken back, the gallery again. The agent's page polled its server, gone now: that refusal is expected */
        const errorsBeforeFresh = errors.length;
        const started = path.join(folder, 'started');
        fs.mkdirSync(path.join(started, 'main'), { recursive: true });
        fs.writeFileSync(path.join(started, 'CMakeLists.txt'), 'project(started)\n');
        fs.writeFileSync(path.join(started, 'main', 'CMakeLists.txt'), 'idf_component_register(SRCS "main.c")\n');
        fs.copyFileSync(path.join(ROOT, 'tools', 'pristine', 'idf_sample_main.c'), path.join(started, 'main', 'main.c'));
        server = spawn('python3', [path.join(ROOT, 'tools', 'dgx_ui_serve.py'), '--project', started, '--port', '0', '--examples', path.join(ROOT, 'test', 'host', 'examples')],
                       { stdio: ['ignore', 'pipe', 'inherit'] });
        const startedLink = await new Promise((done, fail) => {
            let out = '';
            server.stdout.on('data', (data) => {
                out += data;
                const found = out.match(/^(http:\/\/127\.0\.0\.1:\d+\/editor\/#project=[\w-]+)$/m);
                if (found) done(found[1]);
            });
            setTimeout(() => fail(new Error('no link from the server in 20 s: ' + out)), 20000);
        });
        await send('Page.navigate', { url: startedLink });
        await until(`typeof dgxUiBuilderStore === 'function' && ${store}.ready && ${store}.project?.name === 'started' && !!document.querySelector('.dgx-ui-builder .gallery .card button.card-name')`,
                    'the gallery of a fresh project', 20000);
        /* the name is a button once the project's screen is known, as the example reaches it: clicked then */
        await evaluate(`document.querySelector('.dgx-ui-builder .gallery .card button.card-name').click()`);
        await until(`${store}.example?.key === 'tiny' && !!document.querySelector('.dgx-ui-builder .sheet')`, 'tiny looked at');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .sheet button')].find((one) => one.textContent.trim() === 'Start from this example').click()`);
        await until(`${store}.current === 'main/tiny.json' && ${store}.tree.length === 4 && ${store}.tab === 'page' &&
                     !!document.querySelector('.dgx-ui-builder footer .last-write button')`, 'started: the page open, Undo at the foot, the tab Page');
        check(fs.readFileSync(path.join(started, 'main', 'main.c'), 'utf8').includes('tiny_add') && fs.existsSync(path.join(started, 'main', 'tiny.c')), 'its files on the disk');
        /* the Page tab: the program's files, both the builder's; the page's source changed by the person and a function more
           named: it is the person's, and the stub to add stands under it, with the work by hand said at the foot */
        await until(`[...document.querySelectorAll('.dgx-ui-builder .page-tab .code-file')].map((one) => one.querySelector('code').textContent + ' ' +
                     one.querySelector('.whose').textContent).join('|') === 'main/main.c The builder’s|main/tiny.c The builder’s|main/display.c The builder’s'`,
                    'the program\'s files, the builder\'s, display.c among them in a project of no boards');
        const tinyText = fs.readFileSync(path.join(started, 'main', 'tiny.c'));
        fs.writeFileSync(path.join(started, 'main', 'tiny.c'), Buffer.concat([tinyText, Buffer.from('/* mine */\n')]));
        await evaluate(`(${store}.select([2]), ${store}.setKey('on_event', 'air_tick'), ${store}.setTab('page'), ${store}.loadCode())`);
        await until(`(document.querySelector('.dgx-ui-builder .page-tab')?.textContent ?? '').includes('main/tiny.c Yours') &&
                     (document.querySelector('.dgx-ui-builder .page-tab .lacks')?.textContent ?? '').includes('void air_tick(') &&
                     !!document.querySelector('.dgx-ui-builder footer .hand-work')`, 'the person\'s source: the stub to add, the work by hand at the foot');
        fs.writeFileSync(path.join(started, 'main', 'tiny.c'), tinyText);
        await evaluate(`${store}.undo()`);
        await until(`${store}.verdicts.page.code === 0 && !${store}.dirty.length`, 'the function undone');
        await evaluate(`document.querySelector('.dgx-ui-builder footer .last-write button').click()`);
        await until(`!${store}.project.pages.length && !!document.querySelector('.dgx-ui-builder .gallery')`, 'taken back: the gallery again');
        check(!fs.existsSync(path.join(started, 'main', 'tiny.c')) && fs.readFileSync(path.join(started, 'main', 'CMakeLists.txt'), 'utf8') === 'idf_component_register(SRCS "main.c")\n',
              'the disk as before');
        /* an empty page that names a function: Make main/home.c writes its own source of the stub, and its line */
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .gallery .new-page button')].find((one) => one.textContent.trim() === 'Make the page').click()`);
        await until(`${store}.current === 'main/home.json'`, 'an empty page made');
        await evaluate(`(${store}.select([]), ${store}.addChild('button'), ${store}.setKey('on_event', 'go'), ${store}.setTab('page'))`);
        await until(`[...document.querySelectorAll('.dgx-ui-builder .page-tab button')].some((one) => one.textContent.trim() === 'Make main/home.c')`, 'Make main/home.c offered');
        await evaluate(`[...document.querySelectorAll('.dgx-ui-builder .page-tab button')].find((one) => one.textContent.trim() === 'Make main/home.c').click()`);
        await until(`[...document.querySelectorAll('.dgx-ui-builder .page-tab .code-file code')].some((one) => one.textContent === 'main/home.c')`, 'its row');
        check(fs.readFileSync(path.join(started, 'main', 'home.c'), 'utf8').includes('void go(dgx_ui_t *ui') &&
              fs.readFileSync(path.join(started, 'main', 'CMakeLists.txt'), 'utf8').includes('dgx_ui_program(home.c)'), 'its file and its line on the disk');
        server.kill('SIGKILL');
        server = null;
        errors.splice(errorsBeforeFresh, errors.length, ...errors.slice(errorsBeforeFresh).filter((line) => !/\/agent\/updates/.test(line)));
        fs.rmSync(folder, { recursive: true, force: true });
        check(!errors.length, 'no error in the console: ' + errors.join(' | '));
    } catch (error) {
        check(false, String(error && error.stack ? error.stack : error));
    } finally {
        server?.kill('SIGKILL');
        protocol?.close();
        browser.kill('SIGKILL');
        await new Promise((done) => (browser.exitCode !== null || browser.signalCode !== null ? done() : browser.once('exit', done)));
        /* Chrome's helpers may still write the profile after it is gone: removed when they let it be, else left to the
           system's temporary folder, which is no failure of the page */
        try {
            fs.rmSync(profile, { recursive: true, force: true, maxRetries: 50, retryDelay: 100 });
        } catch {
            console.log(`test_page.js: Chrome's profile ${profile} left, still written`);
        }
    }
    if (failures) {
        console.error(`test_page.js: ${failures} of ${checks} checks failed`);
        process.exit(1);
    }
    console.log(`test_page.js: ${checks} checks of the page in ${path.basename(binary)}; a colour's pass ${passMs ? passMs[0].toFixed(2) : '?'} ms, ` +
                `at most ${passMs ? passMs[1].toFixed(2) : '?'}; the screenshot in ${screenshot}`);
})();
