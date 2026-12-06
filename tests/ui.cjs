/* Headless, isolated browser test. The only server involved is the PC simulator. */
const fs=require('fs');const path=require('path');const root=path.resolve(__dirname,'..');const base=process.env.SK_PREVIEW_URL||'http://127.0.0.1:18099';
(async()=>{
 fs.mkdirSync(path.join(root,'evidence'),{recursive:true});
 const tabs=await(await fetch('http://127.0.0.1:18098/json/list')).json();const tab=tabs.find(t=>t.type==='page');
 if(!tab)throw Error('Missing isolated test tab');
 const ws=new WebSocket(tab.webSocketDebuggerUrl);await new Promise(r=>ws.addEventListener('open',r,{once:true}));
 let id=0;const wait=new Map();const errors=[];
 ws.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const p=wait.get(m.id);if(p){wait.delete(m.id);m.error?p.reject(Error(JSON.stringify(m.error))):p.resolve(m.result);}}if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text);});
 const cmd=(method,params={})=>new Promise((resolve,reject)=>{const n=++id;wait.set(n,{resolve,reject});ws.send(JSON.stringify({id:n,method,params}));});
 const ev=async expression=>{const r=await cmd('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});if(r.exceptionDetails)throw Error(JSON.stringify(r.exceptionDetails));return r.result.value;};
 const sleep=ms=>new Promise(r=>setTimeout(r,ms));const assert=(v,m)=>{if(!v)throw Error(m);};
 await cmd('Runtime.enable');await cmd('Page.enable');await cmd('Emulation.setDeviceMetricsOverride',{width:1280,height:720,deviceScaleFactor:1,mobile:false});await cmd('Page.navigate',{url:base+'/'});await sleep(900);
 const info=await ev(`({title:document.title,active:document.getElementById('status').textContent,buttons:[...document.querySelectorAll('.choice')].map(b=>b.textContent),images:[...document.images].every(i=>i.complete&&i.naturalWidth>0),overflow:document.documentElement.scrollWidth>innerWidth})`);
 assert(info.title==='ShadowKraken Switcher'&&info.buttons.length===1&&info.buttons[0].includes('Kraken Mount')&&info.images&&!info.overflow,'Initial selector incorrect: '+JSON.stringify(info));
 const screenshot=await cmd('Page.captureScreenshot',{format:'png'});fs.writeFileSync(path.join(root,'evidence','selector.png'),Buffer.from(screenshot.data,'base64'));
 await ev(`document.getElementById('more').click()`);await sleep(400);
 assert(await ev(`document.getElementById('delay').textContent==='4 secondes'&&!document.body.classList.contains('closed')`),'Changing delay closed selector');
 await ev(`document.getElementById('less').click()`);await sleep(400);
 await ev(`document.querySelector('.choice').click()`);await sleep(400);
 assert(await ev(`document.body.classList.contains('closed')`),'Selector not closed after accepted choice');
 for(let i=0;i<80;i++){const state=await(await fetch(base+'/api/state')).json();if(state.phase===5&&state.active==='kraken')break;if(state.phase===6)throw Error(state.error);await sleep(100);}
 const state=await(await fetch(base+'/api/state')).json();assert(state.active==='kraken'&&state.phase===5,'UI switch did not finish');
 assert(state.notifications.length>=4,'Missing notifications');
 await cmd('Page.reload',{ignoreCache:true});await sleep(650);
 assert(await ev(`document.querySelectorAll('.choice').length===1&&document.querySelector('.choice').textContent.includes('ShadowMount Plus')&&!document.body.classList.contains('closed')`),'Reopening has wrong action');
 assert(!errors.length,'Browser errors: '+errors.join(','));
 const report={initial:info,delayChangedWithoutClosing:true,acceptedChoiceClosed:true,notifications:state.notifications,reopeningCorrect:true,browserErrors:errors};fs.writeFileSync(path.join(root,'evidence','ui-tests.json'),JSON.stringify(report,null,2));
 console.log(JSON.stringify(report));ws.close();
})().catch(e=>{console.error(e);process.exit(1);});
