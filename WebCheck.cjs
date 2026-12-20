const fs=require('node:fs'),assert=require('node:assert/strict'),vm=require('node:vm');
const script=fs.readFileSync(process.argv[2],'utf8').split('<script>')[1].split('</script>')[0];
new vm.Script(script);
const rate=48000, tone=Float32Array.from({length:rate},(_,i)=>.5*Math.sin(2*Math.PI*447*i/rate));
let Worklet;
const env={Uint8Array,Float64Array,Float32Array,Int32Array,WebAssembly,atob,Blob,setTimeout,sampleRate:rate,AudioWorkletProcessor:class{port={postMessage(){}}},registerProcessor:(_,f)=>Worklet=f,info:{},document:{querySelector:()=>({getContext:()=>({})})}};
const run=s=>vm.runInNewContext(s,env);
run(script.slice(0,script.indexOf('try{let a=')));
run(script.slice(script.indexOf('const processor='),script.indexOf('play.onclick')));run(run('processor'));
const mod=run('mod'),p=run('p');
const w=new Worklet({processorOptions:{mod,p}});
let stream=new Float32Array(rate);
for(let i=0;i<rate;i+=128){const y=stream.subarray(i,i+128);w.process([[tone.subarray(i,i+128)]],[[y]])}
assert(Math.abs(w.p[23]*128-69.273)<.05);
assert(Math.abs(w.p[24]*6-3+.273)<.05);
// Exercise the actual shared drawing operations for a shifted live note.
p[23]=w.p[23];p[24]=w.p[24];p[26]=13/24;
const labels=()=>run(`(()=>{let result={},count=e.draw(-1,-1);
 for(let i=0;i<count*16;i+=16)if(words[i]===3 && words[i+1]===450)
 result[words[i+2]]=String.fromCharCode(...raw.slice(i*4+24,i*4+64)).split(String.fromCharCode(0))[0];
 return result})()`);
assert.equal(labels()[207],'A4');assert.equal(labels()[235],'A#4');
p.set(run('initial'));assert.equal(labels()[211],'--');
run('e.draw(103,216)');assert.equal(run('e.hit()'),5);
run('e.flip(11)');assert.equal(p[1],1);assert.equal(p[11],0);
if(process.argv[3]){
run('p.set(initial);p[1]=1/6;p[23]=62.2/128;p[24]=.5-.2/6');
const ops=run('Array.from(words.slice(0,e.draw(-1,-1)*16))');fs.writeFileSync(process.argv[3],JSON.stringify(ops));}
run('p.set(initial)');
run(script.slice(script.indexOf('async function wav'),script.indexOf('save.onclick')));
(async()=>{
const blob=await run('wav')({numberOfChannels:1,sampleRate:rate,length:rate,getChannelData:()=>tone});
const bytes=await blob.arrayBuffer();
assert.equal(bytes.byteLength,rate*2+44);
const pcm=new Int16Array(bytes,44);
for(let i=0;i<rate-720;i++)assert.equal(pcm[i],Math.round(stream[i+720]*32768)||0);
console.log('Worklet and latency-compensated WAV agree. Pitch, UI and custom notes passed.');
})();
