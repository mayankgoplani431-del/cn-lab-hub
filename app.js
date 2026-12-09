(function(){
 var d=document,r=d.documentElement,$=function(s,c){return(c||d).querySelector(s)},$$=function(s,c){return[].slice.call((c||d).querySelectorAll(s))};
 var saved=localStorage.getItem('cnhub-theme');
 r.setAttribute('data-theme',saved||(matchMedia('(prefers-color-scheme: light)').matches?'light':'dark'));
 function toast(t){var e=$('#toast');if(!e)return;e.textContent=t;e.classList.add('show');clearTimeout(toast.t);toast.t=setTimeout(function(){e.classList.remove('show')},1800)}
 d.addEventListener('click',function(e){
  var t=e.target.closest('[data-theme-toggle]');
  if(t){var n=r.getAttribute('data-theme')==='dark'?'light':'dark';r.setAttribute('data-theme',n);localStorage.setItem('cnhub-theme',n);t.textContent=n==='dark'?'☾':'☀';}
  var c=e.target.closest('[data-copy]');
  if(c){var el=$(c.getAttribute('data-copy'));var txt=el.getAttribute('data-raw')||el.innerText;
    (navigator.clipboard?navigator.clipboard.writeText(txt):Promise.reject()).then(function(){toast('Copied to clipboard')},function(){var a=d.createElement('textarea');a.value=txt;d.body.appendChild(a);a.select();d.execCommand('copy');a.remove();toast('Copied to clipboard')});}
  var w=e.target.closest('[data-wrap]');
  if(w){var p=$(w.getAttribute('data-wrap'));p.classList.toggle('nowrap');w.textContent=p.classList.contains('nowrap')?'Wrap lines':'No wrap';}
 });
 var tb=$('[data-theme-toggle]');if(tb)tb.textContent=r.getAttribute('data-theme')==='dark'?'☾':'☀';
 /* reading progress */
 var pr=$('#prog');if(pr)addEventListener('scroll',function(){var h=r.scrollHeight-innerHeight;pr.style.width=(h>0?scrollY/h*100:0)+'%'},{passive:true});
 /* index: search + filter */
 var inp=$('#q');
 if(inp){
  var cards=$$('#grid .card'),chips=$$('.chip'),cnt=$('#count'),emp=$('#empty'),kind='all';
  function run(){var v=inp.value.trim().toLowerCase(),n=0;cards.forEach(function(c){var ok=(kind==='all'||c.dataset.k===kind)&&c.dataset.s.indexOf(v)>-1;c.style.display=ok?'':'none';if(ok)n++});cnt.textContent=n+' of '+cards.length+' experiments';emp.style.display=n?'none':'block'}
  inp.addEventListener('input',run);
  chips.forEach(function(c){c.onclick=function(){chips.forEach(function(x){x.classList.remove('on')});c.classList.add('on');kind=c.dataset.k;run()}});
  addEventListener('keydown',function(e){if(e.key==='/'&&d.activeElement!==inp){e.preventDefault();inp.focus()}});
  run();
 }
 /* experiment: tabs */
 var tabs=$$('.tabs button');
 if(tabs.length){
  function show(id){tabs.forEach(function(b){b.classList.toggle('on',b.dataset.p===id)});$$('.pane').forEach(function(p){p.classList.toggle('on',p.id===id)});}
  tabs.forEach(function(b){b.onclick=function(){show(b.dataset.p);history.replaceState(null,'','#'+b.dataset.p)}});
  var h=location.hash.slice(1);if(h==='question'||h==='code'||h==='guide')show(h);
  /* toc highlight */
  var links=$$('.toc a'),heads=links.map(function(a){return d.getElementById(a.getAttribute('href').slice(1))});
  if(links.length)addEventListener('scroll',function(){var cur=0;heads.forEach(function(e,i){if(e&&e.getBoundingClientRect().top<140)cur=i});links.forEach(function(a,i){a.classList.toggle('on',i===cur)})},{passive:true});
 }
})();
