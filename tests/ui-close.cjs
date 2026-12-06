/* Real selector DOM, mocked XMLHttpRequest only. No console address or action. */
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
(async()=>{
 const root=path.resolve(__dirname,'..');
 fs.mkdirSync(path.join(root,'evidence'),{recursive:true});
 const tabs=await(await fetch('http://127.0.0.1:18098/json/list')).json();const tab=tabs.find(t=>t.type==='page');assert(tab);
 const ws=new WebSocket(tab.webSocketDebuggerUrl);await new Promise(r=>ws.addEventListener('open',r,{once:true}));
 let id=0;const waiting=new Map(),errors=[];ws.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const p=waiting.get(m.id);waiting.delete(m.id);if(p)m.error?p.reject(Error(JSON.stringify(m.error))):p.resolve(m.result);}if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text);});
 const cmd=(method,params={})=>new Promise((resolve,reject)=>{const n=++id;waiting.set(n,{resolve,reject});ws.send(JSON.stringify({id:n,method,params}));});
 const ev=async expression=>{const r=await cmd('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});if(r.exceptionDetails)throw Error(JSON.stringify(r.exceptionDetails));return r.result.value;};
 const sleep=ms=>new Promise(r=>setTimeout(r,ms));
 const mock=`window.calls=[];window.rejectClose=false;window.__state={version:'0.1.6',language:'fr',simulation:true,known:true,active:'shadow',busy:false,blocked:true,can_close_game:true,game_busy:true,game_name:'Little Nightmares III',delay:3};window.XMLHttpRequest=function(){this.open=(m,p)=>{this.method=m;this.path=p};this.setRequestHeader=()=>{};this.send=body=>{let data=body?JSON.parse(body):null;calls.push({path:this.path,data});let response=__state;this.status=200;if(this.path==='/api/close-plan')response={token:'0123456789abcdef0123456789abcdef',game_name:'Little Nightmares III',title_id:'PPSA05143'};if(this.path==='/api/close-and-switch'){this.status=rejectClose?409:202;response=rejectClose?{error:'Confirmation expirée'}:{}}this.responseText=JSON.stringify(response);setTimeout(()=>this.onload(),0)}};`;
 const html=fs.readFileSync(path.join(root,'web/index.html'),'utf8').replace(' manifest="shadowkraken.appcache"','').replace('<script src="locales.js"></script>','<script>'+fs.readFileSync(path.join(root,'web/locales.js'),'utf8')+'</script>').replace('<script src="app.js"></script>','<script>'+mock+'</script><script>'+fs.readFileSync(path.join(root,'web/app.js'),'utf8')+'</script>');
 try{
  await cmd('Page.enable');await cmd('Runtime.enable');await cmd('Page.navigate',{url:'about:blank'});await sleep(100);
  const tree=await cmd('Page.getFrameTree');await cmd('Page.setDocumentContent',{frameId:tree.frameTree.frame.id,html});await sleep(150);
  assert(await ev(`document.querySelector('.choice').textContent.includes('Fermer le jeu')&&!document.querySelector('.choice').disabled`));
  assert(await ev(`!document.getElementById('open-game').hidden&&document.getElementById('open-game').textContent==='Jeu ouvert : Little Nightmares III'&&document.getElementById('open-game').getBoundingClientRect().bottom<=document.querySelector('.choice').getBoundingClientRect().top`));
  await ev(`document.querySelector('.choice').click()`);await sleep(100);
  assert(await ev(`!document.getElementById('confirm').hidden&&document.activeElement.id==='cancel-close'&&document.getElementById('confirm-game').textContent==='Fermer « Little Nightmares III », puis passer à Kraken Mount.'`));
  assert.equal(await ev(`calls.filter(x=>x.path==='/api/close-and-switch').length`),0);
  await ev(`document.dispatchEvent(new KeyboardEvent('keydown',{keyCode:27,bubbles:true}))`);await sleep(100);assert(await ev(`document.getElementById('confirm').hidden`));
  assert.equal(await ev(`calls.filter(x=>x.path==='/api/close-and-switch').length`),0);
  await ev(`document.querySelector('.choice').click()`);await sleep(100);await ev(`rejectClose=true;document.getElementById('accept-close').click()`);await sleep(100);
  assert(await ev(`!document.getElementById('confirm').hidden&&document.getElementById('confirm-error').textContent==='Confirmation expirée'&&!document.body.classList.contains('closed')`));
  await ev(`rejectClose=false;document.getElementById('accept-close').click()`);await sleep(100);
  assert(await ev(`document.body.classList.contains('closed')&&document.getElementById('confirm').hidden`));
  assert(await ev(`calls.filter(x=>x.path==='/api/close-and-switch').every(x=>x.data.confirmed===true&&x.data.target==='kraken'&&x.data.token.length===32)`));assert.deepEqual(errors,[]);
  const result={simulation:true,gameNameAboveButton:true,gameNameInConfirmation:true,cancelDefault:true,escapeCancels:true,noCloseBeforeConfirmation:true,rejectionKeepsDialog:true,confirmedChoiceClosesPage:true,errors};fs.writeFileSync(path.join(root,'evidence/ui-close-tests.json'),JSON.stringify(result,null,2));console.log(JSON.stringify(result));
 }finally{await cmd('Browser.close');ws.close();}
})().catch(e=>{console.error(e);process.exit(1)});
