W,H=1600,1060
BG='#111216'; FG='#e8e8ec'; MUT='#9a9aa6'; PINK='#ff4fa3'; RED='#e0453f'; BLK='#9a9aa6'; GRN='#3fbf6f'; BLU='#4f8fe0'; YEL='#e8c23a'; ORG='#f08a3c'; GRY='#6f6f7a'
out=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" font-family="Inter, Segoe UI, Arial, sans-serif">',f'<rect width="{W}" height="{H}" fill="{BG}"/>',
 f'<text x="40" y="50" fill="{FG}" font-size="30"><tspan font-weight="400">c</tspan><tspan font-weight="800" fill="#d23b4e">LOVER</tspan><tspan font-weight="700"> wiring, rev 5</tspan></text>',
 f'<text x="40" y="78" fill="{MUT}" font-size="16">The ESP32-S3 drives the DM542TE directly at 3.3 V. There is no level shifter in this build. Pin names are as printed on the boards.</text>']
def box(x,y,w,h,title,sub=None,color=FG):
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="#1c1d23" stroke="{color}" stroke-width="2"/>')
    out.append(f'<text x="{x+14}" y="{y+28}" fill="{color}" font-size="18" font-weight="700">{title}</text>')
    if sub: out.append(f'<text x="{x+14}" y="{y+49}" fill="{MUT}" font-size="13">{sub}</text>')
def pin(x,y,label,side,color=FG):
    out.append(f'<circle cx="{x}" cy="{y}" r="6" fill="{BG}" stroke="{color}" stroke-width="2"/>')
    if side=='r': out.append(f'<text x="{x-14}" y="{y+5}" fill="{FG}" font-size="14" text-anchor="end">{label}</text>')
    elif side=='l': out.append(f'<text x="{x+14}" y="{y+5}" fill="{FG}" font-size="14">{label}</text>')
    elif side=='b': out.append(f'<text x="{x}" y="{y-12}" fill="{FG}" font-size="13" text-anchor="middle">{label}</text>')
    elif side=='t': out.append(f'<text x="{x}" y="{y+22}" fill="{FG}" font-size="13" text-anchor="middle">{label}</text>')
def wire(pts,color,lw=3,dash=False):
    d=' '.join(('M' if i==0 else 'L')+f'{x},{y}' for i,(x,y) in enumerate(pts)); extra=' stroke-dasharray="7 5"' if dash else ''
    out.append(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{lw}" stroke-linejoin="round"{extra}/>')
def note(x,y,t,color=MUT,size=13,anchor='start'): out.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}" text-anchor="{anchor}">{t}</text>')
def tag(x,y,t,color): out.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="12" text-anchor="middle">{t}</text>')
# row 1: mains, PSU, rocker, driver
box(40,120,220,120,'Mains in','AC cord (cut PC cord)'); pin(260,180,'L','r'); pin(260,205,'N','r'); pin(260,230,'earth','r')
box(340,120,260,160,'Mean Well LRS-350-36','36 V 9.7 A, in its own printed box'); pin(340,180,'L','l'); pin(340,205,'N','l'); pin(340,230,'FG','l'); pin(600,195,'+V','r'); pin(600,245,'-V','r')
wire([(260,180),(340,180)],ORG); wire([(260,205),(340,205)],BLU); wire([(260,230),(340,230)],GRN)
note(340,305,'Set the trim pot to 36.0 V before connecting anything else. Keep the PSU box closed in use.')
box(700,120,220,160,'Rocker switch, DPST','rear panel, switches BOTH legs'); pin(700,195,'+ in','l'); pin(700,245,'- in','l'); pin(920,195,'+ out','r'); pin(920,245,'- out','r')
wire([(600,195),(625,195)],RED); wire([(675,195),(700,195)],RED); out.append(f'<rect x="625" y="185" width="50" height="20" rx="4" fill="none" stroke="{PINK}" stroke-width="2" stroke-dasharray="4 3"/>'); tag(650,178,'a fuse goes here',PINK)
wire([(600,245),(700,245)],BLK); tag(650,261,'0 V',MUT)
box(1200,120,340,370,'DM542TE stepper driver','bay floor, terminals toward the board')
pin(1200,195,'VDC+  (36 V)','l'); pin(1200,230,'GND','l')
for i,l in enumerate(['PUL+','PUL-','DIR+','DIR-','ENA+','ENA-']): pin(1200,320+i*28,l,'l')
for i,l in enumerate(['A+','A-','B+','B-']): pin(1260+i*70,490,l,'b')
wire([(920,195),(1200,195)],RED); tag(1060,189,'36 V',RED)
wire([(920,245),(1180,245),(1180,230),(1200,230)],BLK)
# buck under the rocker
box(700,380,220,150,'Buck converter 5 V 8 A','15 to 90 V in, potted'); pin(700,445,'IN+','l'); pin(700,495,'IN-','l'); pin(920,445,'OUT+ (yellow)','r'); pin(920,495,'OUT- (black)','r')
wire([(960,195),(960,340),(660,340),(660,445),(700,445)],RED,2); wire([(1000,245),(1000,350),(650,350),(650,495),(700,495)],BLK,2)
note(700,556,'Meter the output at 5.0 V before connecting the board.'); note(700,574,'Input wire colors as printed on its label.')
# motor under driver
box(1200,590,340,100,'NEMA 23 motor (23HS30)','3 bolts; leads face the rear, out the 4th flange hole')
cols=[BLK,GRN,RED,BLU]; names=['black','green','red','blue']
for i in range(4): pin(1260+i*70,590,names[i],'b'); wire([(1260+i*70,490),(1260+i*70,590)],cols[i])
# ESP32 centre bottom
box(620,620,340,370,'ESP32-S3 DevKit (N16R8)','pins as printed; onboard RGB LED lights the clover in the lid')
lp=['5V','G  (USB end)','3V3','4','5','6','7']; ly=[680,710,740,770,800,830,860]
for l,y in zip(lp,ly): pin(620,y,l,'l')
rp=['39','40','41','G  (antenna end)']; ry=[680,710,740,770]
for l,y in zip(rp,ry): pin(960,y,l,'r')
note(634,960,'Powered from the buck. USB is for the first flash only; updates go over Wi-Fi.',MUT,12)
# buck -> board
wire([(920,445),(980,445),(980,600),(580,600),(580,680),(620,680)],YEL); tag(780,594,'5 V',YEL)
wire([(920,495),(990,495),(990,610),(570,610),(570,710),(620,710)],BLK)
# board -> driver signals
wire([(960,680),(1100,680),(1100,320),(1200,320)],PINK,2); tag(1130,312,'STEP',PINK)
wire([(960,710),(1120,710),(1120,376),(1200,376)],PINK,2); tag(1150,368,'DIR',PINK)
wire([(960,740),(1140,740),(1140,432),(1200,432)],PINK,2); tag(1170,424,'EN',PINK)
wire([(960,770),(1160,770),(1160,348),(1200,348)],BLK,2); wire([(1160,404),(1200,404)],BLK,2); wire([(1160,460),(1200,460)],BLK,2)
note(620,1012,'39 STEP, 40 DIR, 41 EN (high = motor disabled). PUL-, DIR-, ENA- all go to the board ground.',MUT,12)
# hall
box(40,640,260,150,'Hall sensor KY-003 (A3144)','on the printed stand, element toward the magnet'); pin(300,700,'S','r'); pin(300,740,'+','r'); pin(300,780,'-','r')
wire([(300,700),(500,700),(500,860),(620,860)],PINK,2); tag(400,694,'S to 7',PINK)
wire([(300,740),(540,740),(540,680),(620,680)],YEL,2); wire([(300,780),(520,780),(520,710),(620,710)],BLK,2)
out.append(f'<rect x="411" y="730" width="18" height="40" fill="#2a2a33" stroke="{FG}" stroke-width="2"/>'); wire([(420,700),(420,730)],FG,2); wire([(420,770),(420,780)],FG,2); note(436,755,'22 kΩ',FG,12)
note(40,812,'The resistor from S to ground forms a divider with the module pull up:',MUT,12); note(40,828,'S reads about 3 V with no magnet, near 0 V with the magnet present.',MUT,12)
# mic
box(40,880,260,150,'INMP441 mic (optional)','no function in v0.8, reserved')
ml=['VDD','SCK','WS','SD','GND + L/R']; my=[925,945,965,985,1005]
for l,y in zip(ml,my): pin(300,y,l,'r')
wire([(300,925),(460,925),(460,740),(620,740)],GRY,1.5); wire([(300,945),(470,945),(470,770),(620,770)],GRY,1.5); wire([(300,965),(480,965),(480,800),(620,800)],GRY,1.5); wire([(300,985),(490,985),(490,830),(620,830)],GRY,1.5); wire([(300,1005),(520,1005),(520,780)],GRY,1.5)
note(40,1048,'VDD to 3V3, SCK to 4, WS to 5, SD to 6, GND and L/R to G.',MUT,12)
# DIP table
box(1200,740,340,290,'DM542TE DIP switches','as used; no missed steps at 1200 mm/s')
rows=[('SW1 off, SW2 on, SW3 on','3.8 A peak (2.7 A RMS)'),('SW4 off','half current at standstill'),('SW5 off, SW6 off, SW7 on, SW8 on','1600 pulses per rev')]
for i,(a,b) in enumerate(rows): note(1214,810+i*30,a,FG,13); note(1214,826+i*30,b,MUT,12)
note(1214,920,'If the motor runs hot, start at 2.0 A peak and raise it',MUT,12); note(1214,936,'only if it skips steps.',MUT,12)
note(1214,972,'Wire gauge: 18 AWG for the 36 V run and the motor,',MUT,12); note(1214,988,'22 to 24 AWG for signals.',MUT,12)
out.append('</svg>'); open('wiring_rev5.svg','w').write('\n'.join(out)); print('ok')
