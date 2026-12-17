import assert from 'node:assert/strict';
import {readFile} from 'node:fs/promises';
import {performance} from 'node:perf_hooks';
import {arch, cpus} from 'node:os';
import {resolve} from 'node:path';
import {pathToFileURL} from 'node:url';

assert(process.argv[2], 'Usage: node tests/benchmark-wasm.mjs /path/to/emulator/dist/engine');
const dir = resolve(process.argv[2]);
const {default: create} = await import(pathToFileURL(resolve(dir, 'moss.js')));
const wasmBinary = await readFile(resolve(dir, 'moss.wasm'));
console.log({node: process.version, arch: arch(), cpu: cpus()[0]?.model, frames: 128,
    sampleRate: 48000, scope: 'sequential host Wasm, not CM0 timing'});
for (const n of [1, 4, 5, 6]) {
    const engines = [];
    for (let i = 0; i < n; ++i) {
        const engine = await create({wasmBinary});
        engine._web_init();
        assert.equal(engine._web_rate(), 48000);
        assert.equal(engine._web_builtin(i * 27), 1);
        engines.push(engine);
    }
    let checksum = 0;
    const times = [];
    for (let block = 0; block < 2000; ++block) {
        if (block % 80 === 0) {
            for (const e of engines) for (let i = 0; i < 16; ++i) e._web_play(0, 40 + 2*i, 0);
            for (const e of engines) for (let i = 0; i < 16; ++i) e._web_play(1, 40 + 2*i, 127);
        }
        const t = performance.now();
        for (const e of engines) {
            const offset = e._web_audio()/4;
            checksum += e.HEAPF32[offset] + e.HEAPF32[offset+255];
        }
        if (block >= 400) times.push((performance.now() - t)*1000);
    }
    times.sort((a,b) => a-b);
    assert(Number.isFinite(checksum) && checksum !== 0);
    console.log({parts: n, blocks: times.length, median_us: Math.round(times[800]),
        p99_us: Math.round(times[1583]), max_us: Math.round(times.at(-1)), checksum});
}
