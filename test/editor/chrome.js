/*
 * Chrome for the builder's page, shared by test_page.js, shots.js and guide_shots.js: the browser found on the machine,
 * its start on a profile of its own, and the DevTools protocol over Node's own WebSocket, with no other package.
 *
 * Chrome is CHROME, else google-chrome, google-chrome-stable, chromium or chromium-browser on the PATH.
 */
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFileSync, spawn } = require('child_process');

const found = (name) => {
    try {
        return execFileSync('which', [name], { encoding: 'utf8' }).trim() || null;
    } catch {
        return null;
    }
};

function chrome() {
    for (const name of [process.env.CHROME, 'google-chrome', 'google-chrome-stable', 'chromium', 'chromium-browser'].filter(Boolean)) {
        const binary = found(name);
        if (binary) return binary;
    }
    return null;
}

/* Chrome started with these flags on a new profile, <directory>/<name>XXXXXX: { browser, profile }; the profile is the
 * caller's to remove. Chrome makes a socket in TMPDIR, <TMPDIR>/org.chromium.Chromium.XXXXXX/SingletonSocket, and aborts
 * when the path of it is longer than a socket's may be, 107 bytes on Linux and 103 on macOS. So TMPDIR is the profile,
 * removed with it, and the profile is made in /tmp when the directory's own path is too long. A crash of this Chrome is
 * the test's to tell: with a limit of one byte Linux writes no core dump and the desktop reports no crash. */
const SOCKET = '/org.chromium.Chromium.XXXXXX/SingletonSocket', SOCKET_PATH_MOST = 103;
function start(binary, directory, name, flags) {
    const long = Buffer.byteLength(path.join(path.resolve(directory), name + 'XXXXXX') + SOCKET) > SOCKET_PATH_MOST;
    const profile = fs.mkdtempSync(path.join(long ? '/tmp' : path.resolve(directory), name));
    const command = [binary, `--user-data-dir=${profile}`, ...flags];
    const prlimit = os.platform() === 'linux' && found('prlimit');
    if (prlimit) command.unshift(prlimit, '--core=1:1');
    return { browser: spawn(command[0], command.slice(1), { stdio: 'ignore', env: { ...process.env, TMPDIR: profile } }), profile };
}

/* the protocol: a command and its answer by id; events to whoever waits for them */
function devtools(url) {
    const socket = new WebSocket(url);
    let next = 0;
    const waiting = new Map(), listeners = [];
    socket.onmessage = (message) => {
        const said = JSON.parse(message.data);
        if (said.id !== undefined && waiting.has(said.id)) {
            const { done, fail } = waiting.get(said.id);
            waiting.delete(said.id);
            said.error ? fail(new Error(`${said.error.message} ${said.error.data ?? ''}`)) : done(said.result);
        } else {
            for (const listener of listeners) listener(said);
        }
    };
    const opened = new Promise((done, fail) => ((socket.onopen = done), (socket.onerror = () => fail(new Error('no connection to Chrome')))));
    return {
        opened,
        listen: (listener) => listeners.push(listener),
        send(method, params = {}, sessionId = undefined) {
            const id = ++next;
            socket.send(JSON.stringify({ id, method, params, ...(sessionId ? { sessionId } : {}) }));
            return new Promise((done, fail) => {
                waiting.set(id, { done, fail });
                setTimeout(() => waiting.has(id) && (waiting.delete(id), fail(new Error(`${method}: no answer in 20 s`))), 20000);
            });
        },
        close: () => socket.close(),
    };
}

module.exports = { chrome, start, devtools };
