#pragma once
#include <Arduino.h>
// Generated from web/portal.css — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char PORTAL_CSS[] PROGMEM = R"webasset(
:root { --bg:#0f1419; --card:#1a2332; --fg:#e7ecf3; --muted:#8b9bb4; --acc:#3d9cf0; --ok:#3dd68c; --err:#f07178; }
  * { box-sizing:border-box; }
  body { margin:0; font:15px/1.45 system-ui,sans-serif; background:var(--bg); color:var(--fg);
    min-height:100vh; display:flex; align-items:flex-start; justify-content:center; padding:24px 16px; }
  .wrap { width:100%; max-width:420px; }
  h1 { font-size:1.25rem; margin:0 0 4px; }
  p { color:var(--muted); margin:0 0 20px; }
  .list { display:flex; flex-direction:column; gap:8px; margin-bottom:16px; }
  .net { background:var(--card); border:1px solid #2a3648; border-radius:10px; padding:12px 14px;
    cursor:pointer; display:flex; justify-content:space-between; align-items:center; }
  .net:hover, .net.sel { border-color:var(--acc); }
  .rssi { color:var(--muted); font-size:12px; }
  label { display:block; color:var(--muted); font-size:12px; margin-bottom:6px; }
  input { width:100%; padding:12px 14px; border-radius:10px; border:1px solid #2a3648;
    background:var(--card); color:var(--fg); font-size:15px; margin-bottom:14px; }
  input:focus { outline:none; border-color:var(--acc); }
  button { width:100%; padding:12px; border:0; border-radius:10px; background:var(--acc);
    color:#fff; font-weight:600; font-size:15px; cursor:pointer; }
  button:disabled { opacity:.5; cursor:default; }
  .msg { margin-top:14px; padding:12px; border-radius:10px; display:none; }
  .msg.ok { display:block; background:#143526; color:var(--ok); }
  .msg.err { display:block; background:#3a1c22; color:var(--err); }
  .foot-meta { display:flex; flex-wrap:wrap; align-items:center; justify-content:center; gap:8px 14px; margin-top:20px; }
  .ver { color:var(--muted); font-size:14px; font-variant-numeric:tabular-nums; }
  .gh { color:var(--muted); font-size:14px; text-align:center; text-decoration:none; word-break:break-all; line-height:1.35; }
  .gh:hover { color:var(--acc); }
  .spin { display:inline-block; width:14px; height:14px; border:2px solid #fff3; border-top-color:#fff;
    border-radius:50%; animation:s .7s linear infinite; vertical-align:-2px; margin-right:8px; }
  @keyframes s { to { transform:rotate(360deg); } }
)webasset";
