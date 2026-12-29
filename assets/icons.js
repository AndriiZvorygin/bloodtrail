// Icon ideas for BLOOD TRAIL on a 256 grid. `small` drops the detail that turns to mud under 48 px.
const RED='#d3122a',BONE='#ded6c8',INK='#0a0909';
const DROP='M131 3 C146 52 224 98 223 166 C222 220 182 253 127 253 C73 253 33 219 33 165 C33 99 117 54 131 3 Z';
const fr=x=>x-Math.floor(x);
function rays(cx,cy,r0,r1,n,ink,w,from=0,to=1,jag=.3){let s='';for(let i=0;i<n;i++){const t=from+(to-from)*(i+.5)/n,a=2.35619+4.71239*t+(fr(i*.7548)-.5)*.05,e=r1-(r1-r0)*jag*fr(i*.618);
 const p=(r,b)=>`${(cx+r*Math.cos(b)).toFixed(1)} ${(cy+r*Math.sin(b)).toFixed(1)}`;s+=`M${p(r0,a-w)} L${p(e,a)} L${p(r0,a+w)} Z `}return `<path fill="${ink}" d="${s}"/>`}
const needle=(cx,cy,r,t,w,ink)=>{const a=2.35619+4.71239*t,q=(d,b)=>`${cx+d*Math.cos(b)} ${cy+d*Math.sin(b)}`;return `<path fill="${ink}" d="M${q(r,a)} L${q(r*.18,a+w)} L${q(r*.18,a-w)} Z"/>`};
const ICONS={
 // the drop is the eye
 a:s=>s?`<path fill="${RED}" d="${DROP}"/><circle cx="128" cy="163" r="62" fill="${INK}"/><circle cx="128" cy="163" r="27" fill="${BONE}"/>`
  :`<path fill="${RED}" d="${DROP}"/><circle cx="128" cy="163" r="70" fill="${INK}"/>${rays(128,163,34,66,64,BONE,.036,0,.72)}${rays(128,163,34,56,24,'#5a544e',.036,.74,1)}<circle cx="128" cy="163" r="15" fill="${RED}"/>`,
 // an eye cut out of the drop
 b:s=>`<path fill="${RED}" d="${DROP}"/><path fill="${INK}" d="M${s?46:50} 168 C84 ${s?112:118} 170 ${s?112:118} ${s?210:206} 168 C172 ${s?222:218} 84 ${s?222:218} ${s?46:50} 168 Z"/>`+(s?`<circle cx="128" cy="168" r="27" fill="${BONE}"/>`:`<circle cx="128" cy="168" r="39" fill="${BONE}"/>${rays(128,168,20,39,40,INK,.03)}<path fill="${INK}" transform="translate(107.500 146) scale(.16)" d="${DROP}"/>`),
 // the gauge as an iris, on a sharp black plate
 c:s=>`<rect width="256" height="256" fill="${INK}"/>`+(s?`<path fill="none" stroke="${RED}" stroke-width="50" d="M67 189 A86 86 0 1 1 189 189"/>${needle(128,128,122,.72,1.1,BONE)}`:`${rays(128,132,52,118,90,RED,.034,0,.7,.32)}${rays(128,132,52,96,40,'#5a544e',.034,.72,1)}${needle(128,132,122,.71,.32,BONE)}`),
 // a cat-like slit: the drop looks at you
 d:s=>`<path fill="${RED}" d="${DROP}"/>${s?'':rays(128,163,24,84,84,INK,.017,0,1,.5)}<path fill="${INK}" d="M129 ${s?84:88} C${s?160:152} 130 ${s?160:152} 190 128 ${s?236:232} C${s?96:104} 190 ${s?96:104} 130 129 ${s?84:88} Z"/><path fill="${BONE}" d="M${s?'132 118 L150 140 L134 160':'134 122 L145 140 L136 158'} Z"/>`};
const icon=(k,px)=>`<svg width="${px}" height="${px}" viewBox="0 0 256 256">${ICONS[k](px<48)}</svg>`;
