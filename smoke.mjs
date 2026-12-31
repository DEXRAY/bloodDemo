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

// Verify the two embedded modules, all five shell types and the auto finale.
const modules=[...readFileSync("Genesis.html","utf8").matchAll(/atob\('([^']+)'\)/g)];
const display=(await WebAssembly.instantiate(Buffer.from(modules[1][1],"base64"))).instance.exports;
const start=memory.grow(5)*65536;
const sky=new Float32Array(memory.buffer,start,65552);
const scene=new Float32Array(display.memory.buffer,display.buffer(),sky.length);
function show(command){
    instance.exports.gen_show(start,sky.length,620,245,command);
    assert(sky[2]>=0 && sky[2]<8192);
}
function count(kind){
    let n=0;
    for(let i=16;i<sky.length;i+=8)if(sky[i+4]>0 && sky[i+6]===kind)n++;
    return n;
}
for(let style=1;style<=5;style++){
    sky.fill(0);
    sky[0]=1;
    show(style);
    assert.equal(count(style+9),1);
    for(let i=0;i<60;i++)show(7);
    assert.equal(count(style+9),0);
    assert(count([0,1,2,1,3,6][style])>10);
    if(style===5){
        const before=sky.slice();
        show(7);
        const arms=[0,0,0];
        for(let i=16;i<sky.length;i+=8){
            if(sky[i+6]!==6)continue;
            const hue=sky[i+7];
            const turn=before[i+2]*sky[i+3]-before[i+3]*sky[i+2];
            assert(hue===0?turn>0:turn<0, "spiral rotation");
            arms[hue]++;
        }
        assert.deepEqual(arms,[124,0,124]);
    }
    if(style===4){
        for(let i=0;i<35;i++)show(7);
        assert(count(4)>100);
    }
}
sky.fill(0);
for(let i=0;i<1810;i++){
    show(0);
    if(i===1505)assert(count(5)>400);
    if(i%100===0 || i===1505){
        assert(sky.every(Number.isFinite));
        scene.set(sky);
        const addr=display.draw();
        const img=new Uint32Array(display.memory.buffer,addr,1280*720);
        assert(img.some(p=>(p&255)>200));
    }
}
assert.equal(sky[3],0);
show(6);
assert.equal(sky[3],2);
console.log("Passed: five effects, cascades, 2027, manual and automatic finales, renderer");
