// Layered vector originals. All measurements are in game points, y down.
const sharp=require('sharp'), fs=require('fs')
process.chdir(__dirname+'/..')
const ink='#14213a', snow='#fff6dd', steel='#567593', sun='#ffc343', red='#ff5833', ice='#64fff1'
const path=(d,f,s='none',w=1)=>'<path d="'+d+'" fill="'+f+'" stroke="'+s+'" stroke-width="'+w+'"/>'
const line=(d,s,w)=>path(d,'none',s,w)
const rect=(x,y,w,h,r,f,s='none',k=1)=>`<rect x="${x}" y="${y}" width="${w}" height="${h}" rx="${r}" fill="${f}" stroke="${s}" stroke-width="${k}"/>`
const dot=(x,y,r,f,s='none',k=1)=>`<circle cx="${x}" cy="${y}" r="${r}" fill="${f}" stroke="${s}" stroke-width="${k}"/>`
const ell=(x,y,w,h,f)=>`<ellipse cx="${x}" cy="${y}" rx="${w}" ry="${h}" fill="${f}"/>`
const group=(tr,b,op=1)=>`<g transform="${tr}" opacity="${op}">${b}</g>`
const at=(x,y,b,k=1,op=1)=>group(`translate(${x} ${y}) scale(${k})`,b,op)
const many=(n,fn)=>Array.from({length:n},(_,i)=>fn(i)).join('')
const spin=(n,body)=>many(n,i=>group('rotate('+360*i/n+')',body))
let defs=''
function grad(name,colors){
 defs+=`<linearGradient id="${name}" x1="0" y1="0" x2="0" y2="1">`+colors.map((c,i)=>`<stop offset="${i/(colors.length-1)}" stop-color="${c}"/>`).join('')+'</linearGradient>'
 return 'url(#'+name+')'
}
const alloy=grad('alloy',['#f7f6dc','#95b9c5','#66829b','#334766']),glass=grad('glass',['#115477','#17263f','#111c34'])
const amber=grad('amber',['#fff6aa','#ffbf34','#ff8222']), enamel=grad('enamel',['#fffbe5','#ffedce','#c49e86'])
const chrome=grad('chrome',['#bbe8ec','#6b94aa','#2e435c'])
function render(name,w,h,body,k=2,out='Resources/'+name+'.png'){
 let svg=`<svg xmlns="http://www.w3.org/2000/svg" width="${w*k}" height="${h*k}" viewBox="0 0 ${w} ${h}" stroke-linejoin="round" stroke-linecap="round"><defs>${defs}</defs>${body}</svg>`
 return sharp(Buffer.from(svg)).png().toFile(out)
}
const palettes=[['#ff682d','#ffab35','#b53126','#ffe689'],['#8b5dec','#d797ff','#523492','#fed3fa']]
function pilot(t){
 const [a,b,c,d]=palettes[t]
 return line('M-24 -18 L-33 -40',ink,4)+dot(-33,-40,5,sun,ink,3)
 +path('M-13 18 L-48 8 -68 13 -54 20 -65 27 -28 24 -4 30Z',a,ink,3)
 +rect(-26,13,48,28,10,alloy,ink,4)
 +rect(-32,-30,64,55,21,enamel,ink,4)
 +path('M-19 -28 Q-8 -32 5 -29 L10 19 -5 20Z',a)
 +rect(-18,-19,56,37,15,glass,ink,4)
 +path('M-12 -7 Q-9 -17 4 -15 L23 -15 L-4 -8Z','#387492')
 +line('M4 -4 v10 M24 -5 v10',ice,5)
 +dot(-24,1,12,chrome,ink,3)+dot(-24,1,7,a,ink,2)+dot(-26,-1,2,d)
 +path('M-16 -22 L24 -23 42 -14 -14 -14Z',b,ink,3)
 +line('M-12 -19 L24 -20',d,2)
}
const bolt=(x,y)=>dot(x,y,3,ink)+dot(x-.4,y-.6,1.7,'#94bbc9')
function chassis(i,t){
 const [a,b,c,d]=palettes[t], w=[96,86,105][i]
 const shell=[ 'M-96 -23 L-73 -34 H29 L78 -21 96 -2 88 25 -75 32 -96 12Z',
 'M-86 -33 L-45 -35 59 -10 86 10 71 26 -71 30 -86 8Z',
 'M-105 -24 L-94 -37 H76 L105 -15 V19 L89 30 H-98Z'][i]
 return at(0,0,rect(-w+8,4,2*w-10,32,9,ink)+
   many(2,j=>at(-w-10,-15+j*15,rect(-3,-5,40,11,3,alloy,ink,3)+rect(-4,-6,8,13,1,steel,ink,2)))+
   (i==1?path('M-76 -10 L-94 -64 -73 -62 -43 -20Z',a,ink,4):'')+
   at(-16,-53,pilot(t),.95)+
   (i==2?rect(-70,-45,128,22,6,alloy,ink,4)+rect(41,-59,13,32,4,steel,ink,4):'')+
   path(shell,c,ink,5)+group('translate(0 -4) scale(.98 .84)',path(shell,a))+
   line(i==1?'M-79 -28 L-48 -30 54 -6':i==2?'M-97 -23 L-91 -31 H73 L98 -13':'M-88 -20 L-71 -29 H27 L76 -16',b,6)+
   path('M-45 -17 L-20 -17 -37 19 -61 19Z M-13 -17 H-5 L-22 19 -30 19Z',snow)+
   path('M-28 24 L-19 12 H37 L48 25Z',ink)+
   many(3,j=>line('M'+(j*10+28)+' -9 l-5 12',ink,4))+
   rect(w-23,-10,18,16,5,ink)+rect(w-18,-8,12,9,3,'#fff8be')+
   rect(-w+5,-12,13,13,3,red,ink,3)+bolt(-w+26,-14)+bolt(13,2)+
   (i==2?many(3,j=>rect(-79+j*49,-39,40,13,3,chrome,ink,3)):'')+
   path('M-16 -11 L9 -11 4 -3 -3 -3 -9 6 -16 6 -10 -3 -21 -3 Z',ink))
}
function wheel(i){
 let accent=[sun,ice,'#ff8260'][i]
 return dot(0,0,31,ink)+spin(i==2?12:16,rect(-4,-32,8,8,1.7,'#344964',ink,1.4))+
 dot(0,0,24,'#21344e',ink,2)+dot(0,0,19,alloy,ink,2)+dot(0,0,14,ink)+
 spin(i==1?3:6,path('M-3 -16 L2 -16 5 -5 -1 -4Z',accent))+
 dot(0,0,7,steel,ink,2)+dot(0,0,3,snow)
}
function weapon(i){
 if(i==0)return spin(12,path('M-10 -25 L-2 -36 7 -35 2 -27 10 -24Z',snow,ink,2.6))+
   dot(0,0,27,alloy,ink,2)+dot(0,0,21,ink)+spin(6,path('M-5 -18 L7 -17 8 -12 -6 -12Z',sun))+dot(0,0,10,amber,ink,2)+dot(0,0,5,steel,ink,2)
 if(i==1)return rect(-44,-12,46,24,4,alloy,ink,4)+rect(-22,-28,42,56,5,chrome,ink,4)+
 rect(7,-32,20,64,4,amber,ink,4)+many(3,j=>path(`M9 ${j*17-24} l16 7 v8 l-16 -7Z`,ink))+bolt(-7,-16)+bolt(-7,16)
 return rect(-39,-18,49,36,7,steel,ink,4)+rect(-29,-12,44,24,5,glass,ink,3)+
 many(3,j=>line(`M${j*10-21} -6 v12`,ice,4))+rect(5,-23,19,46,5,alloy,ink,4)+rect(16,-15,11,30,3,ink)+rect(20,-10,4,20,1,ice)
}
for(let i=0;i<3;i++){
 for(let t=0;t<2;t++)render('body'+i+t,256,200,at(128,100,chassis(i,t)),3)
 render('tire'+i,68,68,at(34,34,wheel(i)),3)
 render('tool'+i,96,84,at(48,42,weapon(i)),3)
}
const icon=rect(0,0,256,256,0,grad('pop',['#ffcf42','#f54e29']))+group('rotate(-12 128 128)',at(115,124,pilot(0),2.95))+at(201,228,weapon(0),1.84)
render('',256,256,icon,4,'ios/SkyRivet/Images.xcassets/AppIcon.appiconset/icon.png')
render('',256,256,icon,1,'android/app/src/main/res/drawable-nodpi/appicon.png')
render('coin',48,48,at(24,24,dot(0,0,21,amber,ink,3)+dot(0,0,15,'#ec7921',snow,2)+path('M-4 -11 H9 L3 -3 H9 L-6 12 -2 2 H-9Z','#fff6ad')))
render('mark',92,72,group('translate(4 0) skewX(-10)',path('M8 15 H74 L86 28 51 65 H27 L39 51 H20 L13 42 H48 L56 33 H19Z',sun,ink,5)+path('M12 19 H71 L78 25 H17Z',snow)))
render('shadow',360,50,ell(180,25,179,23,'#11213b'))
render('beam',70,24,rect(4,4,60,16,8,'#197dba')+rect(9,7,54,10,5,ice)+rect(24,9,37,6,3,snow))
const sky=grad('sky',['#204d91','#408dd0','#8fe1ec','#ffe4b5','#e79ba7','#5362a0'])
function clouds(fill,base,k){
 return many(14,i=>{
   const y=base+Math.sin(i*2.2)*49
   return at(i*151-80,y, path('M-188 90 Q-190 23 -83 36 Q-73 -4 -24 0 C3 -121 141 -91 132 5 Q220 -7 239 65 L284 440 H-188Z',fill),k*(1+(i%4)*.11))
 })
}
function tower(h,c){
 return rect(-33,0,66,h,4,c)+rect(-48,34,96,30,4,c)+rect(-26,-64,52,74,6,c)+
 rect(-8,-97,16,63,5,c)+line('M0 -174 V-92 M-20 -120 v72',c,4)+dot(0,-174,4,snow)+
 many(8,i=>rect(-27,80+i*22,54,8,0,'#99c8d6'))+rect(-57,35,114,5,2,snow)
}
const cable=(x)=>line('M'+x+' 351 q165 193 330 0', '#5489ad',5)+many(10,j=>line('M'+(x+j*33)+' '+(351+386*j/10*(1-j/10))+' V490','#5489ad',3))
let back=rect(0,0,1920,1080,0,sky)
back+=at(817,394,dot(0,0,150,'#fff4c6'),1,.12)+at(817,394,dot(0,0,115,'#fff4c6'),1,.24)+dot(817,394,91,'#fff9d2')
back+=many(23,i=>at(i*83,264+108*Math.sin(i*21),path('M0 9 L108 3 160 6 101 9Z',snow),1+(i%3)*.7,.32))
back+=clouds('#fff5dc',494,.9)+clouds('#ffd7ba',532,.96)+clouds('#dfa9ad',590,.9)
back+=many(20,i=>at(i*107,566+Math.sin(i*34)*78,tower(310,'#89adc8'),.35+(i%7)*.08,.75))
back+=many(6,i=>cable(i*330))+rect(0,486,1920,10,0,'#5888ad')
back+=many(7,i=>at(i*330,418,tower(510,'#5183a6'),.84))
back+=clouds('#b0d5dc',628,1)+clouds('#86b3ce',672,1)+clouds('#5081a8',754,1.25)
back+=many(10,i=>at(i*209,830+Math.sin(i*77)*55,tower(480,'#34587e'),1.13))
back+=rect(0,890,1920,190,0,'#233b61')
for(let j=0;j<5;++j)back+=at(886+j*25,346+Math.cos(j*2)*15,line('M0 0 q6 -1 10 6 q4 -8 11 -9','#356386',2),.6+j%3*.21)
render('sky',1920,1080,back,1.5)
let dirigible=path('M-68 7 L-89 -30 H-70 L-41 -7 -44 17 -80 28 -86 26Z','#d74f3d',ink,3)+
rect(-28,16,59,24,8,steel,ink,3)+rect(-13,24,33,9,4,ice,ink,2)+
ell(0,0,76,31,ink)+ell(0,-1,73,29,enamel)+path('M-71 -1 Q0 19 72 -1 Q66 17 37 23 H-37 Q-65 17 -71 -1',red)+
line('M-36 -25 Q-53 -3 -36 23 M35 -25 Q53 -3 35 23',red,6)+line('M-20 -18 H18',snow,5)+
path('M-11 -12 H15 L6 -3 -16 -3Z',ink)+line('M-96 -10 V16',ink,4)+rect(-100,0,29,7,2,steel,ink,2)
render('blimp',210,100,at(110,45,dirigible))
const deck=grad('deck',['#92aec4','#6888a6','#3d557a'])
const hazard=(w)=>many(w,j=>path('M'+j*34+' 0 h18 l-11 16 h-18Z',sun))
function pier(w){
 return rect(0,0,w,160,0,ink)+rect(0,0,w,13,0,snow)+rect(0,9,w,11,0,steel)+
 many(Math.ceil(w/128),j=>at(j*128,18,rect(2,1,124,44,3,'#314964')+rect(4,1,120,4,2,'#7695ad')+bolt(11,13)+bolt(112,13)+
 rect(23,10,80,20,4,ink)+rect(28,14,70,8,3,j%3?steel:ice)))+
 at(12,70,hazard(Math.round(w/34)))+rect(0,96,w,65,0,'#233756')+
 many(Math.ceil(w/90),j=>line('M'+(j*90)+' 104 l50 55 h28 l-50 -55Z',ink,8))
}
render('track',1920,360,pier(1920)+rect(0,160,1920,200,0,'#13213b'),1.5)
let stand=path('M37 57 L105 13 H551 L623 57 V78 L576 112 H90 L37 78Z',ink,ink,5)+
path('M39 52 L107 11 H549 L621 52 561 85 H99Z',deck,ink,5)+
line('M56 47 L111 15 H544 L604 48',snow,4)+line('M44 55 L102 85 H558 L617 55',ice,4)+
many(9,j=>path('M'+(123+j*50)+' 68 h30 l-6 8 h-30Z',sun))+
many(7,j=>at(106+j*65,94,rect(0,0,55,11,2,steel)+rect(2,3,49,6,1,j==3?ice:'#344660')))
render('stand',660,124,stand)
function panel(name,w,h,color,edge,top){
 const p=(x,y,w,h,k)=>`M${x+k} ${y} h${w-2*k} l${k} ${k} v${h-2*k} l-${k} ${k} h-${w-2*k} l-${k} -${k} v-${h-2*k}Z`
 render(name,w,h,path(p(1,5,w-2,h-6,15),'#101b31')+path(p(2,2,w-4,h-10,14),color,edge,3)+line('M19 6 H'+(w-20),top,2))
}
panel('board',504,444,grad('navy',['#2b4262','#1b2a48']),ink,'#62829e')
panel('tile',456,91,'#374f6d','#172842','#526e8b')
panel('flat',228,86,'#283f61',ink,'#58789d')
panel('go',304,94,amber,ink,'#fff9ba')
panel('stats',584,102,'#1b2d4b',ink,'#547298')
panel('mini',90,76,'#263c5a',ink,'#496587')
panel('dialog',720,504,grad('modal',['#304b6d','#15243e']),ink,'#87adbd')
render('arrow',40,48,line('M12 7 L28 24 12 41',snow,7))
render('double',56,48,line('M7 8 L21 24 7 40 M27 8 L41 24 27 40',ink,8))
render('spark',48,48,path('M24 0 L29 17 47 24 29 28 24 48 19 29 0 24 18 18Z','#ffed85'))
// Workshop, league and arena additions.
const coral='#ff7056',violet='#8c76e7'
render('tool3',96,84,at(48,42,
 many(2,i=>at(1,i?13:-13,rect(-36,-11,66,21,4,chrome,ink,4)+rect(12,-13,22,25,4,amber,ink,4)+rect(26,-8,11,16,2,ink)+line('M-23 -3 H4',ice,4)))+
 rect(-38,-28,14,56,5,steel,ink,3)+bolt(-31,17)+bolt(-31,-17)),3)
render('tool4',96,84,at(48,42,rect(-44,-10,40,20,4,chrome,ink,4)+path('M-25 -29 L-5 -17 37 17 39 26 -26 17Z',amber,ink,4)+
 path('M-20 -17 L-8 -8 -16 17 -24 16Z M1 -1 L11 7 5 19 -6 18Z',ink)+line('M-23 -28 L40 20',snow,4)+dot(-23,0,11,steel,ink,3)+bolt(-23,0)),3)
render('mod0',72,72,dot(36,36,25,'#2a3f5b','#7391ae',3)+line('M24 36 H48 M36 24 V48',snow,5))
render('mod1',72,72,path('M36 5 L64 15 V32 Q63 53 36 67 Q9 53 8 32 V15Z',chrome,ink,4)+path('M36 14 L56 21 V33 Q55 46 36 57 Q17 46 16 33 V21Z',ice,ink,3)+path('M36 18 V52 Q19 42 20 27 V24Z','#3988b8'))
render('mod2',72,72,rect(18,21,48,31,9,amber,ink,4)+rect(14,17,15,39,5,chrome,ink,4)+
 path('M13 25 L3 36 13 47Z',coral,ink,3)+line('M39 30 l6 6 -6 6 M50 30 l6 6 -6 6',ink,4))
render('mod3',72,72,rect(8,11,56,51,10,enamel,ink,4)+rect(26,6,20,7,2,chrome,ink,3)+rect(29,17,14,37,2,red)+rect(18,29,36,14,2,red)+bolt(16,19)+bolt(56,54))
render('shield',316,226,group('',ell(158,113,151,106,ice),.17)+`<ellipse cx="158" cy="113" rx="151" ry="106" stroke="${ice}" stroke-width="4" fill="none" stroke-dasharray="42 5"/>`)
render('flame',114,46,path('M112 6 L7 16 48 24 0 34 112 40Z',red)+path('M110 14 L38 18 78 24 47 31 110 34Z',sun)+path('M110 18 L73 23 110 30Z',snow))
render('gate',92,244,rect(11,3,78,241,9,chrome,ink,5)+rect(24,11,61,230,4,ink)+
 many(6,i=>path('M28 '+(18+35*i)+' l52 16 v19 l-52 -16Z',i%2?coral:sun))+rect(77,8,12,226,3,red,ink,3)+line('M83 19 V217','#ffdc86',3))
render('crate',124,106,rect(8,18,108,81,9,'#d7702e',ink,6)+rect(5,10,114,40,7,amber,ink,6)+
 rect(15,55,94,35,3,'#ac4b30')+many(2,i=>at(22+i*80,0,rect(-7,7,14,93,3,chrome,ink,4)+bolt(0,21)+bolt(0,85)))+
 path('M39 37 H85 V65 L62 80 39 65Z',glass,ink,4)+path('M59 42 H75 L65 53 H74 L54 70 58 58 H49Z',ice))
render('cup',100,100,line('M24 20 H7 Q6 49 33 49 M76 20 H93 Q94 49 67 49',ink,12)+
 line('M24 20 H7 Q6 49 33 49 M76 20 H93 Q94 49 67 49',sun,5)+path('M18 9 H82 Q83 54 56 64 V77 H70 L77 90 H23 L30 77 H44 V64 Q17 54 18 9Z',amber,ink,5)+
 path('M50 17 L55 28 68 29 58 38 61 51 50 44 39 51 42 38 32 29 45 28Z',snow)+line('M22 13 H78',snow,4))
render('bolt',60,64,path('M25 4 H53 L35 24 H53 L13 60 23 37 H7Z',amber,ink,4))
render('wrench',76,76,path('M30 37 Q22 4 52 8 L40 21 54 35 68 23 Q72 53 43 49 L23 70 Q11 74 6 59Z',alloy,ink,4)+dot(18,59,5,ink))
panel('selected',192,92,grad('green',['#237884','#134c61']),ice,'#8effeb')
panel('locker',1060,596,grad('blueblack',['#293e5e','#16253f']),ink,'#758eaa')
panel('part',182,168,grad('partblue',['#435f81','#263d5c']),ink,'#83a9c7')
panel('pick',182,168,grad('partteal',['#28838b','#124764']),ice,'#96fff2')
const night=grad('night',['#13173c','#37488f','#896fae','#ff9e81','#e78875','#183457'])
const dusk=grad('dusk',['#323067','#a15e90','#f59e6b','#ffe0a5','#d97060','#3d4771'])
for(let i=0;i<2;i++){
 let bg=back.replace('url(#sky)',i?'url(#night)':'url(#dusk)')
 bg=bg.replaceAll('#fff5dc',i?'#c7adcf':'#fed393').replaceAll('#ffd7ba',i?'#ae89b9':'#f7a17f').replaceAll('#b0d5dc',i?'#857ab1':'#deb1ae').replaceAll('#86b3ce',i?'#525f9a':'#ac7894').replaceAll('#5183a6',i?'#2c3877':'#764968').replaceAll('#5081a8',i?'#35457b':'#684879')
 if(i)bg+=many(56,j=>dot(j*67%1920,160+j*157%195,j%3+1,snow))
 render('arena'+(i+1),1920,1080,bg,1.25)
}

// Ceramic circuit carriers with gold contacts and a backlit status pictogram.
const tints = ['#91acbf','#ffb02e','#46e3ca','#b99aff','#ff6c4a']
const glyphs = [
  line('M-13 0H13 M0 -13V13',snow,6),
  path('M-5 -21 L12 -21 3 -4 17 -4 -9 23 -3 6 -16 6Z',sun,'#fff3b3',2),
  path('M-17 -12 L0 -20 17 -12 15 6 Q12 14 0 21 Q-12 14 -15 6Z',ice,snow,2)+line('M0 -12V12 M-11 -7L0 -2 11 -7','#246a86',4),
  line('M-19 -3 Q0 -22 19 -3 M-11 5 Q0 -7 11 5','#e1beff',5)+dot(0,13,4,snow)+line('M-11 20L12 -19',tints[3],4),
  path('M-20 17 L-7 -4 -20 -17 -6 -17 7 -4 -6 17Z M0 17 L13 -4 0 -17 13 -17 25 -4 12 17Z','#ff8352',snow,1.7)
]
for (let i=0;i<5;i++){
 const glow=tints[i]
 let pins=spin(4,many(4,k=>rect(k*12-22,-51,8,18,2,amber,ink,2)))
 let face=rect(-40,-40,80,83,13,chrome,ink,5)+rect(-36,-36,72,71,10,'#2b425d',ink,3)
 face+=path('M-22 -30H22L31 -21V21L22 30H-22L-31 21V-21Z',glass,glow,3)
 face+=spin(4,bolt(-32,-32))+line('M-11 36H11',glow,3)+glyphs[i]
 render('chip'+i,112,112,at(56,55,pins+face))
}
const banner=path('M-48 -18H-22L-9 2H-30Z M-47 1H-25L-9 20H-30Z M48 -18H22L9 2H30Z M47 1H25L9 20H30Z',amber,ink,4)
render('relay',112,90,at(56,44,banner+path('M0 -35L29 -19V10L0 35 -29 10V-19Z',amber,ink,5)+path('M0 -25L20 -13V6L0 23 -20 6V-13Z',glass,ink,3)+at(-1,1,glyphs[4],.7)))
render('shock',144,144,at(72,72,dot(0,0,57,'none',snow,5)+spin(12,path('M-3 -52L0 -71 3 -52Z',sun))))
render('vapor',90,64,at(45,33,ell(-16,4,26,16,'#c8dce7')+dot(4,-5,23,'#e3f4fa')+dot(25,6,16,'#edf5ed')))

// A counterweighted short barrel on a toothed elevation pivot.
const tube=rect(-30,-18,56,36,7,chrome,ink,4)+rect(-18,-15,43,30,3,glass,ink,3)+
  many(3,k=>line('M'+(k*9-11)+' -9V9',sun,4))+
  rect(13,-22,16,44,4,amber,ink,4)+rect(27,-17,9,34,3,steel,ink,3)+line('M31 -10V10',ink,4)
const pivot=dot(-14,11,19,alloy,ink,4)+dot(-14,11,12,glass,ink,3)+dot(-14,11,6,sun,ink,2)
render('tool5',96,90,at(48,45,rect(-37,12,55,17,4,chrome,ink,4)+group('rotate(-43)',tube)+pivot),3)
render('shell',68,40,at(34,20,path('M-32 0L-12 -10 -17 -15 7 -11 10 10 -13 15 -11 9Z',red)+
  path('M-28 0L-5 -7 9 6Z',sun)+dot(12,0,15,amber,ink,3)+dot(14,0,9,'#fa6935',ink,2)+dot(16,-4,4,snow)),3)
render('rail',52,430,rect(4,3,44,424,9,'#b92232',ink,4)+rect(25,9,22,412,5,'#ff5537')+
  many(12,j=>path('M10 '+(j*34+9)+'l26 14 -26 14 9 -14Z',sun))+
  line('M42 11V417','#ffffca',6)+line('M47 10V420','#ff9e51',3))

// Wide twin-fin keel, soft coil wheels and spiked high-torque rims.
for(let t=0;t<2;t++){
 const [a,b,c,d]=palettes[t]
 const fins=path('M-96 -15L-114 -72 -90 -68 -40 -16Z M-71 -19L-87 -60 -67 -56 -31 -18Z',a,ink,4)+
   path('M-105 -61L-91 -57 -67 -31 -98 -41Z',d)+line('M-101 -30L-67 -17',ice,4)
 const keel=path('M-110 -27L-71 -32 50 -22 111 8 93 28H-86Z',c,ink,5)+
   path('M-104 -23L-72 -28 51 -18 102 7 58 12 -77 13Z',a)+
   line('M-92 -23L-66 -26 44 -18',b,5)+path('M-55 -24L-32 -22 -52 10 -77 11Z M-24 -22L-15 -21 -32 10 -43 10Z',snow)+
   rect(16,-11,46,22,7,glass,ink,3)+many(4,j=>line('M'+(24+9*j)+' -6l4 11',ice,3))+
   path('M62 -10L95 5 72 6Z',sun,ink,3)+line('M-47 20H47',ink,5)+bolt(-88,-12)+bolt(-15,3)+bolt(83,18)
 render('body3'+t,256,200,at(128,100,fins+at(-14,-53,pilot(t),.92)+keel),3)
}
render('tire3',74,74,at(37,37,dot(0,0,30,ink)+spin(12,path('M-6 -26L-7 -33 2 -35 7 -26Z',chrome,ink,2))+
 dot(0,0,23,steel,ink,3)+dot(0,0,17,glass,ink,3)+spin(6,rect(-3,-20,6,13,2,sun,ink,1.5))+dot(0,0,9,amber,ink,3)+bolt(0,0)),3)
render('tire4',74,74,at(37,37,dot(0,0,34,glass,ink,4)+dot(0,0,27,ink,chrome,4)+
 spin(6,line('M-4 -10L3 -12 -4 -16 3 -20 -4 -24',ice,3))+dot(0,0,10,alloy,ink,3)+bolt(0,0)),3)
render('mod4',78,78,at(39,39,group('rotate(-30)',line('M-20 -17V3 A20 20 0 0 0 20 3V-17',ink,24)+
 line('M-20 -17V3 A20 20 0 0 0 20 3V-17','#ec5848',16)+many(2,j=>rect(j*40-30,-23,20,16,3,chrome,ink,3))+
 path('M-3 -28L7 -28 0 -15H8L-5 0 -2 -12H-10Z',sun,ink,2))),3)
render('mod5',78,78,at(39,39,group('rotate(-27)',rect(-4,-35,8,70,4,amber,ink,3)+dot(0,0,25,glass,ink,4)+
 dot(0,0,20,'none',ice,3)+dot(0,0,10,amber,ink,3)+group('rotate(18)',path('M-34 1 Q0 13 34 1 Q8 27 -34 1Z',chrome,ink,3))+
 dot(0,0,4,snow))),3)

// Prism emitter, contact spring, helical bit and a single-use jump bellows.
const ruby=grad('ruby',['#ffe7ed','#ff6182','#ed2c60','#952196'])
render('tool6',96,88,at(48,44,rect(-39,-18,43,36,7,chrome,ink,4)+
 rect(-30,-13,41,26,5,glass,ink,3)+many(3,i=>line('M'+(i*10-22)+' -7V7','#ff75ac',5))+
 path('M4 -23L29 -16 40 0 29 16 4 23Z',ruby,ink,4)+path('M11 -14L29 -11 33 0 26 6Z','#fff4e2')+
 rect(-3,-26,13,52,4,amber,ink,3)+line('M16 0H33','#ffefcc',3)),3)
const springWire='M-19 1L-15 -13 -7 13 0 -13 7 13 15 -13 19 1'
render('mod6',90,74,at(45,37,rect(-39,-24,16,48,5,chrome,ink,3)+rect(-28,-9,53,18,3,glass,ink,3)+
 line(springWire,ink,10)+line(springWire,ice,5)+rect(18,-30,22,60,4,amber,ink,4)+
 many(3,j=>path('M21 '+(j*16-26)+'l16 7v8l-16 -7Z',ink))+bolt(-31,-15)+bolt(-31,15)),3)
render('tool7',96,84,at(48,42,rect(-39,-22,25,44,6,glass,ink,4)+
 path('M-17 -23L45 0 -17 23Z',alloy,ink,4)+path('M-14 -18L-2 -15 -14 21 -25 24Z M5 -13L15 -9 7 14 -4 18Z M22 -7L30 -4 26 8 17 11Z',amber,ink,2.6)+rect(-36,-26,10,52,3,chrome,ink,3)),3)
render('mod7',76,76,at(38,38,rect(-14,-30,28,35,8,chrome,ink,3)+
 many(3,i=>rect(-23,-12+10*i,46,14,7,i%2?ice:steel,ink,3))+
 rect(-29,17,58,12,4,amber,ink,4)+path('M0 -34L20 -14H10V-4H-10V-14H-20Z',amber,ink,3)),3)
render('laser',160,34,rect(1,1,158,32,16,'#ff2f9433')+rect(1,6,158,22,11,'#ff226a77')+
 rect(0,11,160,12,6,'#ff4979')+rect(1,15,158,5,2,'#fff9e4'))
render('arc',80,368,many(6,i=>group('translate(0 '+(i*60)+')',path('M16 1L49 14 30 29 68 39 21 61 44 42 9 33 34 17Z','#fff8c6','#ff7544',2))))
const wave=grad('wave',['#ff875b','#ffc33d','#ff5635'])
render('warning',146,72,many(3,i=>group('translate('+(i*44+6)+' 3)',path('M0 3H21L47 33 21 63H0L25 33Z',wave,ink,4),.52+.24*i)))
