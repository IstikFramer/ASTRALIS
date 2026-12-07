"use strict";
const $=id=>document.getElementById(id);
const send=s=>window.chrome?.webview?.postMessage(s);
const pref=(key,def)=>{try{return localStorage.getItem(key)??def}catch{return def}};
const save=(key,v)=>{try{localStorage.setItem(key,String(v))}catch{}};
const dict={
ru:{news:"Новости",updates:"Обновления",more:"Подробнее",settings:"Настройки",general:"Общие",language:"Язык интерфейса",motion:"Анимация фона",sceneAuto:"Автосмена пейзажей",fps:"Частицы / частота кадров",startup:"Запуск с Windows",tray:"Сворачивать в трей при закрытии",downloads:"Загрузки",auto:"Автоматически обновлять игру",limit:"Лимит загрузки, МБ/с (0 — без лимита)",path:"Папка игры",choose:"Выбрать",open:"Открыть",repair:"Восстановить игру",logs:"Логи",cache:"Очистить кэш загрузок",releasePage:"Открыть GitHub Releases",later:"Позже",update:"Обновить",ready:"Готово к запуску",unreleased:"Игра в разработке",install:"Игра доступна",updateGame:"Доступно обновление игры",busy:"Выполняется операция",error:"Ошибка подключения или установки",checking:"Проверка релизов",play:"Играть",soon:"Скоро",installAction:"Установить",retry:"Повторить",working:"Выполняется…",newVersion:"Доступно обновление",downloading:"Загрузка обновления",verifying:"Проверка SHA-256",restarting:"Установка и перезапуск…",failed:"Не удалось обновить",wait:"Расчёт…",sec:"с",min:"мин",nothing:"Описание релиза пока недоступно.",gameSoon:"Первый игровой релиз ещё не опубликован.",fallbackNews:"Новая оболочка клиента и обновления без видимого установщика.",manual:"Обновление лаунчера",autoCheck:"Автопроверка · 60 с",cacheDone:"Кэш загрузок очищен"},
en:{news:"News",updates:"Updates",more:"Details",settings:"Settings",general:"General",language:"Language",motion:"Background animation",sceneAuto:"Rotate scenery",fps:"Particles / frame rate",startup:"Start with Windows",tray:"Close to system tray",downloads:"Downloads",auto:"Automatically update game",limit:"Download limit, MB/s (0 = unlimited)",path:"Game directory",choose:"Choose",open:"Open",repair:"Repair game",logs:"Logs",cache:"Clear download cache",releasePage:"Open GitHub Releases",later:"Later",update:"Update",ready:"Ready to play",unreleased:"Game in development",install:"Game available",updateGame:"Game update available",busy:"Working",error:"Connection or installation issue",checking:"Checking releases",play:"Play",soon:"Coming soon",installAction:"Install",retry:"Retry",working:"Working…",newVersion:"Update available",downloading:"Downloading update",verifying:"Verifying SHA-256",restarting:"Installing and restarting…",failed:"Update failed",wait:"Calculating…",sec:"s",min:"min",nothing:"Release notes are not available yet.",gameSoon:"The first game release has not been published.",fallbackNews:"New client shell and seamless launcher updates.",manual:"Launcher update",autoCheck:"Auto check · 60 s",cacheDone:"Download cache cleared"}};
Object.assign(dict.ru,{notifications:"Уведомления Windows",music:"Фоновая музыка",volume:"Громкость музыки",autoLauncher:"Автоматически обновлять лаунчер",running:"Игра запущена",next:"Следующая проверка",tray:"Оставлять лаунчер в трее",fallbackNews:"Новый мир: живая 3D-диорама поселения."});
Object.assign(dict.en,{notifications:"Windows notifications",music:"Background music",volume:"Music volume",autoLauncher:"Automatically update launcher",running:"Game is running",next:"Next check",fallbackNews:"A new world: animated village diorama."});
Object.assign(dict.ru,{hideOnPlay:"Сворачивать при запуске игры",launching:"Запуск игры…",runningButton:"Игра запущена"});
Object.assign(dict.en,{hideOnPlay:"Hide launcher while playing",launching:"Starting game…",runningButton:"Game running"});
let mediaReady=false;const video=$("video"),musicPlayer=$("musicPlayer");let lang=pref("lang","ru")==="en"?"en":"ru",latest={},seen="",modalActive=false,updating=false,tab="news",scene=0,sceneAt=0,raf=0,last=0;
const t=k=>dict[lang][k]||k;
Object.assign(dict.ru,{civilization:"Цивилизация",civilTitle:"Начало истории",civilDescription:"Средневековый мир с самостоятельными жителями, поселениями и развитием общества.",civilBuild:"Версия симуляции",channelNote:"Независимый канал обновлений цивилизации. Старый проект отключён.",gameSoon:"Первая сборка симуляции ещё не опубликована.",unreleased:"Цивилизация в разработке",fallbackNews:"Цивилизация — единственный проект ASTRALIS.",motion:"Анимация 3D-сцены",sceneAuto:"Автосмена времени суток",tray:"Сворачивать в трей по крестику"});
Object.assign(dict.en,{civilization:"Civilization",civilTitle:"The beginning of history",civilDescription:"A medieval world of autonomous citizens, settlements and developing society.",civilBuild:"Simulation version",channelNote:"Independent civilization update channel. Legacy project disconnected.",gameSoon:"The first simulation build is not published yet.",unreleased:"Civilization in development",fallbackNews:"Civilization is the only ASTRALIS project."});
function language(){document.documentElement.lang=lang;$("lang").value=lang;document.querySelectorAll("[data-i]").forEach(e=>e.textContent=t(e.dataset.i));render(latest);if($("eraLabel")){$("eraLabel").textContent=lang==="ru"?"ЭПОХА I / ЗАРОЖДЕНИЕ":"ERA I / ORIGINS";$("heroTitle").innerHTML=lang==="ru"?"История<br>начинается здесь.":"History<br>starts here.";$("heroText").textContent=lang==="ru"?"Каждая жизнь — часть великой истории.":"Every life is part of a greater story.";$("prototypeNote").textContent=lang==="ru"?"Сцена лаунчера • цивилизация в разработке":"Launcher scene · civilization in development";scenery(scene);}}
function showPanel(page){$("settingsPanel").hidden=page!=="settings";$("newsPanel").hidden=page!=="news";$("civilizationPanel").hidden=page!=="civilization";document.querySelectorAll(".nav").forEach(e=>e.classList.toggle("active",e.dataset.page===page));}
function scenery(n){scene=n;sceneAt=performance.now();$("scene").classList.toggle("second",n===1);$("sceneLabel").textContent=n===0?(lang==="ru"?"01 / РАССВЕТ":"01 / DAWN"):(lang==="ru"?"02 / СУМЕРКИ":"02 / DUSK");document.querySelectorAll("[data-scene]").forEach(e=>e.classList.toggle("active",+e.dataset.scene===n));}
const particles=[];for(let i=0;i<32;i++){const e=document.createElement("i");e.className="particle";const size=1+Math.random()*2;e.style.width=size+"px";e.style.height=size+"px";$("dust").append(e);particles.push({e,x:Math.random(),y:Math.random(),v:.002+Math.random()*.008,phase:Math.random()*6});}
function animate(ts){raf=requestAnimationFrame(animate);if(document.hidden||latest.visible===false||!$("motion").checked)return;if($("sceneAuto").checked&&ts-sceneAt>25000)scenery(1-scene);const fps=+$("fps").value;if(!fps)return;const dt=Math.min(.1,(ts-last)/1000);if(ts-last<1000/fps-1)return;last=ts;for(const p of particles){p.y-=dt*p.v;if(p.y<0)p.y=1;p.x=(p.x+dt*p.v*.3)%1;p.e.style.transform="translate3d("+Math.round(p.x*$("scene").clientWidth)+"px,"+Math.round(p.y*$("scene").clientHeight)+"px,0)";p.e.style.opacity=String(.17+.37*(.5+.5*Math.sin(ts*.0007+p.phase)));}}
function motion(){document.body.classList.toggle("no-motion",!$("motion").checked);$("scene").classList.toggle("motion",$("motion").checked);$("dust").hidden=+$("fps").value===0;save("motion",$("motion").checked);save("fps",$("fps").value);save("sceneAuto",$("sceneAuto").checked);mediaState();}
function mediaState(){
 const visible=!document.hidden&&latest.visible!==false;
 const active=visible&&$("motion").checked;
 $("scene").classList.toggle("paused",!active);
 video.pause();video.hidden=true;
 musicPlayer.volume=Math.max(0,Math.min(1,+$("volume").value/100));
 if(visible&&$("music").checked)musicPlayer.play().catch(()=>{});else musicPlayer.pause();
}
function localizedDetail(s){
 const x=s.detail||"";
 if(lang==="en")return x;
 if(x.startsWith("Contacting GitHub"))return "Подключение к серверу обновлений…";
 if(x.startsWith("Checking the release channel"))return "Проверка канала релизов…";
 if(x.startsWith("Downloading launcher"))return "Загрузка новой версии клиента…";
 if(x.startsWith("Checking SHA-256"))return "Проверка целостности файлов…";
 if(x.startsWith("Installed "))return x.replace("Installed ","Установлена версия ").replace("Up to date","Актуальная").replace("Verified","Проверена").replace("Offline release channel","Нет связи с каналом релизов");
 if(x.startsWith("Version "))return x.replace("Version ","Версия ").replace("Download ","Загрузка ");
 return x;
}
function toast(s){$("toast").textContent=s;$("toast").hidden=false;clearTimeout(toast.timer);toast.timer=setTimeout(()=>$("toast").hidden=true,3500);}
function num(x){return Math.max(0,Number(x)||0);}
function mb(x){return (num(x)/1048576).toFixed(2)+" MB";}
function eta(sec){if(!Number.isFinite(+sec)||+sec<0)return t("wait");sec=Math.ceil(+sec);return sec>=60?Math.floor(sec/60)+" "+t("min")+" "+sec%60+" "+t("sec"):sec+" "+t("sec");}
function openUpdate(){if(!latest.available&&!updating)return;modalActive=true;$("updateModal").hidden=false;render(latest);}
function closeUpdate(){if(updating)return;seen=latest.available||"";modalActive=false;$("updateModal").hidden=true;}
function render(s){if(!s||!s.version)return;const oldVisible=latest.visible;latest=s;if(oldVisible!==s.visible)mediaState();const working=!!s.busy&&s.operation!=="Poll", available=s.available||"";
 $("version").textContent="Launcher "+s.version;$("channel").textContent=s.gameVersion?"CIVILIZATION "+s.gameVersion+(s.installedGame&&s.installedGame!==s.gameVersion?" / "+s.installedGame:""):"CIVILIZATION · WINDOWS";$("folderPath").textContent=s.root||"";$("startup").checked=!!s.startup;$("tray").checked=!!s.tray;$("hideOnPlay").checked=s.hideOnPlay!==false;$("auto").checked=!!s.auto;$("autoLauncher").checked=!!s.autoLauncher;$("notifications").checked=!!s.notifications;if(document.activeElement!==$("limit"))$("limit").value=s.limit||0;
 $("network").textContent=t("next")+" · "+eta(s.nextCheck??60);$("statusDot").classList.toggle("offline",s.state==="error");$("onlineDot").classList.toggle("offline",s.state==="error");
 const labels={ready:"ready",unreleased:"unreleased",install:"install",update:"updateGame",busy:"busy",error:"error",checking:"checking"};
 $("gameStatus").textContent=t(s.gameRunning?"running":labels[s.state]||"checking");$("gameDetail").textContent=s.state==="unreleased"?t("gameSoon"):localizedDetail(s);
 $("gameAction").disabled=!!s.gameRunning||!!s.busy||s.state==="unreleased"||s.state==="checking"||s.state==="busy";
 $("gameAction").querySelector("span").textContent=t(s.gameRunning?"runningButton":working&&s.operation==="Play"?"launching":working?"working":({ready:"play",install:"installAction",update:"update",unreleased:"soon",error:"retry"}[s.state]||"working"));
 $("civilVersion").textContent=s.gameVersion||"—";$("civilStatus").textContent=$("gameStatus").textContent+" · "+$("gameDetail").textContent;$("civilAction").disabled=$("gameAction").disabled;$("civilAction").querySelector("span").textContent=$("gameAction").querySelector("span").textContent;
 $("checkNow").disabled=!!s.busy;$("choose").disabled=!!s.busy||!!s.gameRunning;$("repair").disabled=!!s.busy||!!s.gameRunning;$("cache").disabled=!!s.busy;
 $("gameBar").hidden=!working||s.operation==="LauncherInstall";$("gameBar").classList.toggle("indeterminate",working&&!num(s.percent));$("gameBar").querySelector("i").style.width=num(s.percent)+"%";
 $("gameTransfer").hidden=!(working&&s.operation==="Install"&&num(s.total));$("gameTransfer").textContent=mb(s.received)+" / "+mb(s.total)+" · "+(num(s.rate)/1048576).toFixed(2)+" MB/s · "+eta(s.eta);
 const title=s.newsTitle||"Launcher "+s.version,notes=s.newsNotes||t("fallbackNews");$("newsTitle").textContent=title;$("newsDesc").textContent=notes;$("fullTitle").textContent=title;$("fullNews").textContent=notes;
 $("updateChip").hidden=!available;$("updateChip").querySelector("span").textContent=t("update")+" "+available;
 const isLauncher=s.operation==="LauncherInstall";if(isLauncher&&s.busy){updating=true;if(!modalActive){modalActive=true;$("updateModal").hidden=false;}}
 if(available&&available!==seen&&!modalActive&&!working){seen=available;modalActive=true;$("updateModal").hidden=false;}
 if(modalActive){
  $("modalVersion").textContent=s.version+"  →  "+(available||"…")+(num(s.updateSize)?"  ·  "+mb(s.updateSize):"");$("updateNotes").textContent=s.updateNotes||t("nothing");
  const failed=isLauncher&&!s.busy&&s.state==="error";if(failed)updating=false;
  $("modalTitle").textContent=t(failed?"failed":updating?(s.phase==="verify"?"verifying":s.phase==="restart"?"restarting":"downloading"):"newVersion");
  $("transfer").hidden=!updating&&!failed;
  $("transferBar").style.width=Math.min(100,num(s.percent))+"%";$("downloaded").textContent=mb(s.received)+" / "+mb(s.total||s.updateSize);$("pct").textContent=Math.round(num(s.percent))+"%";$("speed").textContent=(num(s.rate)/1048576).toFixed(2)+" MB/s";$("eta").textContent=eta(s.eta);$("phase").textContent=failed?s.detail:t(s.phase==="verify"?"verifying":s.phase==="restart"?"restarting":"downloading");
  $("later").disabled=updating;$("updateNow").disabled=updating||!!s.busy||!!s.gameRunning;
 }
}
window.chrome?.webview?.addEventListener("message",e=>{if(e.data&&typeof e.data==="object"){if(e.data.type==="toast"){toast(e.data.text);return;}render(e.data);}});
document.querySelectorAll(".nav").forEach(e=>e.onclick=()=>showPanel(e.dataset.page));$("brandHome").onclick=()=>showPanel("home");$("settingsTop").onclick=()=>showPanel("settings");document.querySelectorAll("[data-dismiss]").forEach(e=>e.onclick=()=>showPanel("home"));
for(const area of [$("drag"),document.querySelector(".wordmark")])area.addEventListener("pointerdown",e=>{if(e.button===0){e.preventDefault();send("drag");}});$("min").onclick=()=>send("minimize");$("close").onclick=()=>send("close");$("checkNow").onclick=()=>send("check");$("gameAction").onclick=()=>send("game");$("civilAction").onclick=()=>send("game");$("choose").onclick=()=>send("choose");$("openFolder").onclick=()=>send("open");$("repair").onclick=()=>send("repair");$("logs").onclick=()=>send("logs");$("cache").onclick=()=>send("cache");$("releasePage").onclick=()=>send("releases");$("newsMore").onclick=()=>showPanel("news");
for(const [id,key] of [["tabNews","news"],["tabUpdates","updates"]])$(id).onclick=()=>{tab=key;$("tabNews").classList.toggle("selected",tab==="news");$("tabUpdates").classList.toggle("selected",tab==="updates");showPanel("news");};
$("updateChip").onclick=openUpdate;$("later").onclick=closeUpdate;$("updateNow").onclick=()=>{if(latest.busy||latest.gameRunning)return;send("launcher");};
$("lang").onchange=()=>{lang=$("lang").value;save("lang",lang);send("language:"+lang);language()};for(const id of ["motion","sceneAuto","fps"])$(id).onchange=motion;
for(const id of ["startup","tray","auto","autoLauncher","notifications","hideOnPlay"])$(id).onchange=()=>send(id+":"+($(id).checked?"1":"0"));
$("limit").onchange=()=>send("limit:"+Math.min(1000,Math.max(0,Math.floor(num($("limit").value)))));
document.querySelectorAll("[data-scene]").forEach(e=>e.onclick=()=>scenery(+e.dataset.scene));
document.addEventListener("visibilitychange",mediaState);
document.addEventListener("keydown",e=>{if(e.key==="Escape"){if(modalActive)closeUpdate();else showPanel("home");}});
$("motion").checked=pref("motion","true")==="true";$("sceneAuto").checked=pref("sceneAuto","true")==="true";$("fps").value=pref("fps","30");$("music").checked=pref("music","false")==="true";$("volume").value=pref("volume","25");$("music").onchange=()=>{save("music",$("music").checked);mediaState()};$("volume").oninput=()=>{save("volume",$("volume").value);mediaState()};motion();language();scenery(0);raf=requestAnimationFrame(animate);
video.addEventListener("loadeddata",mediaState);video.addEventListener("error",()=>{video.hidden=true;});mediaReady=true;scenery(0);
window.addEventListener("load",()=>send(document.getElementById("village").getContext("2d")?"ui-ready":"ui-error"),{once:true});
