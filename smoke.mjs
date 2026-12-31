import {readFileSync} from "node:fs";
import assert from "node:assert/strict";
const bytes = readFileSync("Genesis.html","utf8").match(/atob\('([^']+)'\)/)[1];
const {instance} = await WebAssembly.instantiate(Buffer.from(bytes,"base64"));
const {memory,gen_step} = instance.exports;
const ptr = memory.grow(2)*65536;
const state = new Float32Array(memory.buffer,ptr,592+3600*5);
state[592]=1; state[597]=1279;
gen_step(ptr,602,0,0,0);
assert(state[592]>1 && state[597]<1279,"repulsion across seam");
let seed=123;
function random(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
for(let i=0;i<16;i++)state[i]=random()*2-1;
for(let i=592;i<state.length;i+=5){state[i]=random()*1280;state[i+1]=random()*720}
for(let t=0;t<120;t++){
    gen_step(ptr,state.length,640,360,t<60?1:-1);
    for(let i=592;i<state.length;i+=5){
        assert(state[i]>=0 && state[i]<1280 && state[i+1]>=0 && state[i+1]<720);
        assert(Math.hypot(state[i+2],state[i+3])<=6.001);
    }
}
console.log("Passed: seam, attraction/repulsion, 120 frames with 3600 particles");

// Repeatedly pull a dense cluster across four cell boundaries and then release it.
state.fill(0);
for(let i=592;i<state.length;i+=5){
    state[i]=639+random()*2;
    state[i+1]=359+random()*2;
}
for(let t=0;t<60;t++){
    gen_step(ptr,state.length,640,360,t<30?1:0);
    for(let i=592;i<state.length;i+=5){
        assert(Number.isFinite(state[i]+state[i+1]));
        assert(Math.hypot(state[i+2],state[i+3])<=6.001);
    }
}
assert(Math.abs(state[592]-640)+Math.abs(state[593]-360)>2);
console.log("Passed: dense cluster under mouse and after release");
