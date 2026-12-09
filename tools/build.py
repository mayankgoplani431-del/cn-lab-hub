"""Builds the static website from the Experiment_* folders.
Run:  py -3.11 tools/build.py <source folder containing Experiment_* folders>
"""
import sys, os, re, shutil, html, zipfile, glob

SRC = sys.argv[1]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
esc = html.escape


def order(n):
    m = re.match(r"(\d+)([a-z]?)", n)
    return (int(m.group(1)), m.group(2))


def kind(files):
    if any(f.endswith(".pkt") for f in files):
        return "Packet Tracer"
    if any(f.endswith(".pcapng") for f in files):
        return "Wireshark + code"
    return "Code"


CSS = """
:root{--bg:#0f1419;--card:#171d25;--line:#2a323d;--txt:#e6e9ee;--dim:#9aa5b4;--acc:#4cc9f0;--acc2:#80ed99}
*{box-sizing:border-box}html{scroll-behavior:smooth}
body{margin:0;background:var(--bg);color:var(--txt);font:16px/1.55 system-ui,Segoe UI,Roboto,sans-serif}
a{color:var(--acc);text-decoration:none}a:hover{text-decoration:underline}
header.top{border-bottom:1px solid var(--line);padding:14px 20px;display:flex;gap:16px;align-items:center;flex-wrap:wrap}
header.top b{font-size:18px;letter-spacing:.5px}header.top span{color:var(--dim);font-size:14px}
main{max-width:1050px;margin:0 auto;padding:24px 18px 60px}
h1{font-size:28px;margin:8px 0 6px}
p.lead{color:var(--dim);margin:0 0 18px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(310px,1fr));gap:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px 16px;display:block;color:var(--txt)}
.card:hover{border-color:var(--acc);text-decoration:none}
.card .n{font:600 13px ui-monospace,Consolas,monospace;color:var(--acc)}
.card .t{font-weight:600;margin:3px 0 8px}
.tag{display:inline-block;font-size:12px;padding:2px 8px;border:1px solid var(--line);border-radius:99px;color:var(--dim);margin-right:6px}
.btn{display:inline-block;background:var(--acc);color:#04202b;font-weight:600;padding:8px 14px;border-radius:8px;border:0;cursor:pointer;font-size:15px}
.btn.alt{background:transparent;color:var(--acc);border:1px solid var(--acc)}.btn:hover{text-decoration:none;filter:brightness(1.1)}
.row{display:flex;gap:10px;flex-wrap:wrap;margin:12px 0}
input.s{width:100%;max-width:460px;padding:10px 12px;border-radius:8px;border:1px solid var(--line);background:var(--card);color:var(--txt);font-size:16px;margin:6px 0 18px}
.tabs{display:flex;gap:6px;border-bottom:1px solid var(--line);margin:22px 0 0;flex-wrap:wrap}
.tabs button{background:none;border:0;color:var(--dim);padding:10px 14px;cursor:pointer;font-size:15px;border-bottom:2px solid transparent}
.tabs button.on{color:var(--txt);border-color:var(--acc)}
.pane{display:none;padding-top:14px}.pane.on{display:block}
pre{background:#0b0f14;border:1px solid var(--line);border-radius:10px;padding:14px;overflow:auto;white-space:pre-wrap;word-break:break-word;font:13.5px/1.5 ui-monospace,Consolas,monospace;margin:0}
.file{margin:0 0 20px}.file h3{font-size:15px;margin:0 0 6px;display:flex;gap:10px;align-items:center;flex-wrap:wrap}
.file h3 small{color:var(--dim);font-weight:400}
.note{background:var(--card);border-left:3px solid var(--acc2);padding:10px 14px;border-radius:6px;color:var(--dim);font-size:14.5px;margin:14px 0}
footer{border-top:1px solid var(--line);color:var(--dim);font-size:13px;padding:18px;text-align:center}
@media(max-width:600px){h1{font-size:23px}pre{font-size:12.5px}}
"""


def page(title, body, depth=0, desc=""):
    p = "../" * depth
    return (
        '<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">'
        '<meta name="viewport" content="width=device-width,initial-scale=1">'
        f"<title>{esc(title)}</title><meta name=\"description\" content=\"{esc(desc or title)}\">"
        f'<link rel="stylesheet" href="{p}style.css"></head><body>'
        f'<header class="top"><b><a href="{p}index.html" style="color:inherit">CN Lab Hub</a></b>'
        "<span>Computer Networks - all 23 experiments, exam ready</span></header>"
        f"<main>{body}</main>"
        "<footer>Free for students. Every experiment folder is self-contained: question, guide, "
        "code and the Packet Tracer / Wireshark file.</footer></body></html>"
    )


def main():
    exps = sorted(
        [d[len("Experiment_"):] for d in os.listdir(SRC) if d.startswith("Experiment_")], key=order
    )
    for d in glob.glob(os.path.join(ROOT, "Experiment_*")):
        shutil.rmtree(d)
    for sub in ("exp", "zips"):
        shutil.rmtree(os.path.join(ROOT, sub), ignore_errors=True)
        os.makedirs(os.path.join(ROOT, sub))
    open(os.path.join(ROOT, "style.css"), "w", encoding="utf-8").write(CSS)
    cards = []
    for n in exps:
        folder = f"Experiment_{n}"
        shutil.copytree(os.path.join(SRC, folder), os.path.join(ROOT, folder))
        files = sorted(os.listdir(os.path.join(ROOT, folder)))
        q = open(os.path.join(ROOT, folder, "Question.txt"), encoding="utf-8").read()
        g = open(os.path.join(ROOT, folder, "Guide.txt"), encoding="utf-8").read()
        title = q.splitlines()[0].strip()
        short = re.sub(r"^Experiment \S+:\s*", "", title)
        zp = os.path.join(ROOT, "zips", f"{folder}.zip")
        with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
            for f in files:
                z.write(os.path.join(ROOT, folder, f), f"{folder}/{f}")
        k = kind(files)
        cards.append((n, short, k))
        blocks = []
        for f in files:
            fp = f"../{folder}/{f}"
            ext = f.rsplit(".", 1)[-1].lower()
            if ext in ("java", "cpp", "txt") and f not in ("Guide.txt", "Question.txt"):
                txt = open(os.path.join(ROOT, folder, f), encoding="utf-8", errors="replace").read()
                blocks.append(
                    f'<div class="file"><h3>{esc(f)} <a class="btn alt" href="{fp}" download>Download</a></h3>'
                    f"<pre>{esc(txt)}</pre></div>"
                )
            elif ext in ("pkt", "pcapng"):
                what = "Open in Cisco Packet Tracer" if ext == "pkt" else "Open in Wireshark"
                blocks.append(
                    f'<div class="file"><h3>{esc(f)} <small>{what}</small> '
                    f'<a class="btn alt" href="{fp}" download>Download</a></h3></div>'
                )
        note = ""
        if k == "Packet Tracer":
            note = (
                '<div class="note">The .pkt file was made in Cisco Packet Tracer 9.0.0 - open it in '
                "Packet Tracer 9.0 or newer (older versions refuse it). Practise by building it "
                "yourself from the Guide, then compare with the .pkt.</div>"
            )
        body = f"""<p><a href="../index.html">&larr; All experiments</a></p>
<h1>{esc(title)}</h1><p><span class="tag">{k}</span></p>
<div class="row"><a class="btn" href="../zips/{folder}.zip">Download whole folder (.zip)</a>
<a class="btn alt" href="../{folder}/Guide.txt" download>Guide.txt</a>
<a class="btn alt" href="../{folder}/Question.txt" download>Question.txt</a></div>{note}
<div class="tabs"><button class="on" data-p="g">Guide</button><button data-p="q">Question</button><button data-p="c">Code / files</button></div>
<div class="pane on" id="g"><pre>{esc(g)}</pre></div>
<div class="pane" id="q"><pre>{esc(q)}</pre></div>
<div class="pane" id="c">{''.join(blocks) or '<p>No extra files.</p>'}</div>
<script>document.querySelectorAll('.tabs button').forEach(b=>b.onclick=()=>{{document.querySelectorAll('.tabs button,.pane').forEach(e=>e.classList.remove('on'));b.classList.add('on');document.getElementById(b.dataset.p).classList.add('on')}});</script>"""
        open(os.path.join(ROOT, "exp", f"{n}.html"), "w", encoding="utf-8").write(page(title, body, 1, short))
    with zipfile.ZipFile(os.path.join(ROOT, "zips", "All_Experiments.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        for n in exps:
            for f in os.listdir(os.path.join(ROOT, f"Experiment_{n}")):
                z.write(os.path.join(ROOT, f"Experiment_{n}", f), f"Experiment_{n}/{f}")
    cardhtml = "".join(
        f'<a class="card" href="exp/{n}.html" data-s="{esc((n + " " + t + " " + k).lower())}">'
        f'<div class="n">EXPERIMENT {n.upper()}</div><div class="t">{esc(t)}</div><span class="tag">{k}</span></a>'
        for n, t, k in cards
    )
    body = f"""<h1>CN Lab Hub</h1><p class="lead" style="font-size:18px;color:var(--txt)">Computer Networks lab - every experiment, exam ready</p>
<p class="lead">Pick an experiment. Each one has the question, a step-by-step guide with the exact commands, a plain-English explanation of the concept, viva questions with answers, the code and the Packet Tracer (.pkt) or Wireshark (.pcapng) file.</p>
<div class="row"><a class="btn" href="zips/All_Experiments.zip">Download everything (.zip)</a></div>
<input class="s" id="s" placeholder="Search: OSPF, CRC, UDP, VLAN, Hamming...">
<div class="grid" id="grid">{cardhtml}</div>
<script>document.getElementById('s').oninput=e=>{{const v=e.target.value.toLowerCase();document.querySelectorAll('#grid .card').forEach(c=>c.style.display=c.dataset.s.includes(v)?'':'none')}}</script>"""
    open(os.path.join(ROOT, "index.html"), "w", encoding="utf-8").write(
        page("CN Lab Hub - Computer Networks experiments, exam ready", body, 0)
    )
    open(os.path.join(ROOT, ".nojekyll"), "w").write("")
    print("built", len(exps), "experiments")


main()
