/* Real selector, all catalogues, simulated console responses. No PS5 contact. */
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
(async()=>{
 const root=path.resolve(__dirname,'..');fs.mkdirSync(path.join(root,'evidence'),{recursive:true});
 const tabs=await(await fetch('http://127.0.0.1:18098/json/list')).json();const tab=tabs.find(t=>t.type==='page');assert(tab);
 const ws=new WebSocket(tab.webSocketDebuggerUrl);await new Promise(r=>ws.addEventListener('open',r,{once:true}));
 let id=0;const waiting=new Map(),errors=[];ws.addEventListener('message',e=>{const m=JSON.parse(e.data);if(m.id){const p=waiting.get(m.id);waiting.delete(m.id);if(p)m.error?p.reject(Error(JSON.stringify(m.error))):p.resolve(m.result);}if(m.method==='Runtime.exceptionThrown')errors.push(m.params.exceptionDetails.text);});
 const cmd=(method,params={})=>new Promise((resolve,reject)=>{const n=++id;waiting.set(n,{resolve,reject});ws.send(JSON.stringify({id:n,method,params}));});
 const ev=async expression=>{const r=await cmd('Runtime.evaluate',{expression,returnByValue:true,awaitPromise:true});if(r.exceptionDetails)throw Error(JSON.stringify(r.exceptionDetails));return r.result.value;};
 const sleep=ms=>new Promise(r=>setTimeout(r,ms));
 async function until(expression){for(let i=0;i<60;i++){if(await ev(expression))return;await sleep(50);}throw Error('Timed out: '+expression);}
 const script=fs.readFileSync(path.join(root,'web/app.js'),'utf8'),locales=fs.readFileSync(path.join(root,'web/locales.js'),'utf8');
 const template=fs.readFileSync(path.join(root,'web/index.html'),'utf8').replace(' manifest="shadowkraken.appcache"','').replace('<script src="locales.js"></script>','<script>'+locales+'</script>');
 const rows=fs.readdirSync(path.join(root,'locales')).filter(n=>n.endsWith('.json')).map(n=>JSON.parse(fs.readFileSync(path.join(root,'locales',n),'utf8')));
 const result=[];
 try{
  await cmd('Page.enable');await cmd('Runtime.enable');await cmd('Emulation.setDeviceMetricsOverride',{width:1280,height:720,deviceScaleFactor:1,mobile:false});
  for(const row of rows){
   await cmd('Page.navigate',{url:'about:blank'});await sleep(60);
   const mock=`window.calls=[];window.__state={version:'0.1.6',language:${JSON.stringify(row.language)},simulation:true,known:true,active:'shadow',busy:false,blocked:true,can_close_game:true,game_busy:true,game_name:'ASTRO BOT',delay:3};window.XMLHttpRequest=function(){this.open=(m,p)=>{this.path=p};this.setRequestHeader=()=>{};this.send=body=>{calls.push(this.path);this.status=200;this.responseText=JSON.stringify(this.path==='/api/close-plan'?{token:'0123456789abcdef0123456789abcdef',game_name:'ASTRO BOT',title_id:'PPSA12345'}:__state);setTimeout(()=>this.onload(),0)}};`;
   const html=template.replace('<script src="app.js"></script>','<script>'+mock+'</script><script>'+script+'</script>');
   const tree=await cmd('Page.getFrameTree');await cmd('Page.setDocumentContent',{frameId:tree.frameTree.frame.id,html});
   await until(`document.getElementById('version').textContent==='v0.1.6'&&!!document.querySelector('.choice')`);
   const view=await ev(`(()=>{const box=document.querySelector('main').getBoundingClientRect();return {lang:document.documentElement.lang,dir:document.documentElement.dir,game:document.getElementById('open-game').textContent,button:document.querySelector('.choice').textContent,delay:document.getElementById('delay-label').textContent,version:document.getElementById('version').textContent,fits:box.top>=0&&box.left>=0&&box.right<=innerWidth&&box.bottom<=innerHeight}})()`);
   const plain=s=>s.replace(/[\u2068\u2069]/g,'');const format=(s,v)=>s.replace(/\{([a-z]+)\}/g,(_,k)=>v[k]);
   assert.equal(view.lang,row.language);assert.equal(view.dir,row.direction);assert.equal(view.version,'v0.1.6');assert.equal(plain(view.game),format(row.strings.open_game,{game:'ASTRO BOT'}));assert.equal(plain(view.button),format(row.strings.close_switch,{manager:'Kraken Mount'}));assert.equal(view.delay,row.strings.delay);assert(view.fits,row.language+' main card overflow');
   await ev(`document.querySelector('.choice').click()`);await until(`!document.getElementById('confirm').hidden`);
   const dialog=await ev(`(()=>{const box=document.querySelector('#confirm section').getBoundingClientRect();return {text:document.getElementById('confirm-game').textContent,title:document.getElementById('confirm-title').textContent,warning:document.getElementById('confirm-warning').textContent,cancel:document.getElementById('cancel-close').textContent,focused:document.activeElement.id,fits:box.top>=0&&box.left>=0&&box.right<=innerWidth&&box.bottom<=innerHeight}})()`);
   assert.equal(plain(dialog.text),format(row.strings.confirm_text,{game:'ASTRO BOT',manager:'Kraken Mount'}));assert.equal(dialog.title,row.strings.confirm_title);assert.equal(dialog.warning,row.strings.warning);assert.equal(dialog.cancel,row.strings.cancel);assert.equal(dialog.focused,'cancel-close');assert(dialog.fits,row.language+' confirmation overflow');
   await ev(`document.getElementById('cancel-close').click()`);await until(`document.getElementById('confirm').hidden`);assert.equal(await ev(`calls.filter(x=>x==='/api/close-and-switch').length`),0);
   if(['fr','ar','ja'].includes(row.language)){const shot=await cmd('Page.captureScreenshot',{format:'png'});fs.writeFileSync(path.join(root,'evidence','locale-'+row.language+'.png'),Buffer.from(shot.data,'base64'));}
   result.push({language:row.language,direction:row.direction,versionVisible:true,translatedMainAndConfirmation:true,cancelSafe:true,layoutFits1280x720:true});
  }
  assert.deepEqual(errors,[]);const report={languages:result.length,results:result,errors};fs.writeFileSync(path.join(root,'evidence/ui-i18n-tests.json'),JSON.stringify(report,null,2));console.log(JSON.stringify(report));
 }finally{await cmd('Browser.close');ws.close();}
})().catch(e=>{console.error(e);process.exit(1)});
