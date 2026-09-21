#pragma once
#include <Arduino.h>
// Generated from web/app.css — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char APP_CSS[] PROGMEM = R"webasset(
:root { --bg:#0b0e12; --panel:#141a22; --fg:#d7dde8; --muted:#7f8da3; --acc:#4da3ff; --line:#243041; --ok:#3dd68c; --err:#f07178; --lamp-off:#2a3340; --lamp-on:#f5c542; --lamp-glow:#f5c54288; }
* { box-sizing:border-box; }
body { margin:0; font:14px/1.4 ui-sans-serif,system-ui,sans-serif; background:var(--bg); color:var(--fg);
  height:100vh; display:grid; grid-template-rows:auto 1fr auto; }
header { display:flex; align-items:center; justify-content:space-between; gap:12px;
  padding:12px 16px; border-bottom:1px solid var(--line); background:var(--panel); position:relative; z-index:5; }
header h1 { margin:0; font-size:15px; font-weight:600; letter-spacing:.02em; }
header .meta { color:var(--muted); font-size:12px; }
.hdr-actions { display:flex; gap:8px; align-items:center; }

.lamps {
  margin:0; padding:12px; overflow:auto;
  display:grid; grid-template-columns:repeat(10, 1fr);
  gap:6px; align-content:start; background:#07090c;
}
.lamp {
  display:flex; flex-direction:column; align-items:center; gap:4px;
  padding:6px 2px; border:1px solid var(--line); border-radius:8px;
  background:var(--panel); user-select:none;
}
.lamp .bulb {
  width:16px; height:16px; border-radius:50%;
  background:var(--lamp-off); box-shadow:inset 0 0 0 1px #1a222e;
  transition:background .15s, box-shadow .15s;
}
.lamp.on .label { color:var(--fg); }
.lamp .label { font:10px/1 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace; color:var(--muted); }

footer { border-top:1px solid var(--line); background:var(--panel); padding:10px 12px; display:flex; flex-direction:column; gap:10px; }
.foot-meta { display:flex; flex-wrap:wrap; align-items:center; justify-content:center; gap:8px 14px; }
.ver { color:var(--muted); font-size:14px; font-variant-numeric:tabular-nums; }
.gh { color:var(--muted); font-size:14px; text-align:center; text-decoration:none; word-break:break-all; line-height:1.35; }
.gh:hover { color:var(--acc); }
.row { display:flex; gap:8px; flex-wrap:wrap; align-items:center; }
.cmd-form { display:flex; flex-direction:column; gap:8px; }
.cmd-label { color:var(--muted); font-size:12px; }
.cmd-form textarea {
  width:100%; min-height:140px; resize:vertical; box-sizing:border-box;
  font:12px/1.4 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;
  background:#0e141c; color:var(--fg); border:1px solid var(--line);
  border-radius:8px; padding:10px;
}
.cmd-status { color:var(--muted); font-size:12px; }
.cmd-status.ok { color:var(--ok); }
.cmd-status.err { color:var(--err); }
button { padding:10px 14px; border:0; border-radius:8px; background:var(--acc); color:#fff; font-weight:600; cursor:pointer; }
button:disabled { opacity:.45; cursor:not-allowed; }
button.ghost { background:transparent; border:1px solid var(--line); color:var(--fg); }
button.danger { background:transparent; border:1px solid var(--err); color:var(--err); padding:8px 12px; font-size:13px; }
.dot { display:inline-block; width:8px; height:8px; border-radius:50%; background:#555; margin-right:6px; }
.dot.on { background:var(--ok); }

.nav { position:relative; }
.nav-burger { display:none; }
.nav-menu { display:flex; gap:4px; align-items:center; }
.nav-menu button { background:transparent; border:0; color:var(--fg); font-weight:500; padding:8px 10px; border-radius:8px; }
.nav-menu button:hover { background:#1c2533; }
.nav-menu button.active { color:var(--acc); }

.overlay { display:none; position:fixed; inset:0; z-index:30; background:var(--bg); flex-direction:column; }
.overlay.open { display:flex; }
.overlay-bar { display:flex; align-items:center; justify-content:space-between; gap:12px;
  padding:12px 16px; border-bottom:1px solid var(--line); background:var(--panel); }
.overlay-bar h2 { margin:0; font-size:15px; font-weight:600; }
.overlay-body { flex:1; padding:16px; overflow:auto; display:flex; flex-direction:column; min-height:0; }
#drop { flex:1; border:2px dashed var(--line); border-radius:14px; display:flex; flex-direction:column;
  align-items:center; justify-content:center; gap:10px; text-align:center; color:var(--muted);
  padding:24px; transition:border-color .15s, background .15s; }
#drop.over { border-color:var(--acc); background:#132033; color:var(--fg); }
#drop strong { color:var(--fg); font-size:16px; }
#drop.busy { pointer-events:none; border-style:solid; border-color:var(--acc); }
.drop-idle, .drop-busy { display:flex; flex-direction:column; align-items:center; justify-content:center; gap:10px; width:100%; }
.drop-busy[hidden], .drop-idle[hidden] { display:none !important; }
.spinner {
  width:36px; height:36px; border:3px solid #2a3648; border-top-color:var(--acc);
  border-radius:50%; animation:spin .7s linear infinite;
}
@keyframes spin { to { transform:rotate(360deg); } }
.progress {
  width:min(320px, 80%); height:8px; border-radius:999px; background:#1c2533; overflow:hidden;
}
.progress-bar {
  height:100%; width:0%; background:var(--acc); border-radius:999px;
  transition:width .15s ease-out;
}
.progress-bar.indeterminate {
  width:40% !important; animation:indet 1.1s ease-in-out infinite;
}
@keyframes indet {
  0% { transform:translateX(-120%); }
  100% { transform:translateX(280%); }
}
#busyDetail { font-size:13px; color:var(--muted); }
#status { margin-top:12px; font-size:13px; color:var(--muted); min-height:1.2em; }
#status.ok { color:var(--ok); }
#status.err { color:var(--err); }
.net-list { display:flex; flex-direction:column; gap:8px; }
.net { display:flex; align-items:center; justify-content:space-between; gap:12px;
  padding:12px 14px; border:1px solid var(--line); border-radius:10px; background:var(--panel); }
.net .name { font-weight:500; }
.net .cur { color:var(--ok); font-size:12px; margin-left:8px; }
.empty { color:var(--muted); padding:24px 8px; text-align:center; }

@media (max-width: 767px) {
  .nav-burger { display:inline-flex; align-items:center; justify-content:center; }
  .nav-menu {
    display:none; position:absolute; right:0; top:calc(100% + 6px); min-width:220px;
    flex-direction:column; align-items:stretch; gap:0;
    background:var(--panel); border:1px solid var(--line); border-radius:10px; padding:6px; z-index:40;
    box-shadow:0 12px 40px #0008;
  }
  .nav-menu.open { display:flex; }
  .nav-menu button { display:block; width:100%; text-align:left; }
  .lamps { grid-template-columns:repeat(5, 1fr); }
}
)webasset";
