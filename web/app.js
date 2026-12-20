/* SPDX-License-Identifier: GPL-3.0-or-later; PS5 WebKit-compatible selector. */
(function () {
  'use strict';
  var current = null, switching = false, started = false, lastMessage = '', poll, closePlan = null, language = null;
  var keepTarget = null, keepSubmitting = false, keepTrigger = null;
  var names = {shadow:'ShadowMount Plus',kraken:'Kraken Mount'};
  var $ = function(id){return document.getElementById(id);};
  function t(key,values){
    var pack=window.SK_LOCALES[language||'en']||window.SK_LOCALES.en;
    var text=pack.strings[key]||window.SK_LOCALES.en.strings[key]||key;
    return text.replace(/\{([a-z]+)\}/g,function(_,name){var value=values&&values[name]!==undefined?String(values[name]):'';return pack.direction==='rtl'&&(name==='manager'||name==='game')?'\u2068'+value+'\u2069':value;});
  }
  function applyLanguage(s){
    $('version').textContent=s.version?'v'+s.version:'';
    var next=window.SK_LOCALES[s.language]?s.language:'en';if(language===next)return;
    language=next;document.documentElement.lang=language;document.documentElement.dir=window.SK_LOCALES[language].direction;
    $('delay-label').textContent=t('delay');$('less').setAttribute('aria-label',t('reduce'));$('more').setAttribute('aria-label',t('increase'));
    $('help').textContent='✕ '+t('choose')+' · ○ '+t('back');$('preview').textContent=t('simulation');
    $('confirm-title').textContent=t('confirm_title');$('confirm-warning').textContent=t('warning');$('cancel-close').textContent=t('cancel');$('accept-close').textContent=t('confirm');
    if(closePlan)$('confirm-game').textContent=t('confirm_text',{game:closePlan.name,manager:names[closePlan.target]});
    if(keepTarget)labelKeep();
    $('choices').setAttribute('data-key','');
  }
  function request(path, data, done) {
    var x = new XMLHttpRequest(); x.open(data === null ? 'GET' : 'POST',path,true); x.timeout=5000;
    if(data!==null){x.setRequestHeader('Content-Type','application/json');x.setRequestHeader('X-ShadowKraken','1');}
    x.onload=function(){var v;try{v=JSON.parse(x.responseText);}catch(e){done(new Error(t('unreadable')));return;}done(x.status>=200&&x.status<300?null:new Error(v.error||t('refused')),v);};
    x.onerror=x.ontimeout=function(){done(new Error(t('offline')));};
    x.send(data===null?null:JSON.stringify(data));
  }
  function detail(text){$('detail').textContent=text||'';$('detail').hidden=!text;}
  function render(s) {
    current=s;applyLanguage(s);$('preview').hidden=!s.simulation;
    $('delay').textContent=t('seconds',{seconds:s.delay});
    $('less').disabled=$('more').disabled=s.busy||!s.known;
    $('open-game').hidden=!s.game_busy;
    $('open-game').textContent=s.game_busy?t('open_game',{game:s.game_name||t('unnamed')}):'';
    if(switching||closePlan||keepTarget)return;
    var both=s.active==='both';
    $('status').textContent=s.known?(s.active==='none'?t('inactive'):both?t('active',{manager:names.shadow})+' · '+t('active',{manager:names.kraken}):t('active',{manager:names[s.active]||t('inconsistent')})):t('unknown');
    if(s.known&&(both||names[s.active])){var d=document.createElement('span');d.className='dot';$('status').insertBefore(d,$('status').firstChild);}
    detail(s.busy?(both&&s.message?s.message:t('switching')):s.error||(!s.known?t('unconfirmed'):''));
    var wanted=s.active==='shadow'?['kraken']:s.active==='kraken'?['shadow']:['shadow','kraken'];
    var key=[language,s.active,s.known,s.busy,s.blocked,s.can_close_game,s.can_keep].join(':');
    if($('choices').getAttribute('data-key')===key)return;
    $('choices').setAttribute('data-key',key);$('choices').textContent='';
    wanted.forEach(function(target){
      var b=document.createElement('button');b.className='choice';b.disabled=!s.known||s.busy||(both?!s.can_keep:s.blocked&&!s.can_close_game);
      var im=document.createElement('img');im.src=target+'.png';im.alt='';b.appendChild(im);
      var label=document.createElement('span');label.textContent=t(both?'keep_manager':s.can_close_game?'close_switch':s.active==='none'?'start':'switch',{manager:names[target]});b.appendChild(label);
      b.onclick=function(){if(both)askKeep(target,b);else if(current.can_close_game)askClose(target);else switchTo(target);};$('choices').appendChild(b);
    });
    if(!started){var first=$('choices').querySelector('button:not(:disabled)');if(first){first.focus();started=true;}}
  }
  function toast(message){if(!message||message===lastMessage)return;lastMessage=message;$('toast').querySelector('span').textContent=message;$('toast').hidden=false;}
  function update(){request('/api/state',null,function(e,s){
    if(e){if(!switching){detail(e.message);$('choices').querySelectorAll('button').forEach(function(b){b.disabled=true;});}
      if(!started&&location.hostname==='127.0.0.1'&&location.port==='8099'){started=true;var x=new XMLHttpRequest();x.open('GET','http://127.0.0.1:9021/data/shadowkraken/shadowkraken.elf?args=serve&pipe=0',true);x.timeout=5000;x.send();}
    }else{render(s);if(switching&&s.simulation)toast(s.message);}
    clearTimeout(poll);poll=setTimeout(update,switching?400:1500);
  });}
  function accepted(){document.body.classList.add('closed');if(current.simulation){toast(t('accepted'));update();}else{try{window.close();}catch(ignore){}}}
  function askClose(target){request('/api/close-plan',{target:target},function(e,plan){if(e){detail(e.message);return;}closePlan={target:target,token:plan.token,name:plan.game_name||plan.title_id};$('confirm-game').textContent=t('confirm_text',{game:closePlan.name,manager:names[target]});$('confirm-error').hidden=true;$('accept-close').disabled=false;$('cancel-close').disabled=false;$('confirm').hidden=false;$('cancel-close').focus();});}
  function cancelClose(){closePlan=null;$('confirm').hidden=true;update();}
  function labelKeep(){
    var other=keepTarget==='shadow'?'kraken':'shadow';
    var label=t('keep_manager',{manager:names[keepTarget]});
    $('keep-title').textContent=label;
    $('keep-stop').textContent=t('stop_manager',{manager:names[other]});
    $('accept-keep').textContent=label;
    $('cancel-keep').textContent=t('cancel');
  }
  function askKeep(target,trigger){
    if(keepTarget||!current||current.active!=='both'||!current.can_keep||current.busy)return;
    keepTarget=target;keepTrigger=trigger;
    labelKeep();$('keep-error').hidden=true;$('confirm-keep').hidden=false;
    $('cancel-keep').focus();
  }
  function closeKeep(){
    keepTarget=null;$('confirm-keep').hidden=true;
    if(keepTrigger&&!keepTrigger.disabled)keepTrigger.focus();
    keepTrigger=null;
  }
  $('cancel-keep').onclick=function(){if(!keepSubmitting){closeKeep();update();}};
  $('accept-keep').onclick=function(){
    if(!keepTarget||keepSubmitting)return;
    keepSubmitting=true;$('accept-keep').disabled=$('cancel-keep').disabled=true;
    request('/api/keep',{target:keepTarget},function(e,s){
      keepSubmitting=false;$('accept-keep').disabled=$('cancel-keep').disabled=false;
      if(e){$('keep-error').textContent=e.message;$('keep-error').hidden=false;return;}
      closeKeep();started=false;render(s);update();
    });
  };
  $('cancel-close').onclick=cancelClose;
  $('accept-close').onclick=function(){if(!closePlan||switching)return;switching=true;$('accept-close').disabled=$('cancel-close').disabled=true;request('/api/close-and-switch',{target:closePlan.target,token:closePlan.token,confirmed:true},function(e){if(e){switching=false;$('accept-close').disabled=false;$('cancel-close').disabled=false;$('confirm-error').textContent=e.message;$('confirm-error').hidden=false;return;}$('confirm').hidden=true;closePlan=null;accepted();});};
  function switchTo(target){
    if(switching||!current||current.busy)return;
    switching=true; Array.prototype.forEach.call(document.querySelectorAll('button'),function(b){b.disabled=true;});
    request('/api/switch',{target:target},function(e,s){
      if(e){switching=false;detail(e.message);update();return;}
      accepted();
    });
  }
  function changeDelay(delta){if(!current||switching||current.busy||closePlan||keepTarget)return;var value=Math.max(0,Math.min(15,current.delay+delta));request('/api/delay',{delay:value},function(e,s){if(e)detail(e.message);else render(s);});}
  $('less').onclick=function(){changeDelay(-1);};$('more').onclick=function(){changeDelay(1);};
  document.addEventListener('keydown',function(e){
    var controls=Array.prototype.filter.call(document.querySelectorAll(keepTarget?'#confirm-keep button':closePlan?'#confirm button':'main button'),function(b){return !b.disabled;});
    var at=controls.indexOf(document.activeElement);
    if([37,38,39,40].indexOf(e.keyCode)>=0&&controls.length){e.preventDefault();var previous=[37,38].indexOf(e.keyCode)>=0;if(document.documentElement.dir==='rtl'&&(e.keyCode===37||e.keyCode===39))previous=!previous;controls[(at+(previous?-1:1)+controls.length)%controls.length].focus();}
    if(e.keyCode===27||e.keyCode===461){e.preventDefault();if(keepTarget){if(!keepSubmitting){closeKeep();update();}}else if(closePlan&&!switching)cancelClose();else{try{window.close();}catch(ignore){}}}
  });
  document.addEventListener('visibilitychange',function(){if(!document.hidden){switching=false;document.body.classList.remove('closed');started=false;update();}});
  window.addEventListener('pageshow',function(){switching=false;document.body.classList.remove('closed');update();});
  update();
}());
