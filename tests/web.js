// Run the actual inline script with a small DOM and simulated Pico responses.
const fs = require("node:fs"), vm = require("node:vm"), assert = require("node:assert/strict");
const script = fs.readFileSync("firmware/index.html","utf8").match(/<script>([\s\S]+?)<\/script>/)[1];
const elements = {}, cards = [], requests = [];
function element(){
    const children = {};
    return {classList:{toggle(){},remove(){}}, append(a){cards.push(a)},
        querySelector(key){ return children[key] ??= {} }};
}
const state = {wifi:179,pending:0,left:0,result:0,pair:90,zone:10,labels:0,
    pads:[[2,2,8,128,128,128,128,0],[2,4,0,100,128,128,130,255],[1],[0]]};
const env = {document:{getElementById(id){return elements[id] ??= element()},createElement:element},
    AbortController, setTimeout(){}, clearTimeout(){}, async fetch(path,opts){
        requests.push({path,opts});
        if(path==="/close")Object.assign(state,{pending:3,result:1,left:20});
        if(path==="/save/1/32")Object.assign(state,{pending:1,layoutRequest:1,zoneRequest:32,result:1,left:20});
        return {ok:true,json:async()=>state};
    }};
vm.createContext(env);
vm.runInContext(script,env);
setImmediate(async()=>{
    assert.equal(cards.length,4);
    assert.equal(elements.time.textContent,"2:59");
    assert.equal(cards[0].querySelector("strong").textContent,"B");
    assert.equal(cards[1].querySelector("strong").textContent,"A + ↑");
    assert.match(cards[1].querySelector("small").textContent,/100%/);
    assert.equal(cards[2].querySelector("strong").textContent,"Remembered");
    assert.equal(cards[3].querySelector("strong").textContent,"Available");
    await elements.pair.onclick();
    assert.equal(state.pair,90);
    assert.equal(elements.approval.hidden,false);
    assert.match(elements.action.textContent,/Close pairing/);
    assert.equal(elements.save.disabled,true);
    Object.assign(state,{pending:0, pair:0, result:2});
    await env.request();
    assert.match(elements.notice.textContent,/Confirmed/);
    assert.equal(elements.pair.textContent,"Pair 90 s");
    elements.layout.value="1";elements.zone.value="32";elements.zone.oninput();
    await env.request();
    assert.equal(elements.zone.value,"32");
    await elements.save.onclick();
    assert.equal(requests.at(-1).path,"/save/1/32");
    assert.equal(requests.at(-1).opts.method,"POST");
    assert.equal(requests.at(-1).opts.headers["X-Pico"],"1");
    assert.match(elements.action.textContent,/Xbox letters.*32/);
    assert.match(elements.instructions.textContent,/BOOTSEL/);
    assert.equal(state.zone,10);
    assert.equal(elements.pair.disabled,true);
    Object.assign(state,{pending:0,result:3});
    await env.request();
    assert.match(elements.notice.textContent,/expired/);
    assert.equal(elements.zone.value,"10");
    assert.equal(elements.approval.hidden,true);
    assert.equal(elements.pair.disabled,false);
    env.fetch=async()=>{throw Error()};
    await env.request();
    assert.equal(elements.save.disabled,true);
    assert.equal(cards[1].querySelector("strong").textContent,"Offline");
    assert.equal(elements.approval.hidden,true);
    console.log("PASS phone view, independent buttons, settings, pairing and offline handling");
});
