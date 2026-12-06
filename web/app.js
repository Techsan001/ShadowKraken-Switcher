/* SPDX-License-Identifier: GPL-3.0-or-later; PS5 WebKit-compatible selector. */
(function () {
  'use strict';
  var current = null, switching = false, started = false, lastMessage = '', poll, closePlan = null;
  var names = {shadow:'ShadowMount Plus',kraken:'Kraken Mount'};
  var $ = function(id){return document.getElementById(id);};
  function request(path, data, done) {
    var x = new XMLHttpRequest(); x.open(data === null ? 'GET' : 'POST',path,true); x.timeout=5000;
    if(data!==null){x.setRequestHeader('Content-Type','application/json');x.setRequestHeader('X-ShadowKraken','1');}
    x.onload=function(){var v;try{v=JSON.parse(x.responseText);}catch(e){done(new Error('Réponse illisible'));return;}done(x.status>=200&&x.status<300?null:new Error(v.error||'Demande refusée'),v);};
    x.onerror=x.ontimeout=function(){done(new Error('Service indisponible'));};
    x.send(data===null?null:JSON.stringify(data));
  }
  function detail(text){$('detail').textContent=text||'';$('detail').hidden=!text;}
  function render(s) {
    current=s; $('preview').hidden=!s.simulation;
    $('delay').textContent=s.delay+' seconde'+(s.delay===1?'':'s');
    $('less').disabled=$('more').disabled=s.busy||!s.known;
    $('open-game').hidden=!s.game_busy;
    $('open-game').textContent=s.game_busy?'Jeu ouvert : '+(s.game_name||'nom indisponible'):'';
    if(switching||closePlan)return;
    $('status').textContent=s.known?(s.active==='none'?'Aucun gestionnaire actif':'Actif : '+(names[s.active]||'État incohérent')):'État non confirmé';
    if(s.known&&names[s.active]){var d=document.createElement('span');d.className='dot';$('status').insertBefore(d,$('status').firstChild);}
    detail(s.busy?'Basculement en cours…':s.error||(!s.known?'Impossible de confirmer l’état. Aucun lancement autorisé.':''));
    var wanted=s.active==='shadow'?['kraken']:s.active==='kraken'?['shadow']:['shadow','kraken'];
    var key=wanted.join(',')+':'+s.known+':'+s.busy+':'+s.blocked+':'+s.can_close_game;
    if($('choices').getAttribute('data-key')===key)return;
    $('choices').setAttribute('data-key',key);$('choices').textContent='';
    wanted.forEach(function(target){
      var b=document.createElement('button');b.className='choice';b.disabled=!s.known||s.busy||(s.blocked&&!s.can_close_game);
      var im=document.createElement('img');im.src=target+'.png';im.alt='';b.appendChild(im);
      var label=document.createElement('span');label.textContent=(s.can_close_game?'Fermer le jeu et passer à ':s.active==='none'?'Démarrer ':'Passer à ')+names[target];b.appendChild(label);
      b.onclick=function(){if(current.can_close_game)askClose(target);else switchTo(target);};$('choices').appendChild(b);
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
  function accepted(){document.body.classList.add('closed');if(current.simulation){toast('Basculement demandé.');update();}else{try{window.close();}catch(ignore){}}}
  function askClose(target){request('/api/close-plan',{target:target},function(e,plan){if(e){detail(e.message);return;}closePlan={target:target,token:plan.token};$('confirm-game').textContent='Fermer « '+(plan.game_name||plan.title_id)+' », puis passer à '+names[target]+'.';$('confirm-error').hidden=true;$('accept-close').disabled=false;$('cancel-close').disabled=false;$('confirm').hidden=false;$('cancel-close').focus();});}
  function cancelClose(){closePlan=null;$('confirm').hidden=true;update();}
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
  function changeDelay(delta){if(!current||switching||current.busy||closePlan)return;var value=Math.max(0,Math.min(15,current.delay+delta));request('/api/delay',{delay:value},function(e,s){if(e)detail(e.message);else render(s);});}
  $('less').onclick=function(){changeDelay(-1);};$('more').onclick=function(){changeDelay(1);};
  document.addEventListener('keydown',function(e){
    var controls=Array.prototype.filter.call(document.querySelectorAll(closePlan?'#confirm button':'button'),function(b){return !b.disabled;});
    var at=controls.indexOf(document.activeElement);
    if([37,38,39,40].indexOf(e.keyCode)>=0&&controls.length){e.preventDefault();controls[(at+([37,38].indexOf(e.keyCode)>=0?-1:1)+controls.length)%controls.length].focus();}
    if(e.keyCode===27||e.keyCode===461){e.preventDefault();if(closePlan&&!switching)cancelClose();else{try{window.close();}catch(ignore){}}}
  });
  document.addEventListener('visibilitychange',function(){if(!document.hidden){switching=false;document.body.classList.remove('closed');started=false;update();}});
  window.addEventListener('pageshow',function(){switching=false;document.body.classList.remove('closed');update();});
  update();
}());
