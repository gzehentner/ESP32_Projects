#pragma once

// Draw locally in the browser so that the graph works without Internet access.
static const char historyScript[] PROGMEM = R"JS(
(() => {
  const canvas = document.getElementById('plot'), ctx = canvas.getContext('2d');
  const range = document.getElementById('range'), reading = document.getElementById('reading');
  const colors = ['#e5ad00','#1688ff'];
  const clock = new Intl.DateTimeFormat('de-DE',{timeZone:'Europe/Berlin',
    hour:'2-digit',minute:'2-digit',second:'2-digit'});
  const stamp = t => snapshot >= 1577836800 ? clock.format(snapshot*1000+t) :
    (Math.round(t/1000) + ' s');
  function latest(rows,t) {
    for(let i=rows.length-1;i>=0;i--) if(rows[i][0]<=t) return rows[i][1];
    return null;
  }
  function draw(pointer) {
    const w=canvas.clientWidth, h=canvas.clientHeight, ratio=window.devicePixelRatio || 1;
    if(w<100) return;
    canvas.width=w*ratio; canvas.height=h*ratio;
    ctx.scale(ratio,ratio);
    ctx.font='12px system-ui'; ctx.textBaseline='middle';
    const left=74, right=w-32, top=42, bottom=238;
    let oldest=levels.length ? levels[0][0] : -1000;
    if(includeStartup && switches.length) oldest=Math.min(oldest,switches[0][0]);
    const start=Math.min(-1000,Math.max(oldest,range.value>0 ? -1000*range.value : oldest));
    const x=t=>right+(right-left)*t/(-start);
    const visible=levels.filter(row=>row[0]>=start);
    const values=visible.map(row=>row[1]);
    const low=Math.floor(Math.min(150,...values)/10)*10;
    const high=Math.ceil(Math.max(200,...values)/10)*10;
    const y=v=>bottom-(v-low)*(bottom-top)/(high-low);
    function text(s,a,b,c='#263e50',align='left'){
      ctx.fillStyle=c; ctx.textAlign=align; ctx.fillText(s,a,b);
    }
    function line(a,b,c,d,color){
      ctx.beginPath(); ctx.strokeStyle=color; ctx.moveTo(a,b); ctx.lineTo(c,d); ctx.stroke();
    }
    text('Pegel (cm)',3,18,'#006967');
    text('Warnung '+warn,w*0.49,18,'#925500','center');
    text('Alarm '+alarmLimit,w-4,18,'#ad2a37','right');
    const ticks=Math.max(1,Math.floor((right-left)/86));
    for(let i=0;i<=ticks;i++){
      const t=start*(1-i/ticks), p=x(t);
      line(p,top,p,327,'#dae3eb'); text(stamp(t),p,348,'#405767','center');
    }
    for(let i=0;i<=5;i++){
      const v=low+(high-low)*i/5;
      line(left,y(v),right,y(v),'#e1e9ed'); text(v,left-9,y(v),'#405767','right');
    }
    ctx.setLineDash([6,4]);
    line(left,y(warn),right,y(warn),'#ce8300');
    line(left,y(alarmLimit),right,y(alarmLimit),'#c93646');
    ctx.setLineDash([]);
    ctx.lineWidth=2; ctx.strokeStyle='#006967'; ctx.beginPath();
    for(const [t,v] of visible) ctx.lineTo(x(t),y(v));
    ctx.stroke(); ctx.lineWidth=1;
    if(visible.length<80) for(const [t,v] of visible){
      ctx.fillStyle='#006967'; ctx.beginPath(); ctx.arc(x(t),y(v),3,0,Math.PI*2); ctx.fill();
    }
    if(!visible.length) text('Noch kein Messwert',(left+right)/2,145,'#405767','center');
    for(let k=0;k<2;k++){
      const row=262+36*k;
      text('Pumpe '+(k+1),4,row+11);
      // Draw the known baseline first so a short pulse cannot be covered by AUS.
      if(switches.length){
        const from=x(Math.max(start,switches[0][0]));
        ctx.fillStyle='#d6dfe6';
        ctx.fillRect(from,row,right-from,22);
      }
      for(let i=0;i<switches.length;i++){
        const [t,mask]=switches[i], until=i+1<switches.length ? switches[i+1][0] : 0;
        if(until<=start || !(mask & (1<<k))) continue;
        const a=x(Math.max(start,t));
        ctx.fillStyle=colors[k];
        ctx.fillRect(a,row,Math.max(1,x(until)-a),22);
      }
    }
    const px=Number.isFinite(pointer) ? Math.min(right,Math.max(left,pointer)) : right;
    const t=Math.round(start*(right-px)/(right-left));
    line(px,top,px,326,'#233c55');
    const mask=latest(switches,t), v=latest(levels,t);
    const state=bit=> mask===null ? '–' : mask & bit ? 'EIN' : 'AUS';
    reading.textContent=stamp(t)+' · '+(v===null?'–':v+' cm')+
      ' · P1 '+state(1)+' · P2 '+state(2);
    text('Stand beim Laden · '+stamp(0),w/2,372,'#405767','center');
  }
  canvas.onpointermove=canvas.onpointerdown=e=>draw(e.clientX-canvas.getBoundingClientRect().left);
  canvas.onpointerleave=range.onchange=window.onresize=()=>draw();
  draw();
})();
)JS";
