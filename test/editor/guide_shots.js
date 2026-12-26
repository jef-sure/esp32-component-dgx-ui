/*
 * node guide_shots.js <dgx-ui> <boards> <DGX> <work directory> <out directory> <en|ru>: the pictures of the beginner's
 * guide, docs/{en,ru}/beginners-guide.md, taken on the page of jef-sure/boards with the builder of this tree, as a person
 * of the guide sees them. The project is that of its step 1, boards' hello named my_ui_project, with copies of the
 * components in managed_components/ as the component manager lays them (CHECKSUMS.json written, so that the server makes
 * fonts and pictures): dgx-ui of this tree with its pool of examples as the package has it (Weather held out), boards and
 * the DGX given, a managed copy of the registry's. boards' server runs it (tools/boards_mcp.py --serve), a headless Chrome
 * opens its link (chrome.js), the browser's theme dark, the language the one given. Six pictures, beginners-*.png for
 * ru and beginners-en-*.png for en:
 *
 *     gallery    the gallery a project of no page opens, whole, every example drawn in its fonts and pictures at the
 *                display of the guide, 320 x 480 standing
 *     example    the sheet of the example Clock
 *     new-page   the empty page home, the form of a font the agent proposed beside it
 *     font       the form of the font timer, its sample drawn
 *     page       the page of the time, the label selected, the group of the program's code open
 *     sign       the page with a button of an icon over the time, the button selected
 *
 * The fonts are made by the DGX given with the computer's FreeType and DejaVu fonts; another machine's faces may draw
 * the letters otherwise. The work directory is removed first. GUIDE_ONLY_POOL=1 takes the first two alone.
 */
'use strict';
const fs = require('fs'), path = require('path'), crypto = require('crypto');
const { spawn } = require('child_process');
const [ui, boards, dgx, work, out, language] = process.argv.slice(2);
const { chrome, start, devtools } = require(path.join(ui, 'test/editor/chrome.js'));
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
// what a copy of a component leaves out: what git keeps, builds, the copies of a build's components
const SKIP = /(^|\/)(\.git|build|build[-_][^/]*|__pycache__|CHECKSUMS\.json|node_modules|dist|managed_components)$/;
// the examples of the tree held out of the package, as test/examples/test_pages.js says
const HELD_OUT = ['weather'];

/* a folder copied, and its CHECKSUMS.json written as the component manager writes one */
function copyWithSums(from, to, skip) {
    fs.cpSync(from, to, { recursive: true, filter: (one) => !skip.test(one.slice(from.length)) });
    const files = [];
    const walk = (at) => {
        for (const entry of fs.readdirSync(at, { withFileTypes: true })) {
            const full = path.join(at, entry.name);
            if (entry.isDirectory()) walk(full);
            else files.push({ path: path.relative(to, full).split(path.sep).join('/'), size: fs.statSync(full).size,
                              hash: crypto.createHash('sha256').update(fs.readFileSync(full)).digest('hex') });
        }
    };
    walk(to);
    fs.writeFileSync(path.join(to, 'CHECKSUMS.json'), JSON.stringify({ version: '1.0', algorithm: 'sha256', files }));
}

(async () => {
    if (!['en', 'ru'].includes(language)) throw new Error('usage: node guide_shots.js <dgx-ui> <boards> <DGX> <work> <out> <en|ru>');
    const project = path.join(work, 'my_ui_project');
    fs.rmSync(work, { recursive: true, force: true });
    fs.mkdirSync(path.join(project, 'main'), { recursive: true });
    fs.mkdirSync(out, { recursive: true });
    fs.writeFileSync(path.join(project, 'CMakeLists.txt'), 'cmake_minimum_required(VERSION 3.16)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(my_ui_project)\n');
    // the project of the guide's step 1: boards' hello, its main as it is made
    for (const name of ['CMakeLists.txt', 'main.c']) fs.copyFileSync(path.join(boards, 'examples', 'hello', 'main', name), path.join(project, 'main', name));
    const uiCopy = path.join(project, 'managed_components', 'jef-sure__dgx-ui');
    fs.mkdirSync(uiCopy, { recursive: true });
    for (const part of ['editor', 'tools', 'examples', 'icons', 'idf_component.yml', 'project_include.cmake'])
        fs.cpSync(path.join(ui, part), path.join(uiCopy, part), { recursive: true, filter: (one) => !SKIP.test(one) });
    // the pool as the package has it: the folders of an example.json, those held out left out
    for (const entry of fs.readdirSync(path.join(uiCopy, 'examples'))) {
        const folder = path.join(uiCopy, 'examples', entry);
        if (fs.statSync(folder).isDirectory() && (HELD_OUT.includes(entry) || !fs.existsSync(path.join(folder, 'example.json')))) fs.rmSync(folder, { recursive: true });
    }
    copyWithSums(uiCopy, uiCopy + '.tmp', /CHECKSUMS\.json$/), fs.rmSync(uiCopy, { recursive: true }), fs.renameSync(uiCopy + '.tmp', uiCopy);
    copyWithSums(dgx, path.join(project, 'managed_components', 'jef-sure__dgx'), SKIP);
    copyWithSums(boards, path.join(project, 'managed_components', 'jef-sure__boards'), new RegExp(SKIP.source.replace('managed_components', 'managed_components|test')));

    const server = spawn('python3', [path.join(boards, 'tools', 'boards_mcp.py'), '--serve', '--project', project, '--port', '0'],
                         { stdio: ['ignore', 'pipe', 'pipe'], env: { ...process.env, XDG_CACHE_HOME: path.join(work, 'cache'), XDG_CONFIG_HOME: path.join(work, 'config') } });
    let said = '';
    server.stderr.on('data', (data) => (said += data));
    const link = await new Promise((done, fail) => {
        let text = '';
        server.stdout.on('data', (data) => {
            text += data;
            const found = text.match(/(http:\/\/127\.0\.0\.1:\d+\/\S*)/);
            if (found) done(found[1]);
        });
        setTimeout(() => fail(new Error('no link: ' + text + said)), 20000);
    });
    const { browser, profile } = start(chrome(), work, 'chrome-', ['--headless=new', '--remote-debugging-port=0', '--no-first-run', '--disable-gpu',
                                                                   '--window-size=1280,900', '--hide-scrollbars', '--force-device-scale-factor=1', 'about:blank']);
    try {
        let port = null;
        for (let k = 0; k < 600 && !port; ++k) {
            await sleep(100);
            try { port = fs.readFileSync(path.join(profile, 'DevToolsActivePort'), 'utf8').split('\n'); } catch { /* not yet */ }
        }
        const protocol = devtools(`ws://127.0.0.1:${port[0]}${port[1]}`);
        await protocol.opened;
        const { targetId } = await protocol.send('Target.createTarget', { url: 'about:blank' });
        const { sessionId } = await protocol.send('Target.attachToTarget', { targetId, flatten: true });
        const send = (method, params) => protocol.send(method, params, sessionId);
        protocol.listen((one) => {
            if (one.sessionId === sessionId && one.method === 'Page.javascriptDialogOpening') send('Page.handleJavaScriptDialog', { accept: true }).catch(() => {});
            if (one.sessionId === sessionId && one.method === 'Runtime.exceptionThrown') console.error('page:', one.params.exceptionDetails.exception?.description);
        });
        await send('Runtime.enable'), await send('Page.enable');
        await send('Emulation.setDeviceMetricsOverride', { width: 1280, height: 900, deviceScaleFactor: 1, mobile: false });
        await send('Emulation.setEmulatedMedia', { features: [{ name: 'prefers-color-scheme', value: 'dark' }] });
        const evaluate = async (expression) => {
            const answer = await send('Runtime.evaluate', { expression, awaitPromise: true, returnByValue: true });
            if (answer.exceptionDetails) throw new Error(expression.slice(0, 80) + ': ' + (answer.exceptionDetails.exception?.description ?? answer.exceptionDetails.text));
            return answer.result.value;
        };
        const until = async (expression, what, ms = 30000) => {
            for (const end = Date.now() + ms; Date.now() < end; await sleep(100)) {
                try { if (await evaluate(expression)) return; } catch { /* not yet */ }
            }
            throw new Error('not in time: ' + what);
        };
        const shot = async (name, clip) => {
            await sleep(400);
            const taken = await send('Page.captureScreenshot', { format: 'png', clip: { ...clip, scale: 1 } });
            fs.writeFileSync(path.join(out, language === 'ru' ? `beginners-${name}.png` : `beginners-en-${name}.png`), Buffer.from(taken.data, 'base64'));
        };
        await send('Page.navigate', { url: link });
        await sleep(1500);
        await evaluate(`localStorage.setItem('boards.language', '${language}'), true`);
        await send('Page.reload', {});
        await sleep(1500);
        await until(`[...document.querySelectorAll('button')].some((one) => ['pages', 'страницы'].includes(one.textContent.trim()))`, 'the tab pages');
        await evaluate(`[...document.querySelectorAll('button')].find((one) => ['pages', 'страницы'].includes(one.textContent.trim())).click()`);
        const store = "dgxUiBuilderStore(document.querySelector('#dgx-ui-builder').__vue_app__.config.globalProperties.$pinia)";
        await until(`typeof dgxUiBuilderStore === 'function' && ${store}.ready && ${store}.project?.name === 'my_ui_project'`, 'the builder: ' + said.slice(-500));

        // the gallery a project of no page opens at once, at the display of the guide, every example in its fonts and its
        // pictures, down to the card of an empty page; the sheet of Clock
        await until(`!!document.querySelector('.dgx-ui-builder .gallery') && (${store}.examples?.length ?? 0) >= 6`, 'the gallery');
        await evaluate(`(${store}.setScreen({ width: 320, height: 480, depth: 16, unit: 1 }), true)`);
        await until(`${store}.examples.every((one) => ${store}.raw.thumbs?.[one.key]?.height === 480 && ${store}.raw.exampleFonts?.[one.key]) && !!${store}.raw.examplePictures?.menu`,
                    'the gallery drawn in its fonts and pictures', 240000);
        const view = (height) => send('Emulation.setDeviceMetricsOverride', { width: 1280, height, deviceScaleFactor: 1, mobile: false });
        await view(3000);
        await sleep(1500);
        const whole = Math.ceil(await evaluate(`Math.max(...[...document.querySelectorAll('.dgx-ui-builder .gallery *')].map((one) => one.getBoundingClientRect().bottom))`)) + 12;
        await view(whole);
        await shot('gallery', { x: 0, y: 0, width: 1280, height: whole });
        await view(900);
        await evaluate(`(${store}.setZoom(1), ${store}.lookAt('clock'))`);
        await until(`${store}.example?.key === 'clock' && !!document.querySelector('.dgx-ui-builder .sheet')`, 'the sheet of Clock');
        await sleep(1500);
        await shot('example', { x: 0, y: 0, width: 1280, height: 760 });
        if (process.env.GUIDE_ONLY_POOL) return;
        await evaluate(`(${store}.setZoom(2), true)`);

        // the page of the time, as part 1 makes it: the font the agent proposes, the form, the font made, the appearance
        await evaluate(`(${store}.leaveExample(), ${store}.closeGallery(), true)`);
        await evaluate(`${store}.newPage('home', 'main')`);
        await until(`${store}.current === 'main/home.json' && ${store}.drawn > 0`, 'the page');
        await evaluate(`(${store}.setScreen({ width: 320, height: 480, depth: 16, unit: 1 }), true)`);
        const words = language === 'ru' ? 'крупные цифры времени' : 'the time in large digits';
        await evaluate(`${store}.agentAnswer('propose_font', { name: 'timer', postscript: 'DejaVuSansCondensed-Bold', size: 31.25, unit: 'width', why: '${words}' })`);
        await until(`!!${store}.sampling && !!document.querySelector('.dgx-ui-builder .font-form.proposed')`, 'the sample of the font proposed', 90000);
        await shot('new-page', { x: 0, y: 0, width: 1280, height: 620 });
        await evaluate(`(${store}.closeFontForm(), ${store}.openFontForm({ name: 'timer', postscript: 'DejaVuSansCondensed-Bold', size: { value: 31.25, unit: 'width' }, bits: 4, letters: '0123456789', filter: 'Condensed' }))`);
        await until(`!!${store}.sampling && !document.querySelector('.dgx-ui-builder .font-form.proposed')`, 'the sample of the font', 90000);
        await shot('font', { x: 380, y: 0, width: 900, height: 890 });
        await evaluate(`${store}.addFont(${store}.fontFormFont())`);
        await until(`${store}.fontsNow.timer?.state === 'made' && !${store}.fontForm`, 'the font made', 90000);
        await evaluate(`${store}.addAppearance('main_time')`);
        await until(`${store}.page.appearance === 'main/main_time.json'`, 'the appearance');
        await evaluate(`(() => { const store = ${store}, look = JSON.parse(store.files['main/main_time.json'].text);
                                 look.styles.text = { ...look.styles.text, align: 'center', flags: ['middle'] };
                                 store.setText('appearance', JSON.stringify(look, null, 2) + '\\n'); return true; })()`);
        const rest = '{"kind": "box", "flags": ["column", "rest"]}';
        const page = (first) => `{"dgx-ui": 1, "name": "home", "tree": {"kind": "box", "flags": ["column"], "children": [{"kind": "box", "flags": ["column"], "want": [0, "66.67%"], "children": [${first}, {"kind": "label", "id": "time", "style": "text", "text": "12:34", "text_size": 10, "take": "timer"}, ${rest}]}, ${rest}]}}`;
        await evaluate(`(${store}.setTab('properties'), ${store}.setText('page', ${JSON.stringify(page(rest))}), true)`);
        await until(`${store}.verdicts.page.code === 0`, 'the page taken');
        await evaluate(`${store}.save(true, true)`);
        await until(`!${store}.dirtyPaths.length`, 'saved');
        await evaluate(`(${store}.select([0, 1]), ${store}.setTab('properties'), true)`);
        await evaluate(`(${store}.makeFontsNow(), true)`);
        await sleep(1000);
        await until(`${store}.fontsNow.timer?.state === 'made' && !${store}.fontsBusy`, 'the fonts made again', 90000);
        await evaluate(`document.querySelector('.dgx-ui-builder .group.code').open = true`);
        await shot('page', { x: 0, y: 0, width: 1280, height: 780 });
        // the sign of step 11: the font of the icons with those the program writes, a style in it, a button of an icon over the
        // time, the whole page on the panel
        const codes = new Map(fs.readFileSync(path.join(ui, 'icons', 'material_symbols.codepoints'), 'utf8').trim().split('\n').map((line) => line.split(' ')));
        const icon = (name) => String.fromCodePoint(parseInt(codes.get(name), 16));
        const letters = ['settings', 'wifi_1_bar', 'wifi_2_bar', 'wifi'].map(icon).join('');
        await evaluate(`(${store}.openFontForm(${JSON.stringify({ name: 'icons', postscript: 'dgx-ui.icons', size: { value: 12.5, unit: 'width' }, bits: 4, letters })}), true)`);
        await evaluate(`${store}.addFont(${store}.fontFormFont())`);
        await until(`${store}.fontsNow.icons?.state === 'made' && !${store}.fontForm`, 'the font of the icons made', 90000);
        await evaluate(`(() => { const store = ${store}, look = JSON.parse(store.files['main/main_time.json'].text);
                                 look.styles.icon = { fonts: ['icons'], align: 'center', flags: ['middle'] };
                                 store.setText('appearance', JSON.stringify(look, null, 2) + '\\n'); return true; })()`);
        const button = { kind: 'button', id: 'wifi', look: 'text', style: 'icon', text: icon('settings'), text_size: 8, at: [4, 4], want: [48, 48], on_event: 'wifi_event', tick_ms: 300 };
        const sign = JSON.stringify({ kind: 'box', flags: ['rest'], children: [button] });
        await evaluate(`(${store}.setText('page', ${JSON.stringify(page(sign))}), ${store}.setZoom(1), true)`);
        await until(`${store}.verdicts.page.code === 0`, 'the page of the sign taken');
        await evaluate(`${store}.save(true, true)`);
        await until(`!${store}.dirtyPaths.length`, 'the sign saved');
        await evaluate(`(${store}.select([0, 0, 0]), ${store}.setTab('properties'), ${store}.makeFontsNow(), true)`);
        await sleep(1000);
        await until(`${store}.selection.join() === '0,0,0' && ${store}.fontsNow.icons?.state === 'made' && !${store}.fontsBusy`, 'the sign selected', 90000);
        await shot('sign', { x: 0, y: 0, width: 1280, height: 700 });
        protocol.close();
    } finally {
        browser.kill(), server.kill();
        await sleep(500);
        fs.rmSync(profile, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 }); /* Chrome's helpers may still write it */
    }
})().catch((error) => (console.error(error), process.exit(1)));
