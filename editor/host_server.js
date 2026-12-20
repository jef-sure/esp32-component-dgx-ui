// The files of the builder through tools/dgx_ui_serve.py, for a browser that gives a page no folder to open: the host the
// store reads and writes a project by, as host_browser.js's, its calls carrying the token of the link. A file or folder
// not there comes as 204, no content; a path the server refuses to read or list is one the project does not have: null
// too. A write it refuses says why.
'use strict';

// the calls of the server this page makes, by their number: the server serves a page of its own number alone
// (tools/dgx_ui_serve.py SERVER_API), as it reads it here
const DGX_UI_SERVER_API = 3;

// prefix: the server's paths under it, a page that mounts the builder (tools/dgx_ui_serve.py mounted()); '' this server's
async function dgxUiServerHost(token, prefix = '') {
    // bytes as base64, a piece at a time so that no call takes more arguments than an engine allows
    const base64Of = (bytes) => {
        let text = '';
        for (let at = 0; at < bytes.length; at += 0x8000) text += String.fromCharCode.apply(null, bytes.subarray(at, at + 0x8000));
        return btoa(text);
    };
    const call = (path, init = {}) => fetch(prefix + path, { ...init, cache: 'no-store', headers: { ...init.headers, Authorization: `Bearer ${token}` } });
    const at = (kind, path) => `/project/${kind}?path=${encodeURIComponent(path.split('/').filter((part) => part !== '').join('/'))}`;
    const refused = async (response) => {
        const said = await response.json().catch(() => null);
        return new Error(said?.error ?? `${response.status} ${response.statusText}`);
    };
    // the token or the address refused: no file of the project can be had, which the builder says
    const unknown = async (response) => {
        if (response.status === 400) return null;
        throw await refused(response);
    };
    const project = await call('/project');
    if (!project.ok) throw await refused(project);
    const about = await project.json();
    return {
        name: about.name,
        makesFonts: about.fonts !== false, // a project with no copy of DGX to make fonts by: none asked for, the build makes them
        inPlace: true,
        // the agent beside the builder, by the same token and prefix: its server's /agent/* (tools/dgx_ui_mcp.py)
        agent: (store) => dgxUiAgent(store, token, prefix),
        async list(directory) {
            const response = await call(at('list', directory));
            return response.status === 204 ? null : response.ok ? response.json() : unknown(response);
        },
        async read(path) {
            const response = await call(at('file', path));
            return response.status === 204 ? null : response.ok ? new Uint8Array(await response.arrayBuffer()) : unknown(response);
        },
        async write(path, text) {
            const response = await call(at('file', path), { method: 'POST', body: text, headers: { 'Content-Type': 'text/plain; charset=utf-8' } });
            if (!response.ok) throw await refused(response);
            return true;
        },
        // a new page, {folder, name, names, appearance, text}: its file and its line in its component's CMakeLists, the
        // one write of a CMakeLists the server makes; {path, from, call}, or refused in its words
        async addPage(asked) {
            const response = await call('/project/page', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // the faces of the computer by fontconfig: [{postscript, family, style}]
        async faces() {
            const response = await call('/project/faces');
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // the icons of the font dgx-ui brings: {names: [[name, code]], font: the bytes of the font}, for the builder's
        // choice of an icon, which shows them in that font
        async icons() {
            const names = await call('/project/icons');
            if (!names.ok) throw await refused(names);
            const font = await call('/project/icons.ttf');
            if (!font.ok) throw await refused(font);
            return { names: await names.json(), font: await font.arrayBuffer() };
        },
        // fonts made at once by DGX's maker of the project, [{name, size, bits, postscript, letters}]: {files:
        // {dgx_font_<name>: base64}, said, made}; the server's pool gives again what it made of the same
        async makeFonts(fonts) {
            const response = await call('/project/fonts', { method: 'POST', body: JSON.stringify({ fonts }), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // a font's need at the end of its component's CMakeLists, {folder, name, size, percent, bits, postscript, pages, letters}:
        // {from, call, files}
        async addFont(asked) {
            const response = await call('/project/font', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // the size of a font's need in its CMakeLists, {lists, name, size, percent: {of, value} or null}
        async sizeFont(asked) {
            const response = await call('/project/font-size', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // an appearance for a page, {folder, page, name, text}: its file, its call before the page's, APPEARANCE in the
        // page's call; {path, from, page_from, call}
        async addAppearance(asked) {
            const response = await call('/project/appearance', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // a file of pictures' needs begun, {folder}: <folder>/images.txt and its call; {path, from, call}
        async addImages(asked) {
            const response = await call('/project/images', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // a font taken out of its component's CMakeLists, {lists, name}: its need and its texts' line; {from}
        async removeFont(asked) {
            const response = await call('/project/font-remove', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // a names file for a page, {folder, page, name, text}: its file, NAMES in the page's call; {path, from, call}
        async addNames(asked) {
            const response = await call('/project/names', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // the pool of examples to start a page from: [{key, name, say, code, needs, least, order, pages}]
        async examples() {
            const response = await call('/examples');
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // what starting from an example writes: {files: {rel: text}, binary: {rel: base64}, lines, main}
        async exampleFiles(key) {
            const response = await call(`/examples/one?key=${encodeURIComponent(key)}`);
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // an example started in the project, {key, folder, screen: {width, height}}: {written, left, lines, main, paste, undo};
        // refused in its words, or, for files of the person's in the way, with them: an Error of .paths
        async startExample(asked) {
            const response = await call('/project/example', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (response.ok) return response.json();
            const said = await response.json().catch(() => null);
            throw Object.assign(new Error(said?.error ?? `${response.status} ${response.statusText}`), { paths: said?.paths ?? [] });
        },
        // the program's files: {main: {path, state}, sources: [{path, whose}]}
        async code() {
            const response = await call('/project/code');
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // the names of a page that stand in no .c of its folder
        async codeLacks(folder, names) {
            const response = await call('/project/code/lacks', { method: 'POST', body: JSON.stringify({ folder, names }), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return (await response.json()).lacks;
        },
        // text appended to a source the builder wrote and nobody changed; refused "yours" for one of the person's
        async codeAdd(path, text) {
            const response = await call('/project/code/add', { method: 'POST', body: JSON.stringify({ path, text }), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // what a script of a program in Tcl lacks, added before the line that loads its page; refused for a script changed
        // since it was read, whose hash is not the one given; {undo}
        async scriptAdd(path, hash, text) {
            const response = await call('/project/script/add', { method: 'POST', body: JSON.stringify({ path, hash, text }), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // the appearance dgx-ui brings made the program's own: <folder>/look.json, and LOOK look.json in its line; {path, call, undo}
        async ownLook(folder) {
            const response = await call('/project/look', { method: 'POST', body: JSON.stringify({ folder }), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // the program's part of a page, {folder, page, text}: <folder>/<page>.c and its line; {path, call, undo}
        async addProgram(asked) {
            const response = await call('/project/program', { method: 'POST', body: JSON.stringify(asked), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return response.json();
        },
        // a write of a form taken back by the id its answer gave: the paths restored, or refused in its words (a file
        // changed since, a write the server no longer holds)
        async undo(id) {
            const response = await call('/project/undo', { method: 'POST', body: JSON.stringify({ id }), headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            return (await response.json()).restored;
        },
        // a picture's PNG, its bytes as they are, beside the file of pictures' needs
        async writeBinary(path, bytes) {
            const response = await call(at('binary', path), { method: 'POST', body: bytes, headers: { 'Content-Type': 'image/png' } });
            if (!response.ok) throw await refused(response);
            return true;
        },
        // a file of DGX made of PNG files by the writer of the project's own DGX: its bytes; refused in its words
        async image(pngs, options) {
            const body = JSON.stringify({ ...options, pngs: pngs.map(base64Of) });
            const response = await call('/project/image', { method: 'POST', body, headers: { 'Content-Type': 'application/json' } });
            if (!response.ok) throw await refused(response);
            const said = await response.json();
            return Uint8Array.from(atob(said.dgxi), (c) => c.charCodeAt(0));
        },
    };
}

// the token of the link the server printed: #project=<token>; null on a page opened otherwise
function dgxUiServedToken(hash) {
    return new URLSearchParams(hash.replace(/^#/, '')).get('project');
}

if (typeof module !== 'undefined') module.exports = { dgxUiServerHost, dgxUiServedToken, DGX_UI_SERVER_API };
