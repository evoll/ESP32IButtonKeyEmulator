#ifndef WEB_CONTENT_H
#define WEB_CONTENT_H

#include <Arduino.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>iButton Key Emulator</title>
<style>
:root{--primary:#1565C0;--primary-light:#E3F2FD;--success:#2E7D32;--success-light:#E8F5E9;--error:#C62828;--error-light:#FFEBEE;--warning:#E65100;--warning-light:#FFF3E0;--purple:#6A1B9A;--purple-light:#F3E5F5;--gray-50:#FAFAFA;--gray-100:#F5F5F5;--gray-200:#EEEEEE;--gray-300:#E0E0E0;--gray-400:#BDBDBD;--gray-500:#9E9E9E;--gray-600:#757575;--gray-700:#616161;--gray-800:#424242;--gray-900:#212121;--radius:12px;--shadow:0 1px 3px rgba(0,0,0,0.1),0 1px 2px rgba(0,0,0,0.06);--shadow-lg:0 4px 6px rgba(0,0,0,0.1),0 2px 4px rgba(0,0,0,0.06)}
*,*::before,*::after{box-sizing:border-box;margin:0;padding:0}
body{font-family:system-ui,-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif;background:var(--gray-50);color:var(--gray-900);line-height:1.5;-webkit-font-smoothing:antialiased}
.top-bar{background:var(--primary);color:white;padding:12px 16px;display:flex;align-items:center;gap:12px;position:sticky;top:0;z-index:100;box-shadow:0 2px 8px rgba(21,101,192,0.3)}
.top-bar h1{font-size:17px;font-weight:600;flex:1;letter-spacing:-0.3px}
.hamburger{background:none;border:none;color:white;font-size:24px;cursor:pointer;padding:4px;display:none;line-height:1;border-radius:6px}
.hamburger:hover{background:rgba(255,255,255,0.15)}
.nav{display:flex;gap:2px;background:var(--gray-100);padding:4px 8px;position:sticky;top:55px;z-index:99;overflow-x:auto;border-bottom:1px solid var(--gray-200)}
.nav a{text-decoration:none;color:var(--gray-600);padding:8px 14px;font-size:14px;font-weight:500;border-radius:8px;white-space:nowrap;transition:all 0.2s;cursor:pointer}
.nav a:hover,.nav a.active{background:white;color:var(--primary);box-shadow:var(--shadow)}
.container{max-width:800px;margin:0 auto;padding:20px 16px}
.page{display:none;animation:fadeIn 0.3s ease}
.page.active{display:block}
@keyframes fadeIn{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:translateY(0)}}
@keyframes spin{to{transform:rotate(360deg)}}
@keyframes ping{0%,100%{transform:scale(1);opacity:1}50%{transform:scale(1.5);opacity:0.5}}
@keyframes pulse{0%,100%{opacity:1}50%{opacity:0.5}}
.battery{display:flex;align-items:center;gap:4px;font-size:13px;font-weight:500;color:rgba(255,255,255,0.9);padding:2px 8px;border-radius:6px;background:rgba(255,255,255,0.1);white-space:nowrap}
.battery.low{color:#FFCDD2;background:rgba(198,40,40,0.3)}
.battery.medium{color:#FFE0B2;background:rgba(230,81,0,0.2)}
.battery.high{color:white;background:rgba(255,255,255,0.1)}
.battery-icon{font-size:16px;line-height:1}
.card{background:white;border-radius:var(--radius);box-shadow:var(--shadow);padding:24px;margin-bottom:16px}
.card-title{font-size:18px;font-weight:600;margin-bottom:16px;display:flex;align-items:center;gap:8px;color:var(--gray-900)}
.hero{text-align:center;padding:40px 16px}
.hero-icon{width:80px;height:80px;border-radius:50%;display:flex;align-items:center;justify-content:center;margin:0 auto 20px;font-size:36px}
.hero h2{font-size:24px;font-weight:700;margin-bottom:8px}
.hero p{color:var(--gray-500);font-size:15px;max-width:400px;margin:0 auto 24px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:12px;max-width:480px;margin:0 auto}
.grid-3{grid-template-columns:1fr 1fr 1fr}
.grid-item{background:white;border-radius:var(--radius);box-shadow:var(--shadow);padding:20px;text-align:center;text-decoration:none;color:inherit;transition:all 0.2s;border:1px solid var(--gray-200);cursor:pointer}
.grid-item:hover{transform:translateY(-2px);box-shadow:var(--shadow-lg)}
.grid-item .icon{font-size:32px;margin-bottom:8px}
.grid-item .label{font-size:14px;font-weight:600}
.grid-item .status{font-size:11px;color:var(--gray-500);margin-top:4px}
.icon-read{color:var(--primary)}
.icon-emulate{color:var(--success)}
.icon-write{color:var(--warning)}
.icon-library{color:var(--purple)}
.btn{display:inline-flex;align-items:center;justify-content:center;gap:8px;padding:10px 20px;border-radius:8px;font-size:14px;font-weight:500;border:none;cursor:pointer;transition:all 0.2s;text-decoration:none;line-height:1}
.btn:disabled{opacity:0.5;cursor:not-allowed}
.btn-primary{background:var(--primary);color:white}
.btn-primary:hover{background:#0D47A1}
.btn-success{background:var(--success);color:white}
.btn-success:hover{background:#1B5E20}
.btn-warning{background:var(--warning);color:white}
.btn-warning:hover{background:#BF360C}
.btn-error{background:var(--error);color:white}
.btn-error:hover{background:#B71C1C}
.btn-outline{background:transparent;color:var(--gray-700);border:1px solid var(--gray-300)}
.btn-outline:hover{background:var(--gray-100)}
.btn-ghost{background:transparent;color:var(--gray-600);border:none;padding:8px}
.btn-ghost:hover{background:var(--gray-100)}
.btn-sm{padding:6px 12px;font-size:13px}
.btn-lg{padding:14px 28px;font-size:16px}
.btn-full{width:100%}
.btn-icon{padding:8px;min-width:36px;height:36px}
.input{width:100%;padding:10px 14px;border:1px solid var(--gray-300);border-radius:8px;font-size:14px;outline:none;transition:border-color 0.2s;background:white}
.input:focus{border-color:var(--primary);box-shadow:0 0 0 3px var(--primary-light)}
.input-wrap{position:relative}
.badge{display:inline-flex;align-items:center;padding:2px 10px;border-radius:999px;font-size:12px;font-weight:500;border:1px solid var(--gray-200);background:white}
.badge-success{background:var(--success-light);color:var(--success);border-color:var(--success)}
.badge-error{background:var(--error-light);color:var(--error);border-color:var(--error)}
.indicator{display:flex;align-items:center;gap:8px;justify-content:center}
.indicator-dot{width:10px;height:10px;border-radius:50%;display:inline-block}
.indicator-dot.active{background:var(--success);animation:pulse 1.5s ease-in-out infinite}
.indicator-dot.inactive{background:var(--gray-400)}
.indicator-dot.error{background:var(--error)}
.status-bar{display:flex;align-items:center;justify-content:space-between;padding:10px 14px;border-radius:8px;font-size:13px;margin-bottom:12px}
.status-bar.success{background:var(--success-light);color:var(--success)}
.status-bar.warning{background:var(--warning-light);color:var(--warning)}
.status-bar.error{background:var(--error-light);color:var(--error)}
.status-bar.info{background:var(--primary-light);color:var(--primary)}
.empty-state{text-align:center;padding:48px 16px;color:var(--gray-500)}
.empty-state .icon{width:48px;height:48px;border-radius:50%;display:inline-flex;align-items:center;justify-content:center;background:var(--gray-100);margin-bottom:12px;font-size:24px}
.empty-state h3{font-size:16px;font-weight:600;color:var(--gray-700);margin-bottom:4px}
.empty-state p{font-size:14px;margin-bottom:16px}
.key-row{display:flex;align-items:center;justify-content:space-between;padding:12px 14px;border:1px solid var(--gray-200);border-radius:8px;margin-bottom:8px;background:white;transition:all 0.2s}
.key-row:hover{background:var(--gray-50)}
.key-row-info{flex:1;min-width:0}
.key-row-name{font-size:14px;font-weight:600;color:var(--gray-900);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.key-row-meta{font-size:12px;color:var(--gray-500);margin-top:2px}
.key-row-actions{display:flex;gap:6px;flex-shrink:0;margin-left:12px}
.info-grid{display:grid;gap:8px}
.info-row{display:flex;align-items:center;justify-content:space-between;padding:10px 14px;background:var(--gray-50);border-radius:8px;font-size:14px}
.info-row .label{color:var(--gray-500);font-weight:500}
.info-row .value{font-weight:500;font-family:monospace;font-size:13px;word-break:break-all;text-align:right;max-width:60%}
.spinner{width:48px;height:48px;border:4px solid var(--gray-200);border-top-color:var(--primary);border-radius:50%;animation:spin 0.8s linear infinite;margin:0 auto 16px}
.spinner-sm{width:20px;height:20px;border-width:2px}
.loading-state{text-align:center;padding:48px 16px}
.loading-state p{margin-top:12px;font-size:15px;color:var(--gray-600)}
.toast-container{position:fixed;top:16px;right:16px;z-index:999;display:flex;flex-direction:column;gap:8px;max-width:360px;width:calc(100% - 32px)}
.toast{display:flex;align-items:center;gap:10px;padding:12px 16px;border-radius:10px;box-shadow:0 4px 12px rgba(0,0,0,0.15);font-size:14px;animation:slideIn 0.3s ease;background:white;border-left:4px solid var(--gray-400)}
.toast.success{border-left-color:var(--success)}
.toast.error{border-left-color:var(--error)}
.toast.loading{border-left-color:var(--primary)}
.toast .toast-icon{font-size:18px;flex-shrink:0}
.toast .toast-close{background:none;border:none;font-size:18px;cursor:pointer;color:var(--gray-400);padding:0 0 0 8px;line-height:1}
@keyframes slideIn{from{opacity:0;transform:translateX(100%)}to{opacity:1;transform:translateX(0)}}
.progress-bar{display:flex;gap:6px;justify-content:center;padding:12px 0}
.progress-dot{width:8px;height:8px;border-radius:50%;background:var(--primary);animation:pulse 1s ease-in-out infinite}
.progress-dot:nth-child(2){animation-delay:0.2s}
.progress-dot:nth-child(3){animation-delay:0.4s}
.progress-dot:nth-child(4){animation-delay:0.6s}
.progress-dot:nth-child(5){animation-delay:0.8s}
.tag{display:inline-flex;align-items:center;gap:6px;padding:4px 12px;border-radius:999px;font-size:13px;font-weight:500;border:1px solid var(--gray-200)}
.modal-overlay{position:fixed;top:0;left:0;right:0;bottom:0;background:rgba(0,0,0,0.4);display:flex;align-items:center;justify-content:center;z-index:200;animation:fadeIn 0.2s ease}
.modal{background:white;border-radius:16px;padding:24px;max-width:400px;width:calc(100% - 32px);max-height:80vh;overflow-y:auto;box-shadow:0 8px 32px rgba(0,0,0,0.2)}
.modal h3{font-size:18px;font-weight:600;margin-bottom:16px}
.modal-actions{display:flex;gap:8px;margin-top:16px;justify-content:flex-end}
body.hide-battery #batteryIndicator{display:none!important}
body.hide-search .search-field{display:none!important}
body.hide-keyboard .keyboard-area{display:none!important}
.toggle{width:44px;height:24px;background:var(--gray-300);border-radius:12px;position:relative;cursor:pointer;transition:background 0.2s;flex-shrink:0}
.toggle.active{background:var(--primary)}
.toggle-knob{width:20px;height:20px;background:white;border-radius:50%;position:absolute;top:2px;left:2px;transition:transform 0.2s;box-shadow:0 1px 3px rgba(0,0,0,0.2)}
.toggle.active .toggle-knob{transform:translateX(20px)}
.settings-group{display:flex;flex-direction:column;gap:4px}
.settings-item{display:flex;align-items:center;justify-content:space-between;padding:14px;background:var(--gray-50);border-radius:10px;cursor:pointer;transition:background 0.2s;user-select:none}
.settings-item:hover{background:var(--gray-100)}
.settings-item-info{flex:1;min-width:0;margin-right:12px}
.settings-item-label{font-size:15px;font-weight:500;color:var(--gray-900)}
.settings-item-desc{font-size:12px;color:var(--gray-500);margin-top:2px}
.icon-settings{color:var(--gray-600)}
.keyboard-area{position:fixed;bottom:0;left:0;right:0;z-index:300;background:var(--gray-50);border-top:1px solid var(--gray-300);box-shadow:0 -4px 12px rgba(0,0,0,0.1);padding:8px 8px max(env(safe-area-inset-bottom,0px),8px);animation:slideUp 0.25s ease;max-height:45vh;overflow-y:auto}
.keyboard-area-hidden{display:none!important}
@keyframes slideUp{from{transform:translateY(100%)}to{transform:translateY(0)}}
.keyboard-row{display:flex;gap:4px;justify-content:center;margin-bottom:4px}
.keyboard-key{display:flex;align-items:center;justify-content:center;min-width:28px;height:40px;padding:0 6px;border-radius:6px;background:white;border:1px solid var(--gray-300);font-size:14px;font-weight:500;cursor:pointer;transition:all 0.1s;color:var(--gray-900);user-select:none;-webkit-tap-highlight-color:transparent;flex:1;max-width:48px}
.keyboard-key:active{background:var(--primary-light);border-color:var(--primary);transform:scale(0.95)}
.keyboard-key.special{background:var(--gray-100);color:var(--gray-700);font-size:12px;flex:1.5;max-width:72px}
.keyboard-key.special:active{background:var(--gray-200)}
.keyboard-key.lang{background:var(--primary-light);color:var(--primary);font-size:11px;flex:1.2;max-width:60px}
.keyboard-key.lang:active{background:var(--primary)}
.keyboard-key.close{background:var(--error-light);color:var(--error);flex:0.8;max-width:44px}
.keyboard-key.close:active{background:var(--error)}
.keyboard-key.space{flex:3;max-width:160px}
.keyboard-key.backspace{background:var(--warning-light);color:var(--warning);flex:1.2;max-width:60px}
.keyboard-key.backspace:active{background:var(--warning)}
.keyboard-key.num{background:var(--gray-50);font-size:13px}
.keyboard-key.num:active{background:var(--gray-200)}
.keyboard-key.empty{visibility:hidden}
@media(max-width:480px){.keyboard-key{height:36px;min-width:24px;font-size:13px;max-width:40px}.keyboard-key.special{font-size:11px;max-width:60px}.keyboard-key.space{max-width:120px}}
@media(max-width:480px){.grid{grid-template-columns:1fr 1fr;gap:8px}.grid-3{grid-template-columns:1fr 1fr 1fr}.container{padding:12px 12px}.card{padding:16px}.hero{padding:24px 12px}.hero h2{font-size:20px}.nav a{padding:6px 10px;font-size:13px}.hamburger{display:block}.nav.closed{display:none}.nav{flex-wrap:wrap}.key-row{flex-wrap:wrap;gap:8px}.key-row-actions{width:100%;justify-content:flex-end;margin-left:0}.info-row{flex-wrap:wrap;gap:4px}.info-row .value{max-width:100%;text-align:left}}

/* Reference layout: calm light canvas, centered content and subtle blue accents. */
:root{--primary:#3868e8;--primary-light:#e9efff;--success:#2e7d63;--error:#c74654;--warning:#d58a32;--purple:#6476ad;--gray-50:#f8f9fb;--gray-100:#f1f3f7;--gray-200:#e2e5ec;--gray-300:#d3d9e7;--gray-400:#aab3c7;--gray-500:#68789d;--gray-600:#566789;--gray-700:#34415c;--gray-800:#202a3b;--gray-900:#111827;--radius:17px;--shadow:0 1px 2px rgba(30,48,80,.035);--shadow-lg:0 12px 32px rgba(30,48,80,.10)}
body{background:#f8f9fb;color:#111827}
.top-bar{background:#fff;color:#161d2a;padding:14px max(18px,calc((100vw - 1120px)/2));box-shadow:none;border-bottom:1px solid #dce2ef}
.top-bar h1{font-size:19px;color:#161d2a}
.hamburger{color:#34415c}.battery{color:#657493;background:transparent}.battery.low{color:#c74654;background:transparent}.battery.medium{color:#b87925;background:transparent}.battery.high{color:#657493;background:transparent}
.nav{background:#fff;top:58px;border-bottom:1px solid #dce2ef;justify-content:center;gap:6px;padding:8px 14px}
.nav a{padding:9px 16px;color:#596987}.nav a:hover,.nav a.active{background:#edf1ff;color:#3868e8;box-shadow:none}
.container{max-width:1120px;padding:42px 24px 64px}
.page{min-height:calc(100vh - 190px)}
.card{border:1px solid #dce2ed;border-radius:18px;box-shadow:none;padding:26px;margin:0 auto 20px;max-width:760px}
.card-title{font-size:20px;font-weight:650}
.hero{padding:48px 20px 34px}.hero h2{font-size:30px;letter-spacing:-.7px}.hero p{color:#647493;font-size:16px;max-width:560px}
.grid{max-width:760px;gap:16px}.grid-item{border:1px solid #dce2ed;border-radius:16px;box-shadow:none;padding:24px}.grid-item:hover{transform:translateY(-2px);box-shadow:0 8px 24px rgba(48,76,130,.08)}
.btn{border-radius:11px;padding:12px 20px}.btn-primary{background:#3868e8}.btn-outline{border-color:#d3dced;background:#fafbfe;color:#182238}
.input{background:#f8f9fb;border-color:#d5dced;border-radius:12px;padding:12px 15px}.input:focus{border-color:#3868e8;box-shadow:0 0 0 3px #e6edff}
.empty-state{padding:54px 20px;color:#637395}.empty-state .icon{width:54px;height:54px;background:#e9edfb;color:#586b9b}.empty-state h3{color:#27334b}
.key-row{border-color:#e1e6f0;border-radius:12px;padding:14px}
.modal-overlay{background:rgba(26,35,55,.14);backdrop-filter:blur(7px);-webkit-backdrop-filter:blur(7px)}
.modal{border:1px solid #d9deea;border-radius:18px;box-shadow:0 18px 55px rgba(24,36,65,.14);padding:20px;max-width:500px}
.settings-group{gap:14px}.settings-item{background:#fff;border:1px solid #d7dfef;border-radius:16px;padding:18px 20px;min-height:88px}.settings-item:hover{background:#fbfcff}
.settings-item-label{font-size:16px}.settings-item-desc{font-size:14px;color:#68789d}
.toggle.active{background:#3868e8}
.keyboard-area{background:#f8f9fb;border-top:1px solid #d7deec;box-shadow:0 -8px 28px rgba(28,42,70,.06);padding:10px 10px max(env(safe-area-inset-bottom,0px),10px)}
.keyboard-key{background:#e8edfb;border:1px solid transparent;border-radius:12px;height:42px;max-width:54px}.keyboard-key.special{background:#e8edfb}.keyboard-key.lang{background:#dce6ff;color:#294fae}
@media(min-width:700px){#page-emulate .card,#page-write .card,#page-library .card{max-width:760px}.page#page-emulate,.page#page-write{padding-top:8px}}
@media(max-width:600px){.container{padding:22px 14px 52px}.top-bar{padding:12px 14px}.nav{justify-content:flex-start}.hero{padding:28px 8px}.hero h2{font-size:25px}.card{padding:18px}.settings-item{padding:14px;min-height:78px}}

/* Screenshot-matched page composition */
.reference-page{max-width:760px;margin:0 auto;padding:10px 0 34px}
.reference-heading{text-align:center;margin:36px 0 38px}
.reference-heading h2{font-size:30px;font-weight:700;letter-spacing:-.7px;color:#111827;margin-bottom:8px}
.reference-heading p{font-size:16px;color:#647493}
.reference-heading-left{text-align:left;margin:28px 0 0}
.reference-section-title{font-size:19px;font-weight:650;margin:0 0 18px;color:#172033}
.reference-section-title span{color:#3868e8;margin-right:4px}
.reference-panel{min-height:290px;border:1px solid #dfe3eb;border-radius:18px;background:#fff;padding:22px;display:flex;flex-direction:column;justify-content:center}
.reference-empty,.reference-library-empty{text-align:center;display:flex;flex-direction:column;align-items:center;justify-content:center;min-height:240px}
.reference-empty-icon{width:54px;height:54px;border-radius:50%;background:#e8edfb;color:#596b9b;display:flex;align-items:center;justify-content:center;font-size:27px;margin-bottom:14px}
.reference-empty h3,.reference-library-empty h3{font-size:16px;font-weight:600;color:#566789;margin-bottom:8px}
.reference-empty p,.reference-library-empty p{font-size:14px;color:#647493;margin-bottom:14px}
.reference-divider{display:flex;align-items:center;gap:12px;color:#7180a0;font-size:13px;margin:34px 0 24px}
.reference-divider:before,.reference-divider:after{content:"";height:1px;background:#d4dced;flex:1}
.reference-actions{text-align:center}.reference-actions .btn{min-width:250px;min-height:48px}
.write-page{padding-top:0}.reference-write-card{max-width:724px;margin:0 auto;background:#fff;border:1px solid #dfe3eb;border-radius:18px;padding:28px 42px 32px}
.reference-card-title{font-size:20px;font-weight:650;margin-bottom:30px}
.reference-write-hero{text-align:center;margin:0 auto 26px;max-width:490px}
.reference-write-icon{width:88px;height:88px;border-radius:50%;background:#e9efff;color:#3868e8;font-size:42px;display:flex;align-items:center;justify-content:center;margin:0 auto 18px}
.reference-write-hero h3{font-size:18px;font-weight:550;margin-bottom:18px}.reference-write-hero p{font-size:14px;color:#647493;line-height:1.55}
.reference-field-label{display:block;font-size:14px;font-weight:550;margin:12px 0 6px}
.reference-input-row{display:flex;gap:10px}.reference-input-row .input{flex:1}
.reference-library-empty{min-height:470px;padding:36px}
.settings-group{display:flex;flex-direction:column;gap:14px;max-width:550px;margin:0 auto}
.settings-item{display:flex;align-items:center;justify-content:space-between;gap:16px;background:#fff;border:1px solid #d7dfef;border-radius:16px;padding:18px 20px;min-height:88px;cursor:pointer}
.settings-item-info{flex:1}.settings-item-label{font-size:16px;font-weight:550;color:#172033}.settings-item-desc{font-size:14px;color:#68789d;margin-top:3px}
.toggle{width:36px;height:20px;border-radius:999px;background:#cbd2df;position:relative;flex-shrink:0}.toggle.active{background:#3868e8}.toggle-knob{position:absolute;width:16px;height:16px;border-radius:50%;background:#fff;top:2px;left:2px;transition:transform .15s}.toggle.active .toggle-knob{transform:translateX(16px)}
@media(max-width:600px){.reference-page{padding:0 4px 28px}.reference-heading{margin:24px 0 28px}.reference-heading h2{font-size:25px}.reference-write-card{padding:22px 18px}.reference-library-empty{min-height:360px}}

/* Compact responsive home layout; scrolling remains available without a visible page rail. */
html,body{scrollbar-width:none;-ms-overflow-style:none}
html::-webkit-scrollbar,body::-webkit-scrollbar{display:none;width:0;height:0}
.nav{flex-wrap:nowrap;overflow-x:auto;scrollbar-width:none}
.nav::-webkit-scrollbar{display:none}
.hero{padding:24px 16px 18px}
.hero-icon{width:58px;height:58px;font-size:28px;margin-bottom:12px}
.hero h2{font-size:25px;margin-bottom:5px}
.hero p{font-size:14px;margin-bottom:12px}
.hero #healthInfo{margin-bottom:0!important}
.grid{max-width:840px;grid-template-columns:repeat(6,minmax(0,1fr));gap:14px}
.grid-item{grid-column:span 2;min-height:112px;padding:18px 14px;display:flex;flex-direction:column;align-items:center;justify-content:center}
.grid-item:nth-child(4){grid-column:2/span 2}
.grid-item:nth-child(5){grid-column:4/span 2}
.grid-item .icon{font-size:28px;margin-bottom:5px}
.grid-item .status{font-size:12px}
.container{padding:18px 20px 28px}
.page{min-height:0}
@media(max-width:600px){
 .grid{grid-template-columns:repeat(2,minmax(0,1fr));gap:9px}
 .grid-item,.grid-item:nth-child(4),.grid-item:nth-child(5){grid-column:auto;min-height:100px;padding:15px 10px}
 .grid-item:last-child:nth-child(odd){grid-column:1/-1;max-width:calc(50% - 5px);width:100%;justify-self:center}
 .hero{padding:20px 8px 14px}
 .container{padding:14px 12px 24px}
}


/* Embedded-device interface aligned with the supplied reference screens. */
:root{--primary:#3868e8;--primary-light:#e9efff;--success:#159b70;--success-light:#dcf8ec;--error:#c74654;--warning:#d58a32;--purple:#6476ad;--gray-50:#f8f9fb;--gray-100:#f1f3f7;--gray-200:#e2e5ec;--gray-300:#d3d9e7;--gray-400:#aab3c7;--gray-500:#68789d;--gray-600:#566789;--gray-700:#34415c;--gray-800:#202a3b;--gray-900:#111827;--radius:17px}
html,body{min-height:100%;overflow-x:hidden}
body{background:#f8f9fb;color:#111827;font-family:Inter,system-ui,-apple-system,"Segoe UI",sans-serif}
.top-bar{height:60px;background:#fff;color:#161d2a;padding:0 clamp(16px,5vw,72px);display:flex;align-items:center;gap:10px;position:sticky;top:0;z-index:100;border-bottom:1px solid #dce2ef;box-shadow:none}
.brand-mark{width:36px;height:36px;display:inline-flex;align-items:center;justify-content:center;border-radius:11px;background:#3868e8;color:#fff;font-size:25px;font-weight:700;flex:0 0 auto}
.top-bar h1{font-size:18px;font-weight:650;letter-spacing:-.35px;color:#161d2a}
.hamburger{display:block;color:#34415c;border:0;background:transparent;font-size:22px}
.connection-indicator{font-size:12px;color:#159b70;margin-left:4px}
.battery{font-size:13px;color:#657493;background:transparent;padding:4px 8px}
.battery.high,.battery.medium,.battery.low{color:#657493;background:transparent}
.nav{position:sticky;top:60px;z-index:99;display:flex;justify-content:center;gap:6px;padding:8px 14px;background:rgba(255,255,255,.96);border-bottom:1px solid #dce2ef;backdrop-filter:blur(12px);overflow-x:auto;flex-wrap:nowrap;scrollbar-width:none}
.nav::-webkit-scrollbar{display:none}
.nav a{display:inline-flex;align-items:center;gap:7px;padding:9px 13px;border-radius:10px;color:#596987;font-size:13px;font-weight:550}
.nav a:hover,.nav a.active{background:#edf1ff;color:#3868e8;box-shadow:none}
.nav.closed{display:flex}
.container{max-width:1480px;margin:0 auto;padding:24px clamp(14px,4vw,56px) 48px}
.page{min-height:calc(100vh - 150px);animation:none}
.page.active{display:block}
#page-home{max-width:100%;padding:0}
#page-home .hero{position:relative;overflow:hidden;padding:clamp(48px,8vh,100px) 18px 64px;margin:0 calc(clamp(14px,4vw,56px)*-1) 28px;background-color:#fafbfe;background-image:radial-gradient(#d7e0f3 .8px,transparent .8px);background-size:24px 24px;text-align:center}
#page-home .hero-icon{width:42px;height:42px;border-radius:12px;background:#3868e8!important;color:white!important;font-size:23px;margin-bottom:28px}
#page-home .hero h2{font-size:clamp(32px,4vw,60px);line-height:1.12;letter-spacing:-1.6px;font-weight:750;margin:0 auto 18px;max-width:980px}
#page-home .hero p{font-size:clamp(15px,1.35vw,19px);line-height:1.6;color:#647493;max-width:660px;margin:0 auto 22px}
#page-home #healthInfo{margin:0 auto 0!important}
#page-home .tag{background:#fff;border:1px solid #d7dfef;color:#657493}
#page-home .grid{width:100%;max-width:1340px;grid-template-columns:repeat(5,minmax(0,1fr));gap:14px;margin:0 auto}
#page-home .grid-item{min-height:250px;padding:26px 24px;text-align:left;border:1px solid #e0e4ec;border-radius:18px;box-shadow:0 1px 2px rgba(30,48,80,.035);display:flex;flex-direction:column;align-items:flex-start;justify-content:flex-start;position:relative}
#page-home .grid-item:before{content:"Готово";position:absolute;right:22px;top:24px;border-radius:999px;background:#dcf8ec;color:#159b70;font-size:11px;font-weight:600;padding:4px 10px}
#page-home .grid-item .icon{width:44px;height:44px;border-radius:50%;background:#e9efff;display:flex;align-items:center;justify-content:center;font-size:22px;margin:0 0 34px}
#page-home .grid-item .label{font-size:19px;font-weight:650;margin-bottom:22px}
#page-home .grid-item .status{font-size:14px;line-height:1.65;color:#647493;margin-top:0}
#page-home>div:last-child{margin:0 calc(clamp(14px,4vw,56px)*-1)!important;padding:64px 16px 52px;background:#f1f4fa;border-top:1px solid #dce2ef}
#page-home>div:last-child>p{font-size:22px!important;font-weight:650;color:#111827!important;margin-bottom:20px!important}
#page-home>div:last-child .grid{max-width:560px;grid-template-columns:repeat(3,minmax(0,1fr));gap:12px}
#page-home>div:last-child .grid-item{min-height:0;padding:13px 10px;text-align:center;align-items:center;border-radius:999px;background:#fafbfe}
#page-home>div:last-child .grid-item:before{display:none}
#page-home>div:last-child .grid-item>div:first-child{font-size:14px!important}
.reference-page{max-width:760px;margin:0 auto;padding:10px 0 34px}
.reference-heading{margin:36px 0 38px}
.reference-heading h2{font-size:30px;font-weight:700;letter-spacing:-.7px}
.reference-heading p{font-size:16px;color:#647493}
.reference-heading-left{text-align:left;margin:28px 0 0}
.reference-section-title{font-size:19px;font-weight:650;margin:0 0 18px}
.reference-panel{min-height:290px;border:1px solid #dfe3eb;border-radius:18px;background:#fff;padding:22px}
.reference-empty-icon{background:#e8edfb;color:#596b9b}
.reference-library-empty{min-height:430px}
.reference-write-card{max-width:724px;padding:28px 42px 32px;border:1px solid #dfe3eb;border-radius:18px;background:#fff}
.reference-write-hero{margin-bottom:26px}
.reference-write-icon{width:88px;height:88px;background:#e9efff;color:#3868e8}
.card{border:1px solid #dce2ed;border-radius:18px;box-shadow:none;padding:26px;margin:0 auto 20px;max-width:760px;background:#fff}
.card-title{font-size:20px;font-weight:650}
.btn{border-radius:11px;padding:12px 20px}
.btn-primary{background:#3868e8}
.btn-outline{border-color:#d3dced;background:#fafbfe;color:#182238}
.input{background:#f8f9fb;border-color:#d5dced;border-radius:12px;padding:12px 15px}
.empty-state{color:#637395}
.modal-overlay{background:rgba(26,35,55,.14);backdrop-filter:blur(7px);-webkit-backdrop-filter:blur(7px)}
.modal{border:1px solid #d9deea;border-radius:18px;box-shadow:0 18px 55px rgba(24,36,65,.14);padding:20px;max-width:500px}
.settings-group{gap:14px;max-width:550px;margin:0 auto}
.settings-item{background:#fff;border:1px solid #d7dfef;border-radius:16px;padding:18px 20px;min-height:88px}
.settings-item-label{font-size:16px}.settings-item-desc{font-size:14px;color:#68789d}
.toggle.active{background:#3868e8}
.keyboard-area{background:#f8f9fb;border-top:1px solid #d7deec;box-shadow:0 -8px 28px rgba(28,42,70,.06)}
.keyboard-key{background:#e8edfb;border:1px solid transparent;border-radius:12px;height:42px;max-width:54px}
.toast-container{top:72px}
@media(max-width:1050px){#page-home .grid{grid-template-columns:repeat(3,minmax(0,1fr))}#page-home .grid-item{min-height:220px}}
@media(max-width:700px){
 .nav.closed{display:none}
 .top-bar{height:56px;padding:0 12px}.top-bar h1{font-size:16px}
 .nav{top:56px;justify-content:flex-start;padding:7px 8px}
 .nav a{font-size:0;padding:10px 12px;min-width:42px;justify-content:center}
 .nav a:before{font-size:19px}
 .nav a[data-page="home"]:before{content:"⌂"}.nav a[data-page="read"]:before{content:"⌕"}.nav a[data-page="emulate"]:before{content:"▶"}.nav a[data-page="write"]:before{content:"✎"}.nav a[data-page="library"]:before{content:"▤"}.nav a[data-page="settings"]:before{content:"⚙"}
 .container{padding:18px 12px 34px}
 #page-home .hero{padding:48px 14px 42px}
 #page-home .hero h2{font-size:34px}
 #page-home .grid{grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}
 #page-home .grid-item{min-height:190px;padding:18px 14px}
 #page-home .grid-item .label{font-size:16px;margin-bottom:12px}
 #page-home .grid-item .icon{margin-bottom:22px}
 #page-home .grid-item:before{right:12px;top:14px;font-size:9px}
 #page-home>div:last-child{padding:38px 12px}
 #page-home>div:last-child .grid{grid-template-columns:repeat(3,minmax(0,1fr))}
 .reference-heading h2{font-size:26px}
 .reference-write-card{padding:20px 16px}
 .reference-library-empty{min-height:300px}
 .key-row{flex-wrap:wrap;gap:8px}.key-row-actions{width:100%;justify-content:flex-end;margin-left:0}
 .settings-item{padding:14px;min-height:78px}
}


/* Page titles and explanatory copy used in the reference application. */
#page-read:before,#page-write:before{display:block;max-width:760px;margin:0 auto 8px;font-size:30px;font-weight:700;letter-spacing:-.7px;color:#111827}
#page-read:before{content:"Чтение ключа"}
#page-write:before{content:"Запись ключа"}
#page-read:after,#page-write:after{display:block;max-width:760px;margin:0 auto 28px;color:#647493;font-size:16px;line-height:1.55}
#page-read:after{content:"Подключите iButton-ключ к контактам 1-Wire — устройство автоматически определит протокол и считает ID. Результат можно сохранить в библиотеку."}
#page-write:after{content:"Скопируйте ID считанного ключа на чистую перезаписываемую таблетку iButton."}
#page-read .card,#page-write .reference-write-card{margin-left:auto;margin-right:auto}
@media(max-width:700px){#page-read:before,#page-write:before{font-size:26px}#page-read:after,#page-write:after{font-size:14px}}


#page-read:after,#page-write:after{display:none}
#page-read .card:before,#page-write .reference-write-card:before{display:block;color:#647493;font-size:14px;line-height:1.55;margin:0 auto 22px;max-width:620px}
#page-read .card:before{content:"Подключите iButton-ключ к контактам 1-Wire — устройство автоматически определит протокол и считает ID. Результат можно сохранить в библиотеку."}
#page-write .reference-write-card:before{content:"Скопируйте ID считанного ключа на чистую перезаписываемую таблетку iButton."}


/* Header hamburger is a persistent Home shortcut; page-link row is intentionally removed. */
.nav,#mainNav{display:none!important}
.hamburger{display:inline-flex!important;align-items:center;justify-content:center;width:38px;height:38px;border-radius:10px;background:#edf1ff;color:#3868e8;flex:0 0 auto}
.top-bar{gap:12px}
#page-home .grid{display:grid!important;grid-template-columns:repeat(5,minmax(0,1fr))!important;grid-auto-flow:row!important;align-items:stretch;width:100%;max-width:1480px;margin:0 auto;gap:14px}
#page-home .grid>.grid-item{width:auto!important;min-width:0!important;max-width:none!important;margin:0!important;float:none!important;grid-column:auto!important}
@media(max-width:1100px){#page-home .grid{grid-template-columns:repeat(3,minmax(0,1fr))!important}}
@media(max-width:680px){#page-home .grid{grid-template-columns:repeat(2,minmax(0,1fr))!important}}
@media(max-width:420px){#page-home .grid{grid-template-columns:1fr!important}}
</style>
</head>
<body>
<div class="top-bar">
  <button class="hamburger" onclick="showPage(&#39;home&#39;)" id="hamburgerBtn" aria-label="На главную" title="На главную">&#9776;</button>
  <span class="brand-mark" aria-hidden="true">✧</span>
  <h1>iButton Key Emulator</h1>
  <span id="batteryIndicator" class="battery"><span class="battery-icon">&#128267;</span>--%</span>
  <span id="connectionStatus" class="connection-indicator" title="Состояние подключения">&#9679;</span>
</div>


<div class="container">
<div id="page-home" class="page active"></div>
<div id="page-read" class="page"></div>
<div id="page-emulate" class="page"></div>
<div id="page-write" class="page"></div>
<div id="page-library" class="page"></div>
<div id="page-settings" class="page"></div>
</div>

<div class="toast-container" id="toastContainer"></div>
<div id="emulateLibraryModal" style="display:none"></div>

<div class="keyboard-area keyboard-area-hidden" id="keyboardArea">
  <div id="keyboardRows"></div>
</div>

<script>
const API={base:'/api',async get(path){const r=await fetch(this.base+path);if(!r.ok){const e=await r.json().catch(()=>({}));throw new Error(e.error||'Ошибка запроса')}return r.json()},async post(path,body){const r=await fetch(this.base+path,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});if(!r.ok){const e=await r.json().catch(()=>({}));throw new Error(e.error||'Ошибка запроса')}return r.json()},async del(path){const r=await fetch(this.base+path,{method:'DELETE'});if(!r.ok){const e=await r.json().catch(()=>({}));throw new Error(e.error||'Ошибка запроса')}return r.json()}};
let uiLanguage=localStorage.getItem('ibutton-language')||'ru';
const state={currentPage:'home',keys:[],recentKeys:[],readResult:null,emulationActive:false,emulatedKey:null,writeState:'idle',writeKeyId:'',writeProtocol:null,blankTypes:[],selectedBlank:'',verifyResult:null};

function toast(msg,type){const c=document.getElementById('toastContainer');const t=document.createElement('div');t.className='toast '+type;let icon='';if(type==='success')icon='&#10003;';else if(type==='error')icon='&#10007;';else icon='&#8635;';t.innerHTML='<span class="toast-icon">'+icon+'</span><span>'+msg+'</span><button class="toast-close" onclick="this.parentElement.remove()">&times;</button>';c.appendChild(t);setTimeout(()=>{if(t.parentElement)t.remove()},type==='loading'?999999:3000);return t}
function toastSuccess(m){toast(m,'success')}
function toastError(m){toast(m,'error')}
function toastLoading(m){return toast(m,'loading')}
function toastDone(id){if(id){id.querySelector('.toast-icon').innerHTML='&#10003;';id.className='toast success';setTimeout(()=>{if(id.parentElement)id.remove()},2000)}}

function setLanguage(lang){uiLanguage=lang==='en'?'en':'ru';localStorage.setItem('ibutton-language',uiLanguage);renderSettings();applyWebLanguage();toastSuccess(uiLanguage==='ru'?'Язык интерфейса сохранён':'Interface language saved');}

const WEB_I18N={
'Главная':'Home','Чтение':'Read','Эмуляция':'Emulate','Запись':'Write','Настройки':'Settings','Библиотека':'Library',
'Режим эмуляции':'Emulation','Выберите ключ для эмуляции':'Select a key to emulate','Последние считанные ключи':'Recently read keys',
'Нет недавних ключей':'No recently read keys','Нет последних считанных ключей':'No recently read keys',
'Считайте ключ на странице чтения, и он появится здесь':'Read a key on the Read page and it will appear here',
'Перейти к чтению':'Go to Read','Выбрать из библиотеки':'Choose from library','Библиотека ключей':'Key library',
'Все сохранённые ключи. Ищите по названию, удаляйте или выбирайте ключ для эмуляции.':'All saved keys. Search by name, delete or select a key to emulate.',
'Библиотека пуста':'Library is empty','Сохраните ключ после чтения, и он появится здесь':'Save a key after reading and it will appear here',
'Поиск по названию...':'Search by name...','Запись iButton-ключа':'Write iButton key','Введите ID ключа для записи':'Enter the key ID to write',
'Введите ID считанного ключа вручную или используйте ID со страницы чтения.':'Enter a read key ID manually or use the ID from the Read page.',
'Поддерживаются форматы DS1990A, Cyfral и Metakom.':'DS1990A, Cyfral and Metakom formats are supported.',
'Тип болванки':'Blank type','Записать на таблетку':'Write to key','Сохранить':'Save','На запись':'Write',
'Ожидание ключа...':'Waiting for key...','Поднесите ключ к считывателю DS9092':'Place a key on the DS9092 reader',
'Сначала считайте ключ':'Read a key first','Ключ готов к записи':'Key ready to write','Ключ из библиотеки':'Key from library',
'Вставьте чистую таблетку в DS9092':'Insert a blank key into DS9092','Или выберите ключ из библиотеки':'Or choose a key from the library',
'Настройки':'Settings','Управляйте отображением элементов интерфейса':'Customize interface elements',
'Язык интерфейса':'Interface language','Индикатор батареи':'Battery indicator','Строка поиска':'Search field',
'Экранная клавиатура':'On-screen keyboard','Показывать заряд в верхней панели':'Show battery level in the top bar',
'Показывать поиск в модальных окнах':'Show search in library dialogs','Показывать виртуальную клавиатуру':'Show the virtual keyboard',
'Показать заряд батареи':'Show battery level','Загрузка библиотеки...':'Loading library...','Загрузка последних ключей...':'Loading recent keys...',
'Загрузка...':'Loading...','Ошибка загрузки':'Loading error','Повторить':'Retry','Удалить':'Delete','Выбрать':'Select',
'Отмена':'Cancel','Закрыть':'Close','Подтвердить':'Confirm','Ключ':'Key','Протокол':'Protocol','ID ключа':'Key ID',
'Считать ключ':'Read key','Остановить':'Stop','Активна':'Active','Не активна':'Inactive','Подключено':'Connected','Нет подключения':'Disconnected'
};
const webOriginalText=new WeakMap(),webOriginalAttributes=new WeakMap();
function applyWebLanguage(root=document.body){
 const en=uiLanguage==='en';document.documentElement.lang=en?'en':'ru';
 const walk=document.createTreeWalker(root,NodeFilter.SHOW_TEXT);let n;
 while((n=walk.nextNode())){if(!webOriginalText.has(n))webOriginalText.set(n,n.nodeValue);const original=webOriginalText.get(n),trimmed=original.trim(),translated=en?(WEB_I18N[trimmed]||trimmed):trimmed;if(trimmed)n.nodeValue=original.replace(trimmed,translated);}
 root.querySelectorAll('input[placeholder],textarea[placeholder],button[title],[aria-label]').forEach(el=>{
  for(const attr of ['placeholder','title','aria-label']){if(!webOriginalAttributes.has(el))webOriginalAttributes.set(el,{});const saved=webOriginalAttributes.get(el);if(saved[attr]===undefined)saved[attr]=el.getAttribute(attr);const original=saved[attr];if(original)el.setAttribute(attr,en?(WEB_I18N[original]||original):original);}
 });
}
const webLanguageObserver=new MutationObserver(records=>{for(const r of records){if(r.type==='childList')r.addedNodes.forEach(n=>{if(n.nodeType===Node.ELEMENT_NODE)applyWebLanguage(n);else if(n.nodeType===Node.TEXT_NODE){const raw=n.nodeValue.trim();if(uiLanguage==='en'&&WEB_I18N[raw])n.nodeValue=n.nodeValue.replace(raw,WEB_I18N[raw]);}});}});
webLanguageObserver.observe(document.body,{childList:true,subtree:true});
function toggleNav(){showPage('home')}

function showPage(name){document.querySelectorAll('.page').forEach(p=>p.classList.remove('active'));const page=document.getElementById('page-'+name);if(page)page.classList.add('active');state.currentPage=name;if(name==='home')renderHome();else if(name==='read')renderRead();else if(name==='emulate')renderEmulate();else if(name==='write')renderWrite();else if(name==='library')renderLibrary();else if(name==='settings')renderSettings();window.scrollTo({top:0,behavior:'instant'})}

// ─── Home ──────────────────────────────────────────────────────────
function renderHome(){const el=document.getElementById('page-home');const en=uiLanguage==='en';el.innerHTML=`
<div class="hero">
  <div class="hero-icon" style="background:var(--primary-light);color:var(--primary)">✧</div>
  <h2>${en?'Universal iButton tool':'Универсальный инструмент'}<br><span style="color:var(--primary)">${en?'for iButton keys':'для работы с iButton'}</span></h2>
  <p>${en?'Read, emulate and copy DS1990A, Cyfral and Metakom keys through the ESP32 web interface.':'Читайте, эмулируйте и копируйте ключи форматов DS1990A, Cyfral и Metakom через веб-интерфейс на ESP32.'}</p>
  <div style="display:flex;gap:8px;justify-content:center;flex-wrap:wrap" id="healthInfo">
    <span class="tag"><span class="indicator-dot" id="healthDot" style="background:var(--gray-400)"></span> <span id="healthLabel">${en?'Checking connection...':'Проверка подключения...'}</span></span>
  </div>
</div>
<div class="grid">
  <a class="grid-item" onclick="showPage('read')"><div class="icon icon-read">&#128273;</div><div class="label">${en?'Read':'Чтение'}</div><div class="status">${en?'Connect an iButton key to 1-Wire contacts. The device detects its protocol and reads the ID.':'Подключите iButton-ключ к контактам 1-Wire — устройство автоматически определит протокол и считает ID.'}</div></a>
  <a class="grid-item" onclick="showPage('emulate')"><div class="icon icon-emulate">&#128225;</div><div class="label">${en?'Emulate':'Эмуляция'}</div><div class="status">${en?'Select a key from the library and emulate it on 1-Wire contacts.':'Выберите ключ из библиотеки и эмулируйте его на контактах 1-Wire для открытия считывателя.'}</div></a>
  <a class="grid-item" onclick="showPage('write')"><div class="icon icon-write">&#9998;</div><div class="label">${en?'Write':'Запись'}</div><div class="status">${en?'Copy the ID of a read key to a rewritable iButton token.':'Скопируйте ID считанного ключа на чистую перезаписываемую таблетку iButton.'}</div></a>
  <a class="grid-item" onclick="showPage('library')"><div class="icon icon-library">&#9776;</div><div class="label">${en?'Library':'Библиотека'}</div><div class="status">${en?'Store read keys with names, search and manage your collection.':'Храните считанные ключи с названиями, ищите по имени и управляйте коллекцией.'}</div></a>
  <a class="grid-item" onclick="showPage('settings')"><div class="icon icon-settings">&#9881;</div><div class="label">${en?'Settings':'Настройки'}</div><div class="status">${en?'Manage the battery indicator, search field and on-screen keyboard.':'Управляйте отображением индикатора батареи, строки поиска и экранной клавиатуры.'}</div></a>
</div>
<div style="margin-top:0;text-align:center">
  <p>${en?'Supported formats':'Поддерживаемые форматы'}</p>
  <div class="grid grid-3">
    <div class="grid-item"><div>DS1990A (Dallas)</div></div>
    <div class="grid-item"><div>Cyfral (DC)</div></div>
    <div class="grid-item"><div>Metakom (TM)</div></div>
  </div>
</div>`;fetchHealth()}

async function fetchHealth(){try{const h=await API.get('/health');const connected=h.database==='connected';const dot=document.getElementById('healthDot');if(dot){dot.style.background=connected?'var(--success)':'var(--gray-500)';dot.title='WiFi: подключён | Хранилище: '+h.database}const label=document.getElementById('healthLabel');if(label){label.textContent=uiLanguage==='en'?(connected?'Device connected':'Storage unavailable'):(connected?'Устройство подключено':'Хранилище недоступно')}const status=document.getElementById('connectionStatus');if(status){status.style.color=connected?'var(--success)':'var(--gray-500)';status.title='IP: '+h.ip}}catch(e){const label=document.getElementById('healthLabel');if(label)label.textContent=uiLanguage==='en'?'Connection unavailable':'Нет соединения';console.error(e)}}

async function updateBattery(){try{const b=await API.get('/battery');const el=document.getElementById('batteryIndicator');if(el){const p=b.percentage;const icon=p>50?'&#128267;':p>20?'&#128267;':'&#128267;';el.innerHTML='<span class="battery-icon">'+icon+'</span>'+p+'%';el.className='battery'+(p<=20?' low':p<=50?' medium':' high');el.title='Заряд батареи: '+p+'%'}}catch(e){const el=document.getElementById('batteryIndicator');if(el){el.innerHTML='<span class="battery-icon">&#128267;</span>--%';el.className='battery'}}}

// ─── Read ──────────────────────────────────────────────────────────
function renderRead(){const el=document.getElementById('page-read');if(!state.readResult){el.innerHTML=`
<div class="card">
  <div class="card-title">&#128273; Чтение iButton-ключа</div>
  <div class="loading-state" id="readWaiting">
    <div style="width:80px;height:80px;border-radius:50%;background:var(--primary-light);display:flex;align-items:center;justify-content:center;margin:0 auto 16px;font-size:36px;color:var(--primary)">&#128273;</div>
    <p style="font-size:17px;font-weight:500;margin-bottom:4px">Поднесите iButton-ключ к контактам 1-Wire</p>
    <p style="font-size:14px;color:var(--gray-500);margin-bottom:20px">Устройство автоматически определит протокол и считает ID</p>
    <button class="btn btn-primary btn-lg" onclick="startRead()">&#8635; Начать чтение</button>
  </div>
</div>`}else{renderReadResult()}}

async function startRead(){const el=document.getElementById('page-read');el.innerHTML=`
<div class="card">
  <div class="card-title">&#128273; Чтение iButton-ключа</div>
  <div class="loading-state">
    <div class="spinner"></div>
    <p style="font-size:17px;font-weight:500">Определение протокола...</p>
    <p style="font-size:14px;color:var(--gray-500)">Анализируем сигнал с контактов 1-Wire</p>
  </div>
</div>`;try{const result=await API.get('/read');state.readResult=result;renderReadResult();if(result.valid){toastSuccess('Определён протокол: '+protocolLabel(result.protocol))}else{toastError('Ключ не обнаружен')}}catch(e){state.readResult=null;el.innerHTML=`<div class="card"><div class="card-title">&#128273; Чтение iButton-ключа</div><div class="loading-state"><p style="font-size:17px;font-weight:500;color:var(--error)">Ошибка чтения</p><p style="font-size:14px;color:var(--gray-500);margin-bottom:16px">${e.message}</p><button class="btn btn-primary" onclick="showPage('read')">&#8635; Повторить</button></div></div>`}}

function renderReadResult(){if(!state.readResult)return renderRead();const el=document.getElementById('page-read');const r=state.readResult;if(!r.valid){el.innerHTML=`<div class="card"><div class="card-title">&#128273; Чтение iButton-ключа</div><div class="loading-state"><p style="font-size:17px;font-weight:500">Ключ не обнаружен</p><p style="font-size:14px;color:var(--gray-500);margin-bottom:16px">Поднесите ключ к считывателю DS9092</p><button class="btn btn-primary" onclick="startRead()">&#8635; Повторить</button></div></div>`;return}
el.innerHTML=`
<div class="card">
  <div class="card-title">&#128273; Чтение iButton-ключа</div>
  <div style="text-align:center;margin-bottom:20px">
    <div style="width:64px;height:64px;border-radius:50%;background:var(--success-light);display:inline-flex;align-items:center;justify-content:center;font-size:28px;color:var(--success);margin-bottom:12px">&#128273;</div>
    <p style="font-size:17px;font-weight:600;color:var(--success)">Ключ обнаружен</p>
    <p style="font-size:13px;color:var(--gray-500)">Протокол определён автоматически</p>
  </div>
  <div class="info-grid">
    <div class="info-row"><span class="label">Протокол</span><span class="value"><span class="tag">${protocolIcon(r.protocol)} ${protocolLabel(r.protocol)}</span></span></div>
    <div class="info-row"><span class="label">ID ключа</span><span class="value" style="font-size:15px;letter-spacing:1px">${r.id_str||r.id_hex||'—'}</span></div>
    <div class="info-row"><span class="label">Формат</span><span class="value">${(r.id_hex?r.id_hex.length:(r.id_str?r.id_str.replace(/:/g,'').length:0))} hex-символов</span></div>
  </div>
  <div style="margin-top:16px">
    <label style="font-size:14px;font-weight:500;display:block;margin-bottom:6px">Название ключа</label>
    <div class="input-wrap"><input class="input" id="saveKeyName" placeholder="Например: Ключ от подъезда"></div>
    <div style="display:flex;gap:8px;margin-top:12px">
      <button class="btn btn-primary" style="flex:1" onclick="saveReadKey()">&#128190; Сохранить</button>
      <button class="btn btn-warning" style="flex:1" onclick="sendReadToWrite()">&#9998; На запись</button>
      <button class="btn btn-outline" onclick="state.readResult=null;renderRead()">&#8635;</button>
    </div>
  </div>
</div>`}

async function saveReadKey(){const name=document.getElementById('saveKeyName')?.value?.trim();if(!name){toastError('Укажите название ключа');return}const r=state.readResult;if(!r||!r.valid){toastError('Нет данных ключа');return}const id=toastLoading('Сохраняем ключ...');try{const protocolNames={1:'DS1990A',2:'Cyfral',3:'Metakom'};const proto=r.protocol;const protoStr=typeof proto==='number'?(protocolNames[proto]||'DS1990A'):proto;const keyId=r.id_hex||(r.id_str?r.id_str.replace(/:/g,''):'');await API.post('/keys',{name,protocol:protoStr,keyId});toastDone(id);toastSuccess('Ключ сохранён в библиотеку');state.readResult=null;renderRead()}catch(e){toastError(e.message)}}

function sendReadToWrite(){const r=state.readResult;if(!r||!r.valid){toastError('Нет данных ключа');return}const protocolNames={1:'DS1990A',2:'Cyfral',3:'Metakom'};const proto=r.protocol;const protoStr=typeof proto==='number'?(protocolNames[proto]||'DS1990A'):proto;const keyId=r.id_hex||(r.id_str?r.id_str.replace(/:/g,''):'');state.writeKeyId=keyId;state.writeProtocol=protoStr;showPage('write')}

// ─── Library ────────────────────────────────────────────────────────
async function renderLibrary(){const el=document.getElementById('page-library');el.innerHTML=`<div class="loading-state"><div class="spinner"></div><p>Загрузка библиотеки...</p></div>`;try{state.keys=await API.get('/keys');renderLibraryList()}catch(e){el.innerHTML=`<div class="card"><div class="empty-state"><div class="icon">&#9776;</div><h3>Ошибка загрузки</h3><p>${e.message}</p><button class="btn btn-primary" onclick="renderLibrary()">Повторить</button></div></div>`}}

function renderLibraryList(){const el=document.getElementById('page-library');const keys=state.keys;const en=uiLanguage==='en';if(!keys||keys.length===0){el.innerHTML=`
<section class="reference-page library-page"><header class="reference-heading reference-heading-left"><h2>${en?'Key library':'Библиотека ключей'}</h2><p>${en?'All saved keys. Search by name, delete or select a key for emulation.':'Все сохранённые ключи. Ищите по названию, удаляйте или выбирайте ключ для эмуляции.'}</p></header>
<div class="reference-library-empty"><div class="reference-empty-icon">▤</div><h3>${en?'Library is empty':'Библиотека пуста'}</h3><p>${en?'Save a key after reading and it will appear here':'Сохраните ключ после чтения, и он появится здесь'}</p><button class="btn btn-outline" onclick="showPage('read')">${en?'Go to Read':'Перейти к чтению'}</button></div></section>`;return}
let html=`<section class="reference-page library-page"><header class="reference-heading reference-heading-left"><h2>${en?'Key library':'Библиотека ключей'}</h2><p>${en?'All saved keys. Search by name, delete or select a key for emulation.':'Все сохранённые ключи. Ищите по названию, удаляйте или выбирайте ключ для эмуляции.'}</p></header>
<div class="card"><div class="card-title">▤ ${en?'Key library':'Библиотека ключей'} <span style="font-size:13px;font-weight:400;color:var(--gray-500);margin-left:auto">${keys.length}</span></div>
<div class="input-wrap search-field" style="margin-bottom:12px"><input class="input" id="libSearch" placeholder="${en?'Search by name...':'Поиск по названию...'}" oninput="filterLibrary()"></div><div id="libList">`;
keys.forEach((k,i)=>{html+=keyRowHtml(k,i)});html+=`</div></div></section>`;el.innerHTML=html}
function keyRowHtml(k,i){const protoLabel={DS1990A:'DS1990A (Dallas)',Cyfral:'Cyfral (DC)',Metakom:'Metakom (TM)'}[k.protocol]||k.protocol;const iconHtml=protocolIcon(k.protocol);const date=k.createdAt?new Date(k.createdAt).toLocaleDateString('ru-RU',{day:'numeric',month:'long',year:'numeric',hour:'2-digit',minute:'2-digit'}):'—';return`<div class="key-row" data-idx="${i}" data-name="${(k.name||'').toLowerCase()}">
<div class="key-row-info">
  <div class="key-row-name">${iconHtml} ${k.name||'Без названия'}</div>
  <div class="key-row-meta">${protoLabel} &middot; <code style="font-family:monospace;font-size:11px">${k.keyId||''}</code> &middot; ${date}</div>
</div>
<div class="key-row-actions">
  <button class="btn btn-sm btn-primary" onclick="emulateKey(${i})">&#9654; Эмуляция</button>
  <button class="btn btn-sm btn-warning" onclick="libraryWriteKey(${i})">&#9998; Записать</button>
  <button class="btn btn-sm btn-outline" style="color:var(--error)" onclick="deleteKey(${i})">&#128465;</button>
</div>
</div>`}

function filterLibrary(){const q=document.getElementById('libSearch')?.value?.toLowerCase()||'';document.querySelectorAll('.key-row').forEach(row=>{const name=row.dataset.name||'';row.style.display=(!q||name.includes(q))?'flex':'none'})}

async function deleteKey(idx){if(!confirm('Удалить ключ?'))return;const keys=state.keys;if(!keys||!keys[idx])return;const id=keys[idx].id;const lid=toastLoading('Удаляем ключ...');try{await API.del('/keys/'+id);state.keys=state.keys.filter((_,i)=>i!==idx);toastDone(lid);toastSuccess('Ключ удалён');renderLibraryList()}catch(e){toastError(e.message)}}

function emulateKey(idx){const keys=state.keys;if(!keys||!keys[idx])return;const k=keys[idx];state.emulatedKey={protocol:k.protocol,keyId:k.keyId,name:k.name,id:k.id};showPage('emulate')}

function libraryWriteKey(idx){const keys=state.keys;if(!keys||!keys[idx])return;const k=keys[idx];state.writeKeyId=k.keyId;state.writeProtocol=k.protocol;showPage('write')}

// ─── Emulate ──────────────────────────────────────────────────────
async function renderEmulate(){const el=document.getElementById('page-emulate');if(state.emulatedKey){renderEmulateActive();return}el.innerHTML=`<div class="loading-state"><div class="spinner"></div><p>Загрузка последних ключей...</p></div>`;try{state.recentKeys=await API.get('/keys/recent');renderEmulateRecent()}catch(e){el.innerHTML=`<div class="card"><div class="card-title">&#9654; Режим эмуляции</div><div class="loading-state"><p style="font-size:17px;font-weight:500;color:var(--error)">Ошибка загрузки</p><p style="font-size:14px;color:var(--gray-500);margin-bottom:16px">${e.message}</p><button class="btn btn-primary" onclick="showPage('emulate')">&#8635; Повторить</button></div></div>`}}

function renderEmulateRecent(){const el=document.getElementById('page-emulate');let html=`
<section class="reference-page emulate-page">
<header class="reference-heading"><h2>${uiLanguage==='en'?'Emulation':'Эмуляция'}</h2><p>${uiLanguage==='en'?'Select a key to emulate on the 1-Wire contacts':'Выберите ключ для эмуляции на контактах 1-Wire'}</p></header>
<h3 class="reference-section-title"><span>◉</span> ${uiLanguage==='en'?'Recently read keys':'Последние считанные'}</h3>
<div class="reference-panel" id="emuKeyList">`;
if(state.recentKeys&&state.recentKeys.length>0){state.recentKeys.forEach((k,i)=>{html+=emuRecentKeyRowHtml(k,i)})}
else{html+=`<div class="reference-empty"><div class="reference-empty-icon">◎</div><h3>${uiLanguage==='en'?'No recently read keys':'Нет последних считанных ключей'}</h3><p>${uiLanguage==='en'?'Read a key on the Read page and it will appear here':'Считайте ключ на странице чтения, и он появится здесь'}</p><button class="btn btn-outline" onclick="showPage('read')">${uiLanguage==='en'?'Go to Read':'Перейти к чтению'}</button></div>`}
html+=`</div><div class="reference-divider"><span>${uiLanguage==='en'?'OR':'ИЛИ'}</span></div>
<div class="reference-actions"><button class="btn btn-outline" onclick="showEmulateLibraryModal()">▤ ${uiLanguage==='en'?'Choose from library':'Выбрать из библиотеки'}</button></div></section>`;el.innerHTML=html;}
function emuRecentKeyRowHtml(k,i){const protoLabel={DS1990A:'DS1990A',Cyfral:'Cyfral',Metakom:'Metakom'}[k.protocol]||k.protocol;return`<div class="key-row" onclick="emulateRecentKey(${i})" style="cursor:pointer">
<div class="key-row-info">
  <div class="key-row-name">${protocolIcon(k.protocol)} ${k.name||'Без названия'}</div>
  <div class="key-row-meta">${protoLabel} &middot; <code style="font-family:monospace;font-size:11px">${k.keyId||''}</code></div>
</div>
<div style="color:var(--primary);font-size:18px">&#9654;</div>
</div>`}

function emulateRecentKey(idx){const keys=state.recentKeys;if(!keys||!keys[idx])return;const k=keys[idx];state.emulatedKey={protocol:k.protocol,keyId:k.keyId,name:k.name,id:k.id};showPage('emulate')}

async function showEmulateLibraryModal(){const modal=document.getElementById('emulateLibraryModal');if(!modal)return;if(!state.keys||state.keys.length===0){try{state.keys=await API.get('/keys')}catch(e){toastError('Ошибка загрузки библиотеки');return}}let html='<div class="modal-overlay" onclick="closeEmulateLibraryModal(event)"><div class="modal" onclick="event.stopPropagation()"><h3>Выберите ключ из библиотеки</h3><div class="input-wrap search-field" style="margin-bottom:12px"><input class="input" id="emuLibSearch" placeholder="Поиск по названию..." oninput="filterEmulateLibraryKeys()"></div>';if(state.keys.length===0){html+='<div class="empty-state"><div class="icon">&#9776;</div><h3>Библиотека пуста</h3></div>'}else{html+='<div id="emuLibKeyList">';state.keys.forEach((k,i)=>{const protoLabel={DS1990A:'DS1990A',Cyfral:'Cyfral',Metakom:'Metakom'}[k.protocol]||k.protocol;html+='<div class="key-row" data-name="'+(k.name||'').toLowerCase()+'" onclick="selectEmulateLibraryKey('+i+')" style="cursor:pointer"><div class="key-row-info"><div class="key-row-name">'+protocolIcon(k.protocol)+' '+k.name+'</div><div class="key-row-meta">'+protoLabel+' &middot; <code style="font-family:monospace;font-size:11px">'+k.keyId+'</code></div></div></div>'});html+='</div><div id="emuLibEmptySearch" class="empty-state" style="display:none"><div class="icon">&#128269;</div><h3>Ничего не найдено</h3><p>Попробуйте изменить поисковый запрос</p></div>'}html+='<div class="modal-actions"><button class="btn btn-outline" onclick="closeEmulateLibraryModal(event)">Закрыть</button></div></div></div>';modal.innerHTML=html;modal.style.display='block'}

function filterEmulateLibraryKeys(){const q=document.getElementById('emuLibSearch')?.value?.toLowerCase()||'';const list=document.getElementById('emuLibKeyList');const empty=document.getElementById('emuLibEmptySearch');let visible=0;if(list){list.querySelectorAll('.key-row').forEach(row=>{const name=row.dataset.name||'';const match=!q||name.includes(q);row.style.display=match?'flex':'none';if(match)visible++})}if(empty){empty.style.display=(list&&visible===0&&q)?'block':'none'}}

function closeEmulateLibraryModal(e){if(!e||e.target===e.currentTarget){document.getElementById('emulateLibraryModal').style.display='none'}}

function selectEmulateLibraryKey(idx){const k=state.keys[idx];if(!k)return;document.getElementById('emulateLibraryModal').style.display='none';state.emulatedKey={protocol:k.protocol,keyId:k.keyId,name:k.name,id:k.id};showPage('emulate')}

function renderEmulateActive(){const el=document.getElementById('page-emulate');const k=state.emulatedKey;el.innerHTML=`
<div class="card" style="border:2px solid var(--success);background:var(--success-light)">
  <div style="text-align:center;padding:12px 0">
    <div class="indicator" style="justify-content:center;margin-bottom:8px">
      <span class="indicator-dot active"></span>
      <span style="font-size:18px;font-weight:600;color:var(--success)">Эмуляция активна</span>
    </div>
    <p style="font-size:14px;color:var(--success);opacity:0.8">Ключ отвечает на запросы считывателя по протоколу 1-Wire</p>
  </div>
</div>
<div class="card">
  <div class="info-grid">
    <div class="info-row"><span class="label">Название</span><span class="value">${k.name||'—'}</span></div>
    <div class="info-row"><span class="label">Протокол</span><span class="value"><span class="tag">${protocolIcon(k.protocol)} ${protocolLabel(k.protocol)}</span></span></div>
    <div class="info-row"><span class="label">ID ключа</span><span class="value" style="font-family:monospace;font-size:15px;letter-spacing:1px">${k.keyId||''}</span></div>
  </div>
</div>
<div class="card">
  <div class="card-title">&#9881; Шина 1-Wire</div>
  <div class="status-bar success" style="margin-bottom:16px">&#9888; Подключение активно &mdash; ключ ${k.name||''} эмулируется на контактах 1-Wire</div>
  <button class="btn btn-error btn-full btn-lg" onclick="stopEmulation()">&#9632; Остановить эмуляцию</button>
</div>`;startEmulationApi(k)}

async function startEmulationApi(k){try{await API.post('/emulate',{protocol:k.protocol,keyId:k.keyId});state.emulationActive=true}catch(e){toastError('Ошибка запуска эмуляции: '+e.message)}}

async function stopEmulation(){const lid=toastLoading('Останавливаем эмуляцию...');try{await API.del('/emulate');state.emulationActive=false;state.emulatedKey=null;toastDone(lid);toastSuccess('Эмуляция остановлена');renderEmulate()}catch(e){toastError(e.message)}}

// ─── Write ──────────────────────────────────────────────────────────
async function pasteWriteId(){try{const value=await navigator.clipboard.readText();if(value){const input=document.getElementById('writeKeyInput');input.value=value.trim();onWriteInputChange();}}catch(e){toastError(uiLanguage==='en'?'Clipboard access is unavailable':'Нет доступа к буферу обмена');}}
async function renderWrite(){const el=document.getElementById('page-write');try{state.blankTypes=await API.get('/write/types')}catch(e){state.blankTypes=[]}let blankOptions='';const selected=state.selectedBlank||'';state.blankTypes.forEach(b=>{blankOptions+=`<option value="${b.id}" ${b.id===selected?'selected':''}>${b.name} (${b.protocol})</option>`});const en=uiLanguage==='en';el.innerHTML=`
<section class="reference-page write-page"><div class="reference-write-card">
<div class="reference-card-title">✎ ${en?'Write iButton key':'Запись iButton-ключа'}</div>
<div class="reference-write-hero"><div class="reference-write-icon">✎</div><h3>${en?'Enter the key ID to write':'Введите ID ключа для записи'}</h3>
<p>${en?'Enter the read key ID manually or use the ID from the Read page.':'Введите ID считанного ключа вручную или используйте ID со страницы чтения.'}<br>${en?'Supported formats: DS1990A, Cyfral and Metakom.':'Поддерживаются форматы DS1990A, Cyfral и Metakom.'}</p></div>
<label class="reference-field-label">${en?'Blank type':'Тип болванки'}</label><select class="input" id="blankTypeSelect" onchange="onBlankTypeChange()">${blankOptions}</select>
<label class="reference-field-label">${en?'Key ID':'ID ключа'}</label>
<div class="reference-input-row"><input class="input" id="writeKeyInput" placeholder="${en?'For example: C10000001234AB':'Например: C10000001234AB'}" style="font-family:monospace;letter-spacing:1px" oninput="onWriteInputChange()"><button class="btn btn-outline btn-icon" type="button" aria-label="${en?'Paste':'Вставить'}" onclick="pasteWriteId()">▣</button></div>
<div id="writeProtocolInfo" style="margin-top:8px;display:none"></div>
<button class="btn btn-outline btn-full" style="margin-top:12px" onclick="showLibraryForWrite()">▤ ${en?'Choose from library':'Выбрать из библиотеки'}</button>
<button class="btn btn-primary btn-full btn-lg" style="margin-top:16px" onclick="startWrite()" id="writeStartBtn" disabled>✎ ${en?'Write to key':'Записать на таблетку'}</button>
</div></section><div id="writeLibraryModal" style="display:none"></div>`;if(state.writeKeyId||state.writeProtocol){document.getElementById('writeKeyInput').value=state.writeKeyId;onWriteInputChange()}}
function onBlankTypeChange(){const sel=document.getElementById('blankTypeSelect');state.selectedBlank=sel.value}

function onWriteInputChange(){const input=document.getElementById('writeKeyInput');const val=input.value.replace(/[^0-9A-Fa-f]/g,'').toUpperCase();input.value=val;const info=document.getElementById('writeProtocolInfo');const btn=document.getElementById('writeStartBtn');if(!val){info.style.display='none';btn.disabled=true;return}const detected=detectWriteProtocol(val);if(detected){info.style.display='flex';info.innerHTML='<div class="status-bar info">'+protocolIcon(detected)+' Определён протокол: '+protocolLabel(detected)+' <span class="badge" style="margin-left:auto">'+val.length+' символов</span></div>';state.writeProtocol=detected;state.writeKeyId=val;btn.disabled=false}else{info.style.display='flex';info.innerHTML='<div class="status-bar error">Неизвестный формат. Введите 6 (Cyfral), 8 (Metakom) или 16 (DS1990A) hex-символов.</div>';state.writeProtocol=null;state.writeKeyId='';btn.disabled=true}}

function detectWriteProtocol(id){const len=id.length;if(len===16)return'DS1990A';if(len===6)return'Cyfral';if(len===8)return'Metakom';return null}

function showLibraryForWrite(){const modal=document.getElementById('writeLibraryModal');if(!state.keys||state.keys.length===0){toastError('Библиотека пуста. Сначала сохраните ключ.');return}let html='<div class="modal-overlay" onclick="closeWriteLibraryModal(event)"><div class="modal" onclick="event.stopPropagation()"><h3>Выберите ключ из библиотеки</h3><div class="input-wrap search-field" style="margin-bottom:12px"><input class="input" id="writeLibSearch" placeholder="Поиск по названию..." oninput="filterWriteLibraryKeys()"></div>';if(state.keys.length===0){html+='<div class="empty-state"><div class="icon">&#9776;</div><h3>Библиотека пуста</h3></div>'}else{html+='<div id="writeLibKeyList">';state.keys.forEach((k,i)=>{const protoLabel={DS1990A:'DS1990A',Cyfral:'Cyfral',Metakom:'Metakom'}[k.protocol]||k.protocol;html+='<div class="key-row" data-name="'+(k.name||'').toLowerCase()+'" onclick="selectWriteLibraryKey('+i+')" style="cursor:pointer"><div class="key-row-info"><div class="key-row-name">'+protocolIcon(k.protocol)+' '+k.name+'</div><div class="key-row-meta">'+protoLabel+' &middot; <code style="font-family:monospace;font-size:11px">'+k.keyId+'</code></div></div></div>'});html+='</div><div id="writeLibEmptySearch" class="empty-state" style="display:none"><div class="icon">&#128269;</div><h3>Ничего не найдено</h3><p>Попробуйте изменить поисковый запрос</p></div>'}html+='</div></div>';modal.innerHTML=html;modal.style.display='block'}

function closeWriteLibraryModal(e){if(!e||e.target===e.currentTarget){document.getElementById('writeLibraryModal').style.display='none'}}

function selectWriteLibraryKey(idx){const k=state.keys[idx];if(!k)return;state.writeKeyId=k.keyId;state.writeProtocol=k.protocol;document.getElementById('writeLibraryModal').style.display='none';document.getElementById('writeKeyInput').value=k.keyId;onWriteInputChange();toastSuccess('Выбран ключ: '+k.name)}

function filterWriteLibraryKeys(){const q=document.getElementById('writeLibSearch')?.value?.toLowerCase()||'';const list=document.getElementById('writeLibKeyList');const empty=document.getElementById('writeLibEmptySearch');let visible=0;if(list){list.querySelectorAll('.key-row').forEach(row=>{const name=row.dataset.name||'';const match=!q||name.includes(q);row.style.display=match?'flex':'none';if(match)visible++})}if(empty){empty.style.display=(list&&visible===0&&q)?'block':'none'}}

async function startWrite(){if(!state.writeProtocol||!state.writeKeyId){toastError('Введите корректный ID ключа');return}const el=document.getElementById('page-write');el.innerHTML=`
<div class="card">
  <div class="card-title">&#9998; Запись iButton-ключа</div>
  <div class="loading-state">
    <div class="spinner"></div>
    <p style="font-size:17px;font-weight:500">Запись на таблетку...</p>
    <p style="font-size:14px;color:var(--gray-500);margin-bottom:8px">Идёт программирование чипа по протоколу 1-Wire.</p>
    <p style="font-size:13px;color:var(--gray-500)">Не отключайте таблетку до завершения записи.</p>
    <div class="progress-bar">
      <span class="progress-dot"></span><span class="progress-dot"></span><span class="progress-dot"></span><span class="progress-dot"></span><span class="progress-dot"></span>
    </div>
  </div>
</div>`;const blankType=state.selectedBlank||'';try{const result=await API.post('/write',{keyId:state.writeKeyId,protocol:state.writeProtocol,blankType});state.writeState='success';renderWriteSuccess(result)}catch(e){state.writeState='error';renderWriteError(e.message)}}

function renderWriteSuccess(result){const el=document.getElementById('page-write');el.innerHTML=`
<div class="card">
  <div class="card-title">&#9998; Запись iButton-ключа</div>
  <div style="text-align:center;margin-bottom:20px">
    <div style="width:64px;height:64px;border-radius:50%;background:var(--success-light);display:inline-flex;align-items:center;justify-content:center;font-size:28px;color:var(--success);margin-bottom:12px">&#10003;</div>
    <p style="font-size:17px;font-weight:600;color:var(--success)">Запись выполнена успешно</p>
    <p style="font-size:14px;color:var(--gray-500)">Ключ записан на чистую таблетку iButton</p>
  </div>
  <div class="info-grid">
    <div class="info-row"><span class="label">Протокол</span><span class="value"><span class="tag">${protocolIcon(state.writeProtocol)} ${protocolLabel(state.writeProtocol)}</span></span></div>
    <div class="info-row"><span class="label">Болванка</span><span class="value">${result.blankType||state.selectedBlank||'RW1990'}</span></div>
    <div class="info-row"><span class="label">Записан ID</span><span class="value" style="font-family:monospace;font-size:15px;color:var(--success);letter-spacing:1px">${state.writeKeyId}</span></div>
  </div>
  <button class="btn btn-outline btn-full btn-lg" style="margin-top:16px" onclick="verifyWriteRead()" id="verifyWriteBtn">&#128269; Проверить чтением</button>
  <div id="verifyWriteResult" style="margin-top:8px"></div>
  <div style="display:flex;gap:8px;margin-top:16px">
    <button class="btn btn-primary btn-full" onclick="showPage('read')">&#128273; Прочитать записанный ключ</button>
    <button class="btn btn-outline" onclick="state.writeState='idle';state.writeKeyId='';state.writeProtocol=null;state.selectedBlank='';renderWrite()">&#8635;</button>
  </div>
</div>`;toastSuccess('Ключ успешно записан на таблетку!')}

async function verifyWriteRead(){const btn=document.getElementById('verifyWriteBtn');const res=document.getElementById('verifyWriteResult');if(!btn||!res)return;if(state.verifyResult==='success'){toastSuccess('ID уже подтверждён');return}btn.disabled=true;btn.innerHTML='&#8635; Проверка...';res.innerHTML='<div class="status-bar info">&#8635; Чтение записанного ключа... Поднесите таблетку к считывателю.</div>';try{const readResult=await API.get('/read');if(readResult.valid){const readId=readResult.id_hex||(readResult.id_str?readResult.id_str.replace(/:/g,''):'');if(readId===state.writeKeyId){res.innerHTML='<div class="status-bar success">&#10003; ID совпадает! Считыватель распознал записанный ключ. <span style="font-family:monospace;margin-left:auto;font-weight:600">'+readId+'</span></div>';btn.innerHTML='&#10003; Проверено';state.verifyResult='success';toastSuccess('Таблетка успешно прочитана — ID совпадает!')}else{res.innerHTML='<div class="status-bar error">&#10007; ID не совпадает. Записан: '+state.writeKeyId+', прочитан: '+readId+'</div>';btn.innerHTML='&#128269; Проверить чтением';btn.disabled=false;state.verifyResult='mismatch';toastError('ID не совпадает: записан '+state.writeKeyId+', прочитан '+readId)}}else{res.innerHTML='<div class="status-bar error">&#10007; Ключ не обнаружен. Поднесите таблетку к считывателю и нажмите "Проверить чтением" снова.</div>';btn.innerHTML='&#128269; Проверить чтением';btn.disabled=false;state.verifyResult='not_found';toastError('Ключ не обнаружен считывателем')}}catch(e){res.innerHTML='<div class="status-bar error">&#10007; Ошибка: '+e.message+'</div>';btn.innerHTML='&#128269; Проверить чтением';btn.disabled=false;state.verifyResult='error';toastError(e.message)}}

function renderWriteError(msg){const el=document.getElementById('page-write');el.innerHTML=`
<div class="card">
  <div class="card-title">&#9998; Запись iButton-ключа</div>
  <div class="loading-state">
    <div style="width:80px;height:80px;border-radius:50%;background:var(--error-light);display:inline-flex;align-items:center;justify-content:center;font-size:36px;color:var(--error);margin:0 auto 16px">&#10007;</div>
    <p style="font-size:17px;font-weight:500;color:var(--error)">Ошибка записи</p>
    <p style="font-size:14px;color:var(--gray-500);margin-bottom:4px">${msg||'Не удалось записать ключ на таблетку.'}</p>
    <p style="font-size:13px;color:var(--gray-500);margin-bottom:20px">Проверьте контакт таблетки со считывателем и попробуйте снова.</p>
    <button class="btn btn-warning btn-lg" onclick="state.writeState='idle';renderWrite()">&#8635; Попробовать снова</button>
  </div>
</div>`;toastError(msg||'Ошибка записи')}

// ─── Helpers ──────────────────────────────────────────────────────
function protocolLabel(p){const labels={DS1990A:'DS1990A (Dallas)',Cyfral:'Cyfral (DC)',Metakom:'Metakom (TM)',1:'DS1990A (Dallas)',2:'Cyfral (DC)',3:'Metakom (TM)'};return labels[p]||'Unknown'}
function protocolIcon(p){const icons={DS1990A:'&#128406;',Cyfral:'&#9881;',Metakom:'&#9889;',1:'&#128406;',2:'&#9881;',3:'&#9889;'};return icons[p]||'&#128273;'}

// ─── Settings ──────────────────────────────────────────────────────
const SETTINGS_KEY='ibutton_settings';const defaultSettings={batteryIndicator:true,searchBar:true,virtualKeyboard:true};
function loadSettings(){try{const s=localStorage.getItem(SETTINGS_KEY);return s?{...defaultSettings,...JSON.parse(s)}:{...defaultSettings}}catch{return{...defaultSettings}}}
function saveSettings(s){localStorage.setItem(SETTINGS_KEY,JSON.stringify(s))}
function applySettings(){const s=loadSettings();document.body.classList.toggle('hide-battery',!s.batteryIndicator);document.body.classList.toggle('hide-search',!s.searchBar);document.body.classList.toggle('hide-keyboard',!s.virtualKeyboard)}
function toggleSetting(key){const s=loadSettings();s[key]=!s[key];saveSettings(s);applySettings();if(state.currentPage==='settings')renderSettings()}
function renderSettings(){const s=loadSettings();const el=document.getElementById('page-settings');const en=uiLanguage==='en';el.innerHTML=`
<div style="max-width:550px;margin:0 auto 22px"><h2 style="font-size:30px;margin-bottom:6px">${en?'Settings':'Настройки'}</h2><p style="color:var(--gray-500);margin-bottom:26px">${en?'Customize the interface':'Управляйте отображением элементов интерфейса'}</p>
<div class="settings-group">
<label class="settings-item"><div class="settings-item-info"><div class="settings-item-label">${en?'Language':'Язык интерфейса'}</div><div class="settings-item-desc">${en?'Select the device web interface language':'Выберите язык встроенного веб-интерфейса'}</div></div><select class="input" style="width:auto;min-width:130px" aria-label="Language" onchange="setLanguage(this.value)"><option value="ru" ${!en?'selected':''}>Русский</option><option value="en" ${en?'selected':''}>English</option></select></label>
<label class="settings-item" onclick="toggleSetting('batteryIndicator')"><div class="settings-item-info"><div class="settings-item-label">▣ ${en?'Battery indicator':'Индикатор батареи'}</div><div class="settings-item-desc">${en?'Show battery level in the top bar':'Показывать заряд в верхней панели'}</div></div><div class="toggle${s.batteryIndicator?' active':''}"><div class="toggle-knob"></div></div></label>
<label class="settings-item" onclick="toggleSetting('searchBar')"><div class="settings-item-info"><div class="settings-item-label">⌕ ${en?'Search field':'Строка поиска'}</div><div class="settings-item-desc">${en?'Show search in library dialogs':'Показывать поиск в окнах библиотеки'}</div></div><div class="toggle${s.searchBar?' active':''}"><div class="toggle-knob"></div></div></label>
<label class="settings-item" onclick="toggleSetting('virtualKeyboard')"><div class="settings-item-info"><div class="settings-item-label">⌨ ${en?'Virtual keyboard':'Экранная клавиатура'}</div><div class="settings-item-desc">${en?'Show the on-screen keyboard':'Показывать виртуальную клавиатуру'}</div></div><div class="toggle${s.virtualKeyboard?' active':''}"><div class="toggle-knob"></div></div></label>
</div></div>`}

// ─── Virtual Keyboard ──────────────────────────────────────────────
const KB_LAYOUTS={
  en:[
    ['q','w','e','r','t','y','u','i','o','p'],
    ['a','s','d','f','g','h','j','k','l'],
    ['z','x','c','v','b','n','m'],
    ['lang','123','space','backspace','close']
  ],
  ru:[
    ['й','ц','у','к','е','н','г','ш','щ','з','х','ъ'],
    ['ф','ы','в','а','п','р','о','л','д','ж','э'],
    ['я','ч','с','м','и','т','ь','б','ю'],
    ['lang','123','space','backspace','close']
  ],
  num:[
    ['1','2','3','4','5','6','7','8','9','0'],
    ['lang','abc','space','backspace','close']
  ]
};
const KB_LABELS={lang:{en:'EN',ru:'RU'},space:'␣',backspace:'⌫',close:'✕',123:'123',abc:'ABC'};
let kbState={layout:'en',target:null};

function buildKeyboard(layout){
  const rows=KB_LAYOUTS[layout];
  if(!rows)return;
  kbState.layout=layout;
  const container=document.getElementById('keyboardRows');
  if(!container)return;
  let html='';
  rows.forEach(row=>{
    html+='<div class="keyboard-row">';
    row.forEach(key=>{
      if(key==='lang'){
        const lbl=KB_LABELS.lang[layout==='ru'?'ru':'en'];
        html+=`<div class="keyboard-key lang" data-kb-key="lang" onclick="kbPress('lang')">${lbl}</div>`;
      }else if(key==='space'){
        html+=`<div class="keyboard-key special space" data-kb-key="space" onclick="kbPress('space')">${KB_LABELS.space}</div>`;
      }else if(key==='backspace'){
        html+=`<div class="keyboard-key backspace" data-kb-key="backspace" onclick="kbPress('backspace')">${KB_LABELS.backspace}</div>`;
      }else if(key==='close'){
        html+=`<div class="keyboard-key close" data-kb-key="close" onclick="kbPress('close')">${KB_LABELS.close}</div>`;
      }else if(key==='123'||key==='abc'){
        html+=`<div class="keyboard-key special num" data-kb-key="${key}" onclick="kbPress('${key}')">${KB_LABELS[key]}</div>`;
      }else{
        html+=`<div class="keyboard-key" data-kb-key="${key}" onclick="kbPress('${key}')">${key}</div>`;
      }
    });
    html+='</div>';
  });
  container.innerHTML=html;
}

function showKeyboard(inputEl){
  if(!inputEl)return;
  const s=loadSettings();
  if(!s.virtualKeyboard)return;
  kbState.target=inputEl;
  const area=document.getElementById('keyboardArea');
  if(!area)return;
  buildKeyboard(kbState.layout);
  area.classList.remove('keyboard-area-hidden');
  setTimeout(()=>{if(inputEl&&document.activeElement!==inputEl)inputEl.focus()},50);
}

function hideKeyboard(){
  const area=document.getElementById('keyboardArea');
  if(area)area.classList.add('keyboard-area-hidden');
  kbState.target=null;
}

function kbPress(key){
  const input=kbState.target;
  if(!input)return;
  if(key==='close'){hideKeyboard();if(input)input.blur();return}
  if(key==='lang'){
    const newLayout=kbState.layout==='en'?'ru':'en';
    buildKeyboard(newLayout);
    if(input&&document.activeElement!==input)input.focus();
    return
  }
  if(key==='123'||key==='abc'){
    const newLayout=key==='123'?'num':(kbState.layout==='ru'?'ru':'en');
    buildKeyboard(newLayout);
    if(input&&document.activeElement!==input)input.focus();
    return
  }
  const start=input.selectionStart||input.value.length;
  const end=input.selectionEnd||start;
  if(key==='backspace'){
    if(start>0){
      const before=input.value.substring(0,start-1);
      const after=input.value.substring(end);
      input.value=before+after;
      input.setSelectionRange(start-1,start-1);
    }
  }else if(key==='space'){
    const before=input.value.substring(0,start);
    const after=input.value.substring(end);
    input.value=before+' '+after;
    input.setSelectionRange(start+1,start+1);
  }else{
    const before=input.value.substring(0,start);
    const after=input.value.substring(end);
    input.value=before+key+after;
    input.setSelectionRange(start+key.length,start+key.length);
  }
  input.dispatchEvent(new Event('input',{bubbles:true}));
  if(document.activeElement!==input)input.focus();
}

function initKeyboard(){
  const searchIds=['libSearch','emuLibSearch','writeLibSearch'];
  searchIds.forEach(id=>{
    const el=document.getElementById(id);
    if(el){
      el.addEventListener('focus',function(){showKeyboard(this)});
      el.addEventListener('blur',function(){
        setTimeout(()=>{
          const area=document.getElementById('keyboardArea');
          if(area&&!area.classList.contains('keyboard-area-hidden')){
            const focused=document.activeElement;
            if(!focused||!searchIds.some(sid=>focused.id===sid)){
              hideKeyboard()
            }
          }
        },200)
      })
    }
  });
  document.addEventListener('focusin',function(e){
    const input=e.target;
    if(input.tagName==='INPUT'&&input.type==='text'&&searchIds.some(id=>input.id===id)){
      showKeyboard(input)
    }
  });
}

// ─── Init ──────────────────────────────────────────────────────────
renderHome();
applySettings();
updateBattery();
setInterval(updateBattery, 10000);
initKeyboard();

setTimeout(()=>{if(uiLanguage==='en')applyWebLanguage();},0);
</script>
</body>
</html>
)rawliteral";

#endif