"""Builds the CN Lab Hub static website from the Experiment_* folders.
Run:  py -3.11 tools/build.py <folder containing Experiment_* folders>
"""
import sys, os, re, shutil, html, zipfile, glob, json

SRC = sys.argv[1]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
esc = html.escape
SITE = "CN Lab Hub"


def order(n):
    m = re.match(r"(\d+)([a-z]?)", n)
    return (int(m.group(1)), m.group(2))


def kind(files):
    if any(f.endswith(".pkt") for f in files):
        return "pt"
    if any(f.endswith(".pcapng") for f in files):
        return "ws"
    return "code"


KIND_LABEL = {"pt": "Packet Tracer", "ws": "Wireshark + code", "code": "Code"}


def human(n):
    for u in ("B", "KB", "MB"):
        if n < 1024 or u == "MB":
            return f"{n:.0f} {u}" if u == "B" else f"{n:.1f} {u}".replace(".0 ", " ")
        n /= 1024


FILE_BADGE = {"pkt": "PKT", "pcapng": "CAP", "java": "JAVA", "cpp": "C++", "txt": "TXT"}

# ------------------------------------------------------------------ assets
CSS = r"""
:root{
  --bg:#070b12;--bg2:#0c121c;--surface:#101826;--surface2:#152033;--line:#1e2b42;--line2:#2b3c5c;
  --txt:#e8eef9;--dim:#94a3bd;--faint:#64748f;
  --a1:#38e1ff;--a2:#8b7bff;--a3:#ff6bd5;--ok:#4ade80;--warn:#fbbf24;
  --grad:linear-gradient(110deg,var(--a1),var(--a2) 55%,var(--a3));
  --shadow:0 10px 40px -12px rgba(0,0,0,.6);--r:16px;
  --code:#0a1019;--hl:#7dd3fc;
  color-scheme:dark;
}
:root[data-theme=light]{
  --bg:#f5f7fb;--bg2:#eef2f9;--surface:#ffffff;--surface2:#f3f6fc;--line:#dde4f0;--line2:#c6d1e6;
  --txt:#0e1626;--dim:#4a5a77;--faint:#7686a3;
  --a1:#0091c2;--a2:#5b4bdc;--a3:#d6309f;--ok:#15803d;--warn:#b45309;
  --shadow:0 10px 30px -14px rgba(20,40,90,.28);--code:#f6f8fd;--hl:#0369a1;color-scheme:light;
}
*{box-sizing:border-box;margin:0;padding:0}
html{scroll-behavior:smooth;-webkit-text-size-adjust:100%}
body{background:var(--bg);color:var(--txt);font:16px/1.6 Inter,"Segoe UI",system-ui,-apple-system,Roboto,sans-serif;min-height:100vh;overflow-x:hidden}
body::before{content:"";position:fixed;inset:0;z-index:-1;pointer-events:none;
  background:radial-gradient(900px 500px at 12% -10%,rgba(56,225,255,.13),transparent 60%),
             radial-gradient(800px 500px at 95% 0%,rgba(139,123,255,.15),transparent 60%),
             radial-gradient(700px 400px at 60% 110%,rgba(255,107,213,.08),transparent 60%)}
:root[data-theme=light] body::before{opacity:.55}
a{color:var(--a1);text-decoration:none}a:hover{text-decoration:underline}
::selection{background:rgba(139,123,255,.35)}
.wrap{max-width:1180px;margin:0 auto;padding:0 20px}
/* progress */
#prog{position:fixed;top:0;left:0;height:3px;width:0;background:var(--grad);z-index:100;transition:width .08s}
/* nav */
.nav{position:sticky;top:0;z-index:50;backdrop-filter:blur(14px) saturate(1.4);-webkit-backdrop-filter:blur(14px) saturate(1.4);
  background:color-mix(in srgb,var(--bg) 78%,transparent);border-bottom:1px solid var(--line)}
.nav .wrap{display:flex;align-items:center;gap:14px;height:62px}
.brand{display:flex;align-items:center;gap:10px;font-weight:800;font-size:19px;letter-spacing:-.3px;color:var(--txt)!important;text-decoration:none!important}
.logo{width:34px;height:34px;border-radius:10px;background:var(--grad);display:grid;place-items:center;color:#06101c;font:800 13px/1 ui-monospace,Consolas,monospace;box-shadow:0 6px 20px -6px var(--a2)}
.brand em{font-style:normal;background:var(--grad);-webkit-background-clip:text;background-clip:text;color:transparent}
.sp{flex:1}
.navlink{color:var(--dim);font-weight:600;font-size:14.5px;padding:8px 12px;border-radius:10px}
.navlink:hover{background:var(--surface);color:var(--txt);text-decoration:none}
.icon-btn{width:40px;height:40px;border-radius:12px;border:1px solid var(--line);background:var(--surface);color:var(--txt);cursor:pointer;font-size:17px;display:grid;place-items:center}
.icon-btn:hover{border-color:var(--a1)}
/* buttons */
.btn{display:inline-flex;align-items:center;gap:8px;padding:11px 18px;border-radius:12px;font-weight:700;font-size:15px;border:1px solid transparent;cursor:pointer;text-decoration:none!important;transition:transform .12s,box-shadow .2s,border-color .2s,background .2s;white-space:nowrap}
.btn:active{transform:translateY(1px)}
.btn.primary{background:var(--grad);color:#06101c;box-shadow:0 10px 28px -10px var(--a2)}
.btn.primary:hover{transform:translateY(-2px);box-shadow:0 16px 34px -10px var(--a2)}
.btn.ghost{background:var(--surface);border-color:var(--line2);color:var(--txt)}
.btn.ghost:hover{border-color:var(--a1);background:var(--surface2)}
.btn.sm{padding:8px 13px;font-size:13.5px;border-radius:10px}
.btn svg{width:17px;height:17px;flex:none}
/* hero */
.hero{padding:70px 0 30px;text-align:center}
.pill{display:inline-flex;gap:8px;align-items:center;padding:6px 14px;border:1px solid var(--line2);border-radius:99px;color:var(--dim);font-size:13.5px;font-weight:600;background:var(--surface)}
.pill i{width:8px;height:8px;border-radius:50%;background:var(--ok);box-shadow:0 0 0 4px rgba(74,222,128,.18)}
.hero h1{font-size:clamp(38px,7vw,74px);line-height:1.04;letter-spacing:-2px;font-weight:900;margin:22px 0 16px}
.hero h1 span{background:var(--grad);-webkit-background-clip:text;background-clip:text;color:transparent}
.hero p.lead{max-width:680px;margin:0 auto;color:var(--dim);font-size:clamp(16px,2.2vw,19px)}
.hero .cta{display:flex;gap:12px;justify-content:center;flex-wrap:wrap;margin:30px 0 8px}
.hero small{color:var(--faint);font-size:13.5px}
.stats{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;margin:38px auto 0;max-width:820px}
.stat{background:var(--surface);border:1px solid var(--line);border-radius:14px;padding:14px 8px}
.stat b{display:block;font-size:28px;font-weight:900;background:var(--grad);-webkit-background-clip:text;background-clip:text;color:transparent;line-height:1.1}
.stat span{font-size:12.5px;color:var(--dim);font-weight:600}
/* toolbar */
.toolbar{position:sticky;top:62px;z-index:40;padding:14px 0;background:var(--bg);border-bottom:1px solid var(--line)}
.search{display:flex;align-items:center;gap:10px;background:var(--surface);border:1px solid var(--line2);border-radius:14px;padding:0 14px;height:52px;box-shadow:var(--shadow)}
.search:focus-within{border-color:var(--a1);box-shadow:0 0 0 4px rgba(56,225,255,.15)}
.search svg{width:20px;height:20px;color:var(--faint);flex:none}
.search input{flex:1;background:none;border:0;outline:0;color:var(--txt);font-size:16px;height:100%}
.search kbd{font:600 12px ui-monospace,Consolas,monospace;color:var(--faint);border:1px solid var(--line2);border-radius:6px;padding:2px 7px}
.chips{display:flex;gap:8px;margin-top:12px;flex-wrap:wrap}
.chip{padding:8px 15px;border-radius:99px;border:1px solid var(--line2);background:var(--surface);color:var(--dim);font-weight:700;font-size:13.5px;cursor:pointer}
.chip:hover{color:var(--txt);border-color:var(--a1)}
.chip.on{background:var(--grad);color:#06101c;border-color:transparent}
.count{color:var(--faint);font-size:13.5px;margin:6px 2px 14px}
/* cards */
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(330px,1fr));gap:16px;padding-bottom:30px}
.card{position:relative;background:linear-gradient(180deg,var(--surface),var(--bg2));border:1px solid var(--line);border-radius:var(--r);padding:20px;display:flex;flex-direction:column;gap:12px;transition:transform .18s,border-color .2s,box-shadow .2s;overflow:hidden}
.card::before{content:"";position:absolute;inset:0;background:radial-gradient(400px 120px at 0 0,rgba(56,225,255,.08),transparent);opacity:0;transition:opacity .25s}
.card:hover{transform:translateY(-4px);border-color:var(--line2);box-shadow:var(--shadow)}
.card:hover::before{opacity:1}
.card .top{display:flex;align-items:center;justify-content:space-between;gap:8px}
.num{font:800 13px ui-monospace,Consolas,monospace;letter-spacing:.8px;color:var(--a1)}
.tag{display:inline-flex;align-items:center;gap:6px;font-size:12px;font-weight:700;padding:4px 10px;border-radius:99px;border:1px solid var(--line2);color:var(--dim)}
.tag.pt{color:#7dd3fc;border-color:rgba(125,211,252,.4);background:rgba(56,189,248,.08)}
.tag.ws{color:#c4b5fd;border-color:rgba(196,181,253,.4);background:rgba(139,123,255,.09)}
.tag.code{color:#86efac;border-color:rgba(134,239,172,.4);background:rgba(74,222,128,.08)}
:root[data-theme=light] .tag.pt{color:#0369a1}:root[data-theme=light] .tag.ws{color:#5b3fd8}:root[data-theme=light] .tag.code{color:#15803d}
.card h3{font-size:18px;line-height:1.3;font-weight:800;letter-spacing:-.2px}
.card h3 a{color:var(--txt)}.card h3 a:hover{text-decoration:none;color:var(--a1)}
.card h3 a::after{content:"";position:absolute;inset:0}
.meta{color:var(--faint);font-size:13px;display:flex;gap:12px;flex-wrap:wrap}
.card .acts{display:flex;gap:8px;margin-top:auto;padding-top:6px;position:relative;z-index:2;flex-wrap:wrap}
.card .acts .btn{flex:1;justify-content:center}
.empty{text-align:center;color:var(--dim);padding:60px 0;display:none}
/* how */
.how{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:14px;margin:30px 0 50px}
.how div{background:var(--surface);border:1px solid var(--line);border-radius:var(--r);padding:20px}
.how b{display:block;margin-bottom:6px;font-size:16px}.how p{color:var(--dim);font-size:14.5px}
.how .n{width:30px;height:30px;border-radius:9px;background:var(--grad);color:#06101c;display:grid;place-items:center;font-weight:900;margin-bottom:12px}
/* experiment page */
.crumbs{font-size:14px;color:var(--faint);padding:24px 0 6px;display:flex;gap:8px;flex-wrap:wrap}
.crumbs a{color:var(--dim)}
.ehead{padding:6px 0 22px}
.ehead h1{font-size:clamp(28px,4.6vw,46px);letter-spacing:-1.2px;line-height:1.1;font-weight:900;margin:10px 0 12px}
.ehead h1 span{background:var(--grad);-webkit-background-clip:text;background-clip:text;color:transparent}
.dl{display:grid;grid-template-columns:1.1fr 1fr;gap:16px;margin-bottom:26px}
.panel{background:linear-gradient(180deg,var(--surface),var(--bg2));border:1px solid var(--line);border-radius:var(--r);padding:20px}
.panel h2{font-size:14px;text-transform:uppercase;letter-spacing:1.2px;color:var(--faint);margin-bottom:14px;font-weight:800}
.bigdl{display:flex;flex-direction:column;gap:12px;justify-content:center}
.bigdl .btn.primary{padding:18px 22px;font-size:17px;justify-content:center;border-radius:14px}
.bigdl p{color:var(--dim);font-size:14px}
.files{display:flex;flex-direction:column;gap:8px}
.frow{display:flex;align-items:center;gap:12px;padding:10px 12px;border:1px solid var(--line);border-radius:12px;background:var(--surface2)}
.frow:hover{border-color:var(--line2)}
.fb{width:46px;height:34px;border-radius:9px;display:grid;place-items:center;font:800 11px ui-monospace,Consolas,monospace;color:#06101c;background:var(--grad);flex:none}
.fb.g{background:linear-gradient(110deg,#4ade80,#38e1ff)}
.fb.q{background:linear-gradient(110deg,#fbbf24,#fb7185)}
.fn{flex:1;min-width:0}.fn b{display:block;font-size:14.5px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.fn small{color:var(--faint);font-size:12.5px}
.note{display:flex;gap:12px;background:rgba(251,191,36,.08);border:1px solid rgba(251,191,36,.35);color:var(--txt);border-radius:14px;padding:14px 16px;font-size:14.5px;margin-bottom:22px}
:root[data-theme=light] .note{background:#fff7e0}
.tabs{display:flex;gap:4px;background:var(--surface);border:1px solid var(--line);border-radius:14px;padding:5px;width:max-content;max-width:100%;overflow-x:auto;margin-bottom:16px}
.tabs button{border:0;background:none;color:var(--dim);font-weight:700;font-size:14.5px;padding:10px 18px;border-radius:10px;cursor:pointer;white-space:nowrap}
.tabs button.on{background:var(--grad);color:#06101c}
.tabs button:not(.on):hover{color:var(--txt);background:var(--surface2)}
.pane{display:none}.pane.on{display:block}
.reader{display:grid;grid-template-columns:240px 1fr;gap:22px;align-items:start}
.toc{position:sticky;top:84px;background:var(--surface);border:1px solid var(--line);border-radius:var(--r);padding:14px;max-height:calc(100vh - 110px);overflow:auto}
.toc h4{font-size:12px;letter-spacing:1.2px;text-transform:uppercase;color:var(--faint);margin:2px 6px 10px}
.toc a{display:block;color:var(--dim);font-size:13.5px;padding:7px 10px;border-radius:9px;line-height:1.35}
.toc a:hover{background:var(--surface2);color:var(--txt);text-decoration:none}
.toc a.on{background:rgba(56,225,255,.12);color:var(--a1);font-weight:700}
.doc{background:var(--code);border:1px solid var(--line);border-radius:var(--r);position:relative;min-width:0}
.doc .bar{display:flex;gap:8px;align-items:center;justify-content:space-between;padding:10px 12px;border-bottom:1px solid var(--line);position:sticky;top:62px;background:color-mix(in srgb,var(--code) 92%,transparent);backdrop-filter:blur(8px);border-radius:var(--r) var(--r) 0 0;z-index:5;flex-wrap:wrap}
.doc .bar b{font-size:13px;color:var(--dim);font-family:ui-monospace,Consolas,monospace}
.doc .bar div{display:flex;gap:6px}
pre.t{margin:0;padding:18px 20px 26px;overflow-x:auto;white-space:pre-wrap;word-break:break-word;font:14px/1.62 ui-monospace,"Cascadia Code",Consolas,monospace;color:var(--txt);tab-size:4}
pre.t.nowrap{white-space:pre;word-break:normal}
pre.t .h{display:block;margin:30px -20px 12px;padding:12px 20px;font:800 17px/1.3 Inter,"Segoe UI",system-ui,sans-serif;color:var(--txt);background:linear-gradient(90deg,rgba(56,225,255,.14),transparent);border-left:3px solid var(--a1)}
pre.t .st{color:var(--hl);font-weight:800}
pre.t .qq{color:var(--warn);font-weight:700}
pre.t .aa{color:var(--ok)}
pre.t .rule{display:block;height:0;border-top:1px solid var(--line2);margin:8px 0}
pre.t .cmd{color:var(--a1)}
.fileblock{margin-bottom:22px}
.fileblock h3{display:flex;align-items:center;gap:10px;flex-wrap:wrap;margin-bottom:10px;font-size:15px}
.fileblock h3 small{color:var(--faint);font-weight:500}
.pn{display:flex;gap:14px;margin:34px 0 10px}
.pn a{flex:1;background:var(--surface);border:1px solid var(--line);border-radius:14px;padding:14px 18px;color:var(--txt);display:block}
.pn a:hover{border-color:var(--a1);text-decoration:none}
.pn small{display:block;color:var(--faint);font-size:12px;text-transform:uppercase;letter-spacing:1px;font-weight:700}
.pn a.next{text-align:right}.pn span{font-weight:700}
footer{border-top:1px solid var(--line);margin-top:30px;padding:34px 0;color:var(--faint);font-size:14px}
footer .wrap{display:flex;justify-content:space-between;gap:16px;flex-wrap:wrap}
.toast{position:fixed;left:50%;bottom:26px;transform:translate(-50%,40px);background:var(--surface2);border:1px solid var(--line2);color:var(--txt);padding:12px 18px;border-radius:12px;font-weight:700;opacity:0;pointer-events:none;transition:.25s;z-index:200;box-shadow:var(--shadow)}
.toast.show{opacity:1;transform:translate(-50%,0)}
@media(max-width:980px){.reader{grid-template-columns:1fr}.toc{position:static;max-height:none;display:flex;gap:6px;overflow-x:auto;padding:10px}.toc h4{display:none}.toc a{white-space:nowrap;background:var(--surface2)}.dl{grid-template-columns:1fr}}
@media(max-width:640px){.nav .wrap{gap:8px}.navlink.hide-m{display:none}.stats{grid-template-columns:repeat(2,1fr)}.hero{padding-top:44px}.grid{grid-template-columns:1fr}pre.t{font-size:12.5px;padding:14px}pre.t .h{margin-left:-14px;margin-right:-14px;padding-left:14px;font-size:15px}.pn{flex-direction:column}.doc .bar{position:static}}
@media print{.nav,.toolbar,.toc,.bar,.tabs,.dl,footer{display:none!important}pre.t{white-space:pre-wrap;color:#000}body{background:#fff;color:#000}}
"""

JS = r"""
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
"""

FAV = "data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 64 64'%3E%3Cdefs%3E%3ClinearGradient id='g' x1='0' y1='0' x2='1' y2='1'%3E%3Cstop offset='0' stop-color='%2338e1ff'/%3E%3Cstop offset='1' stop-color='%238b7bff'/%3E%3C/linearGradient%3E%3C/defs%3E%3Crect width='64' height='64' rx='16' fill='url(%23g)'/%3E%3Ctext x='32' y='41' font-family='monospace' font-size='24' font-weight='900' text-anchor='middle' fill='%2306101c'%3ECN%3C/text%3E%3C/svg%3E"

ICON_DL = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"><path d="M12 3v12m0 0l-5-5m5 5l5-5M4 20h16"/></svg>'
ICON_OPEN = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.4" stroke-linecap="round" stroke-linejoin="round"><path d="M5 12h14m0 0l-6-6m6 6l-6 6"/></svg>'
ICON_SEARCH = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round"><circle cx="11" cy="11" r="7"/><path d="M20 20l-3.5-3.5"/></svg>'


def shell(title, body, depth, desc, extra_head=""):
    p = "../" * depth
    return (
        '<!DOCTYPE html><html lang="en" data-theme="dark"><head><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">'
        '<meta name="theme-color" content="#070b12">'
        f"<title>{esc(title)}</title><meta name=\"description\" content=\"{esc(desc)}\">"
        f'<meta property="og:title" content="{esc(title)}"><meta property="og:description" content="{esc(desc)}"><meta property="og:type" content="website">'
        f'<link rel="icon" href="{FAV}"><link rel="stylesheet" href="{p}style.css">'
        '<script>try{var t=localStorage.getItem("cnhub-theme");if(t)document.documentElement.setAttribute("data-theme",t)}catch(e){}</script>'
        f"{extra_head}</head><body><div id=\"prog\"></div>"
        f'<header class="nav"><div class="wrap"><a class="brand" href="{p}index.html"><span class="logo">CN</span>CN Lab <em>Hub</em></a><span class="sp"></span>'
        f'<a class="navlink hide-m" href="{p}index.html#experiments">Experiments</a>'
        f'<a class="btn primary sm" href="{p}zips/All_Experiments.zip" download>{ICON_DL} All (ZIP)</a>'
        '<button class="icon-btn" data-theme-toggle aria-label="Toggle theme">&#9790;</button></div></header>'
        f"{body}"
        '<footer><div class="wrap"><span>CN Lab Hub &middot; Computer Networks lab, exam ready &middot; auto-updated from GitHub</span><span>Question &middot; Guide &middot; Code &middot; Packet Tracer / Wireshark files</span></div></footer>'
        f'<div class="toast" id="toast"></div><script src="{p}app.js"></script></body></html>'
    )


# ------------------------------------------------------------------ guide formatting
def fmt_guide(text):
    lines = text.split("\n")
    out, toc = [], []
    i = 0
    n = len(lines)
    while i < n:
        ln = lines[i]
        s = ln.strip()
        nxt = lines[i + 1].strip() if i + 1 < n else ""
        if re.fullmatch(r"[=\-]{8,}", s):
            out.append('<span class="rule"></span>')
        elif re.match(r"^\d{1,2}\.\s+[A-Z].{2,90}$", ln.rstrip()) and re.fullmatch(r"-{8,}", nxt):
            hid = f"s{len(toc) + 1}"
            toc.append((hid, s))
            out.append(f'<span class="h" id="{hid}">{esc(s)}</span>')
            i += 1  # skip underline
        elif re.match(r"^\s*(STEP\s+[A-Z0-9]+\b|Step\s+[A-Z]?\d+[a-z]?\.)", ln):
            out.append(f'<span class="st">{esc(ln)}</span>')
        elif re.match(r"^\s*Q\d*\.", ln):
            out.append(f'<span class="qq">{esc(ln)}</span>')
        elif re.match(r"^\s*A\d*\.", ln):
            out.append(f'<span class="aa">{esc(ln)}</span>')
        else:
            out.append(esc(ln))
        i += 1
    # join: spans for headings are block, others need newline
    res = []
    for seg in out:
        res.append(seg)
    return "\n".join(res).replace('</span>\n<span class="h"', '</span><span class="h"'), toc


# ------------------------------------------------------------------ build
def main():
    exps = sorted([d[len("Experiment_"):] for d in os.listdir(SRC) if d.startswith("Experiment_")], key=order)
    for d in glob.glob(os.path.join(ROOT, "Experiment_*")):
        shutil.rmtree(d)
    for sub in ("exp", "zips"):
        shutil.rmtree(os.path.join(ROOT, sub), ignore_errors=True)
        os.makedirs(os.path.join(ROOT, sub))
    open(os.path.join(ROOT, "style.css"), "w", encoding="utf-8").write(CSS.strip() + "\n")
    open(os.path.join(ROOT, "app.js"), "w", encoding="utf-8").write(JS.strip() + "\n")

    info = []
    for n in exps:
        folder = f"Experiment_{n}"
        shutil.copytree(os.path.join(SRC, folder), os.path.join(ROOT, folder), ignore=shutil.ignore_patterns("*.exe", "*.class", "*.obj", "*.o"))
        files = sorted(os.listdir(os.path.join(ROOT, folder)))
        q = open(os.path.join(ROOT, folder, "Question.txt"), encoding="utf-8").read()
        g = open(os.path.join(ROOT, folder, "Guide.txt"), encoding="utf-8").read()
        title = q.splitlines()[0].strip()
        short = re.sub(r"^Experiment \S+:\s*", "", title)
        zp = os.path.join(ROOT, "zips", f"{folder}.zip")
        with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
            for f in files:
                z.write(os.path.join(ROOT, folder, f), f"{folder}/{f}")
        info.append(dict(n=n, folder=folder, files=files, q=q, g=g, title=title, short=short,
                         k=kind(files), zsize=os.path.getsize(zp)))

    with zipfile.ZipFile(os.path.join(ROOT, "zips", "All_Experiments.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        for e in info:
            for f in e["files"]:
                z.write(os.path.join(ROOT, e["folder"], f), f'{e["folder"]}/{f}')
    allsize = os.path.getsize(os.path.join(ROOT, "zips", "All_Experiments.zip"))

    # ---- experiment pages
    for idx, e in enumerate(info):
        n, folder = e["n"], e["folder"]
        gh, toc = fmt_guide(e["g"])
        qh = esc(e["q"])
        rows = []
        for f in e["files"]:
            ext = f.rsplit(".", 1)[-1].lower()
            sz = human(os.path.getsize(os.path.join(ROOT, folder, f)))
            cls = "g" if f == "Guide.txt" else "q" if f == "Question.txt" else ""
            desc = {"Guide.txt": "Step-by-step guide + viva", "Question.txt": "The question / problem statement",
                    "pkt": "Cisco Packet Tracer file", "pcapng": "Wireshark capture"}.get(f) or {"pkt": "Cisco Packet Tracer file", "pcapng": "Wireshark capture"}.get(ext, "Source code" if ext in ("java", "cpp") else "Commands / output")
            rows.append(
                f'<div class="frow"><span class="fb {cls}">{FILE_BADGE.get(ext, ext.upper()[:4])}</span>'
                f'<div class="fn"><b>{esc(f)}</b><small>{desc} &middot; {sz}</small></div>'
                f'<a class="btn ghost sm" href="../{folder}/{esc(f)}" download>{ICON_DL} Download</a></div>'
            )
        blocks = []
        for f in e["files"]:
            ext = f.rsplit(".", 1)[-1].lower()
            if ext in ("java", "cpp", "txt") and f not in ("Guide.txt", "Question.txt"):
                txt = open(os.path.join(ROOT, folder, f), encoding="utf-8", errors="replace").read()
                bid = "f" + re.sub(r"\W", "", f)
                blocks.append(
                    f'<div class="fileblock"><h3>{esc(f)}</h3><div class="doc"><div class="bar"><b>{esc(f)}</b><div>'
                    f'<button class="btn ghost sm" data-copy="#{bid}">Copy</button>'
                    f'<a class="btn ghost sm" href="../{folder}/{esc(f)}" download>{ICON_DL} Download</a></div></div>'
                    f'<pre class="t" id="{bid}">{esc(txt)}</pre></div></div>'
                )
            elif ext in ("pkt", "pcapng"):
                what = "Open this in Cisco Packet Tracer 9.0 or newer" if ext == "pkt" else "Open this in Wireshark (File > Open)"
                blocks.append(
                    f'<div class="fileblock"><h3>{esc(f)} <small>{what}</small></h3>'
                    f'<a class="btn primary sm" href="../{folder}/{esc(f)}" download>{ICON_DL} Download {esc(f)}</a></div>'
                )
        note = ""
        if e["k"] == "pt":
            note = ('<div class="note"><span>&#9888;</span><span>The <b>.pkt</b> file was saved in <b>Cisco Packet Tracer 9.0.0</b>. '
                    "Open it in Packet Tracer <b>9.0 or newer</b> &ndash; older versions refuse it. Best practice: build it yourself from the "
                    "Guide first, then compare with the .pkt.</span></div>")
        tochtml = "".join(f'<a href="#{h}">{esc(t)}</a>' for h, t in toc)
        prev_ = info[idx - 1] if idx > 0 else None
        next_ = info[idx + 1] if idx < len(info) - 1 else None
        pn = '<div class="pn">'
        pn += (f'<a href="{prev_["n"]}.html"><small>&larr; Previous</small><span>Exp {prev_["n"].upper()}: {esc(prev_["short"][:50])}</span></a>' if prev_ else "<span style='flex:1'></span>")
        pn += (f'<a class="next" href="{next_["n"]}.html"><small>Next &rarr;</small><span>Exp {next_["n"].upper()}: {esc(next_["short"][:50])}</span></a>' if next_ else "<span style='flex:1'></span>")
        pn += "</div>"
        body = f"""<main class="wrap">
<div class="crumbs"><a href="../index.html">Home</a><span>/</span><a href="../index.html#experiments">Experiments</a><span>/</span><span>Experiment {n.upper()}</span></div>
<div class="ehead"><span class="tag {e['k']}">{KIND_LABEL[e['k']]}</span><h1>{esc(e['title'])}</h1></div>
<div class="dl">
 <div class="panel bigdl"><h2>Download</h2>
  <a class="btn primary" href="../zips/{folder}.zip" download>{ICON_DL} Download whole folder (ZIP, {human(e['zsize'])})</a>
  <p>One click gets the question, the guide, the code and the {'Packet Tracer (.pkt)' if e['k']=='pt' else 'Wireshark (.pcapng)' if e['k']=='ws' else 'source'} file for this experiment. Unzip and follow <b>Guide.txt</b>.</p></div>
 <div class="panel"><h2>Or pick a single file</h2><div class="files">{''.join(rows)}</div></div>
</div>
{note}
<div class="tabs" role="tablist"><button class="on" data-p="guide">Guide</button><button data-p="question">Question</button><button data-p="code">Code &amp; files</button></div>
<div class="pane on" id="guide"><div class="reader"><nav class="toc"><h4>Contents</h4>{tochtml}</nav>
 <div class="doc"><div class="bar"><b>Guide.txt</b><div><button class="btn ghost sm" data-wrap="#gt">No wrap</button><button class="btn ghost sm" data-copy="#gt">Copy guide</button><a class="btn ghost sm" href="../{folder}/Guide.txt" download>{ICON_DL} Download</a></div></div>
 <pre class="t" id="gt" data-raw="{esc(e['g'], quote=True)}">{gh}</pre></div></div></div>
<div class="pane" id="question"><div class="doc"><div class="bar"><b>Question.txt</b><div><button class="btn ghost sm" data-copy="#qt">Copy</button><a class="btn ghost sm" href="../{folder}/Question.txt" download>{ICON_DL} Download</a></div></div><pre class="t" id="qt">{qh}</pre></div></div>
<div class="pane" id="code">{''.join(blocks) or '<p>No extra files.</p>'}</div>
{pn}</main>"""
        open(os.path.join(ROOT, "exp", f"{n}.html"), "w", encoding="utf-8").write(
            shell(f"{e['title']} - {SITE}", body, 1, f"{e['short']}: question, step-by-step guide, code and viva answers."))

    # ---- home
    cards = []
    for e in info:
        n = e["n"]
        nfiles = len(e["files"])
        search = f"{n} experiment {e['short']} {KIND_LABEL[e['k']]} " + " ".join(e["files"])
        cards.append(
            f'<article class="card" data-k="{e["k"]}" data-s="{esc(search.lower(), quote=True)}">'
            f'<div class="top"><span class="num">EXPERIMENT {n.upper()}</span><span class="tag {e["k"]}">{KIND_LABEL[e["k"]]}</span></div>'
            f'<h3><a href="exp/{n}.html">{esc(e["short"])}</a></h3>'
            f'<div class="meta"><span>{nfiles} files</span><span>ZIP {human(e["zsize"])}</span><span>Guide + viva</span></div>'
            f'<div class="acts"><a class="btn ghost sm" href="exp/{n}.html">Open {ICON_OPEN}</a>'
            f'<a class="btn primary sm" href="zips/{e["folder"]}.zip" download>{ICON_DL} ZIP</a></div></article>'
        )
    npt = sum(1 for e in info if e["k"] == "pt")
    body = f"""<main class="wrap">
<section class="hero"><span class="pill"><i></i>All {len(info)} experiments &middot; exam ready</span>
<h1>Pass the CN lab with <span>one download</span></h1>
<p class="lead">Every Computer Networks experiment as a ready-to-use folder: the question, a step-by-step guide with exact commands, a plain-English explanation, viva questions with answers, the code, and the Packet Tracer or Wireshark file.</p>
<div class="cta"><a class="btn primary" href="zips/All_Experiments.zip" download>{ICON_DL} Download everything (ZIP, {human(allsize)})</a><a class="btn ghost" href="#experiments">Browse experiments</a></div>
<small>Free &middot; no sign-up &middot; works on phone and laptop</small>
<div class="stats"><div class="stat"><b>{len(info)}</b><span>Experiments</span></div><div class="stat"><b>{npt}</b><span>Packet Tracer files</span></div><div class="stat"><b>{sum(1 for e in info if e['k']=='ws')}</b><span>Wireshark captures</span></div><div class="stat"><b>{sum(len(e['g'].splitlines()) for e in info)//1000}k+</b><span>Lines of guides</span></div></div></section>
<section id="experiments"><div class="toolbar"><label class="search">{ICON_SEARCH}<input id="q" type="search" placeholder="Search: OSPF, CRC, UDP, VLAN, Hamming, chat..." autocomplete="off"><kbd>/</kbd></label>
<div class="chips"><button class="chip on" data-k="all">All</button><button class="chip" data-k="pt">Packet Tracer</button><button class="chip" data-k="ws">Wireshark + code</button><button class="chip" data-k="code">Code only</button></div></div>
<div class="count" id="count"></div>
<div class="grid" id="grid">{''.join(cards)}</div><div class="empty" id="empty"><b>No experiment matches.</b><br>Try another word.</div></section>
<section class="how"><div><span class="n">1</span><b>Pick your experiment</b><p>Search by topic or number, or filter by Packet Tracer, Wireshark or code.</p></div>
<div><span class="n">2</span><b>Download the ZIP</b><p>One click gives you the question, guide, code and the .pkt / .pcapng file.</p></div>
<div><span class="n">3</span><b>Follow Guide.txt</b><p>Exact commands, expected output, common errors, explanation and viva Q&amp;A.</p></div></section></main>"""
    open(os.path.join(ROOT, "index.html"), "w", encoding="utf-8").write(
        shell(f"{SITE} - Computer Networks lab, all experiments exam ready", body, 0,
              "All 23 Computer Networks lab experiments: question, step-by-step guide, code, viva answers and Packet Tracer / Wireshark files. Free ZIP downloads."))
    open(os.path.join(ROOT, ".nojekyll"), "w").write("")
    print("built", len(info), "experiments")


main()
