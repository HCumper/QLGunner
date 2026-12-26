"""Build original pixel art for QMAC. No runtime files other than the job."""
import math
import random
import struct
import sys
from pathlib import Path

navy, shadow, white, gold = "101928", "172336", "fff0cc", "ffbf47"
steel, blue, teal = "405571", "98b9c9", "65f0df"
gun_centres = (100, 300, 500, 700)

# Each character is five columns, most significant pixel at the top.
glyphs = dict(zip("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-/", [
    "3f4848483f","7f49494936","3e41414122","7f4141221c","7f49494941","7f48484840",
    "3e4145492e","7f0808087f","41417f4141","0201417e40","7f08142241","7f01010101",
    "7f2010207f","7f2010087f","3e4141413e","7f48484830","3e4145423d","7f484c4a31",
    "3249494926","40407f4040","7e0101017e","7c0201027c","7e0106017e","6314081463",
    "7008070870","4345495161","3e4549513e","00217f0100","2345494931","2241494936",
    "0c14247f04","7249494946","3e49494926","4047485060","3649494936","324949493e",
    "0808080808","0304081060"]))


class Bitmap:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.data = [[None]*w for _ in range(h)]

    def rect(self, x, y, w, h, c):
        lo, hi = max(0, x), min(x+w, self.w)
        if lo < hi:
            for row in self.data[max(0, y):max(0, y+h)]:
                row[lo:hi] = [c]*(hi-lo)

    def line(self, x, y, u, v, c, s=1):
        n = max(abs(u-x), abs(v-y), 1)
        for i in range(n+1):
            self.rect(round(x+(u-x)*i/n), round(y+(v-y)*i/n), s, s, c)

    def disk(self, x, y, radius, c):
        for j in range(-radius, radius+1):
            half = round(math.sqrt(radius*radius-j*j))
            self.rect(x-half, y+j, 2*half+1, 1, c)

    def text(self, x, y, string, c, scale=1, bold=0):
        for char in string:
            if char != " ":
                for i, col in enumerate(bytes.fromhex(glyphs[char])):
                    for j in range(7):
                        if col & (64 >> j):
                            self.rect(x+i*scale, y+j*scale, scale+bold, scale, c)
            x += scale*6+bold

    def runs(self):
        for y, row in enumerate(self.data):
            x = 0
            while x < self.w:
                end = x+1
                while end < self.w and row[end] == row[x]:
                    end += 1
                if row[x]:
                    yield x, y, end-x, row[x]
                x = end


def rgb(colour):
    n = int(colour, 16)
    return struct.pack("<H", (n >> 8 & 0xf800) | (n >> 5 & 0x7e0) | (n >> 3 & 31))


def blend(c1, c2, t):
    return bytes(round(a*(1-t)+b*t) for a,b in zip(bytes.fromhex(c1), bytes.fromhex(c2))).hex()


def landscape(stage):
    rng = random.Random(1943)
    b = Bitmap(400, 300)
    levels = list(zip((0,62,114,155,195,300), (
        ("175ba2","448fc6","76bddb","b1dfed","ffefd1","85bacc"),
        ("29416a","696ca0","d38295","ffaf77","ffd683","ef9373"),
        ("161940","343670","77588c","c26d8b","fb9964","844963"),
        ("050c25","101b40","1b3058","304776","49638b","1c3150"))[stage]))
    for (y0, c0), (y1, c1) in zip(levels, levels[1:]):
        for y in range(y0, y1):
            b.rect(0, y, 400, 1, blend(c0, c1, (y-y0)/(y1-y0)))
    if stage >= 2:
        stars = random.Random(49)
        for i in range(119 if stage == 3 else 35):
            x,y = stars.randrange(400), stars.randrange(28,137)
            b.rect(x,y,1,1,stars.choice(("bde6ff","577ca8","8f9bc5")))
            if i%18 == 0:
                b.rect(x-1,y,3,1,"8f9bc5")
                b.rect(x,y-1,1,3,"e6f6ff")
    if stage == 3:
        for radius,c in [(25,"21365c"),(21,"36507b"),(17,"6f91b8"),(15,"dfecfb")]:
            b.disk(294,73,radius,c)
        for dx,dy,r in [(-6,6,4),(2,8,2),(7,-6,3),(-5,-9,2)]:
            b.disk(294+dx,73+dy,r,"bed4e9")
    else:
        colours = (("83cce2","a0daeb","faf4bf","ffffed"),
                   ("ffa871","ffb76a","ffcd73","fff19d"),
                   ("ee826b","ff905a","ffae67","ffd991"))[stage]
        for r,c in zip((34,30,27,24),colours):
            b.disk(290,(72,144,186)[stage],r,c)
        if stage == 1:
            for y,x,w in [(141,258,17),(152,287,52),(157,249,48),(165,260,83)]:
                b.rect(x,y,w,1,"ffbe72")
    sky = b
    b = Bitmap(400,300)
    for layer, (top, amp, c, light) in enumerate([
            (185, 28, "9a6178", "c4787c"), (202, 24, "604e71", "815975"),
            (217, 23, "393c60", "4e4767")]):
        heights = []
        drift = 0
        for x in range(400):
            drift = .86*drift + rng.uniform(-1.7,1.7)
            z = math.sin(x*.034+2*layer)*.52+math.sin(x*.078+layer)*.22+math.cos(x*.116)*.09
            h = round(top+amp*z+drift)
            heights.append(h)
            b.rect(x,h,1,300-h,c)
        for x,h in enumerate(heights[:-4]):
            if heights[x+4] > h+1:
                b.line(x,h,x-6,h+8,light)
    for y in range(218,253):
        b.rect(0,y,400,1,blend("c47780","45496c",(y-218)/35))
        for _ in range(8):
            b.rect(289+rng.randrange(-19,20),y,rng.randrange(1,16),1,rng.choice(["ffd686","ff9d68"]))
        for _ in range(9):
            b.rect(rng.randrange(400),y,rng.randrange(2,19),1,"754e70")
    for layer,c in enumerate(["303652","1d2940"]):
        for x in range(400):
            v = round(241+layer*10 - min(1,abs(x-260)/185)*28 + 4*math.sin(x*.065+layer))
            b.rect(x,v,1,300-v,c)
            if rng.random() < .24:
                h = rng.randint(3,12+layer*8)
                for dy in range(h):
                    radius = dy//4
                    b.rect(x-radius,v-h+dy,radius*2+1,1,c)
    # Use identical mountain silhouettes at all hours.
    tint, amount = (("367482",.47),("000000",0),("2c1947",.38),("06122e",.65))[stage]
    mapping = {}
    for y,row in enumerate(b.data):
        for x,c in enumerate(row):
            if not c:
                row[x] = sky.data[y][x]
                continue
            if c not in mapping:
                mapping[c] = blend(c,tint,amount)
            row[x] = mapping[c]
    for x in range(0,400,3):
        h = int(260+3*math.cos(x*.053))+rng.randrange(-2,2)
        b.rect(x,h,3,40,navy)
        b.rect(x,h,3,1,"58617a")
    for centre in gun_centres:
        x = centre // 2
        for j in range(13):
            w=22+j
            b.rect(x-w,254+j,2*w,1,navy)
            b.rect(x-w+3,254+j,2*w-6,1,steel if j<4 else "283750")
        b.rect(x-22,253,44,2,"a8b6c0")
        b.rect(x-22,255,44,1,"6a8195")
        for k in [-20,12]:
            for j in range(3):
                b.rect(x+k-j,259+j,9,1,shadow)
                b.rect(x+k-j,259+j,3,1,gold)
                b.rect(x+k-j+5,259+j,2,1,gold)
    # Instrument strip
    b.rect(0,0,400,26,navy)
    b.rect(0,25,400,1,"50617c")
    for x,label in [(34,"SCORE"),(98,"BEST"),(147,"WAVE"),(194,"ACCURACY"),
                    (245,"STREAK"),(290,"HITS"),(334,"SHOTS"),(377,"GUN")]:
        b.text(x-3*len(label),3,label,gold if label in ("SCORE","GUN") else blue)
    for x in (66,128,166,221,267,312,356):
        b.rect(x,4,1,17,steel)
    b.line(201,20,205,14,white)
    b.rect(201,14,2,2,white)
    b.rect(204,19,2,2,white)
    b.rect(0,277,400,23,navy)
    b.rect(0,277,400,1,steel)
    for x,button,label in [(10,0,"FIRE"),(62,1,"CHANGE GUN")]:
        b.rect(x,282,9,13,blue)
        b.rect(x+1,283,7,11,navy)
        b.rect(x+1+button*4,283,3,5,gold)
        b.rect(x+1,288,7,1,blue)
        b.text(x+15,285,label,white)
    b.text(160,285,"ANTI-AIRCRAFT",white,bold=1)
    b.text(258,285,"GUNNER",gold,bold=1)
    b.text(338,285,"P",gold,bold=1)
    b.text(351,285,"PAUSE",white)
    return b


def propeller(b,x,y,phase,radius):
    lean = (0,1,0,-1)[phase]
    h = (radius,radius-2,1,radius-2)[phase]
    b.line(x-lean,y-h,x+lean,y+h,navy)
    for sign in (-1,1):
        b.rect(x+sign*lean,y+sign*h,1,1,"ffdb87")
    b.rect(x-1,y,2,1,white)


def heavy(phase, damaged=False, indicators=True):
    b = Bitmap(72,32)
    olive, top, glass = "636945", "bfc58b", "9cefff"
    # Far wing, broad fin and tailplane.
    b.line(24,5,36,14,navy,5)
    b.line(25,6,38,14,olive,3)
    b.line(3,5,9,15,navy,5)
    b.line(5,6,12,14,olive,3)
    b.rect(4,7,6,2,"ef5843")
    b.rect(0,14,20,3,navy)
    b.rect(3,14,10,1,top)

    def engine(x,y):
        b.rect(x-9,y-2,10,5,navy)
        b.rect(x-7,y-1,7,2,olive)
        b.rect(x-2,y-1,2,3,gold)
        propeller(b,x,y,(phase+x)%4,5)

    engine(33,7)
    engine(42,11)
    # Stepped fuselage, glazed nose and alternating cabin windows.
    b.rect(11,13,53,7,navy)
    b.rect(21,12,41,10,navy)
    b.rect(50,10,10,4,navy)
    b.rect(53,9,5,2,navy)
    b.rect(62,14,6,6,navy)
    b.rect(67,15,3,4,navy)
    b.rect(11,14,52,4,olive)
    b.rect(22,13,37,1,top)
    b.rect(20,18,43,2,"454c3f")
    b.rect(26,20,23,1,"889069")
    b.rect(52,11,4,2,glass)
    b.rect(57,11,2,2,glass)
    b.rect(64,15,3,3,glass)
    b.rect(68,16,1,2,glass)
    for x in range(20,51,5):
        b.rect(x,15,3,2,navy)
        b.rect(x,15,2,1,glass)
    b.rect(15,13,2,7,white)
    b.rect(17,13,2,7,"ed5c33")
    b.line(36,16,23,26,navy,6)
    b.line(39,17,26,27,olive,3)
    b.line(41,17,28,27,top)
    engine(43,20)
    engine(35,26)
    if damaged:
        b.disk(26,13,4,"422f33")
        b.line(19,8 if phase else 11,26,13,"ef4c22",3)
        b.disk(26,13,2,"ffb432")
        b.rect(25,12,2,2,"fff8cd")
    if indicators:
        b.rect(27,0,18,4,navy)
        b.rect(28,1,7,2,"ff7036" if damaged else gold)
        b.rect(37,1,7,2,steel if damaged else gold)
    return b


def aircraft(kind, phase):
    b = Bitmap(42,20 if kind == "bi" else 16)
    if kind == "stealth":
        # Swept flying wing with a stepped trailing edge and faceted nose.
        for y, (left, right) in enumerate([
                (2, 5), (4, 10), (6, 15), (9, 19), (12, 24),
                (8, 30), (10, 33), (13, 37), (12, 41), (9, 37),
                (6, 32), (12, 26), (9, 21), (6, 16), (3, 11), (0, 5)]):
            b.rect(left, y, right-left+1, 1, "090e21")
            b.rect(left+2, y, right-left-2, 1, "303754" if y < 8 else "191d36")
        b.line(4,0,24,5,"879aba")
        b.line(4,15,25,10,"54618b")
        b.line(11,6,25,8,"535e84")
        b.line(20,8,38,8,"465479")
        b.rect(25,5,6,2,navy)
        b.rect(26,5,4,1,"65ffef")
        b.rect(29,6,3,1,"43a4bb")
        return b
    if kind == "jet":
        metal, edge, stripe = "535874","c9dae3","ff5544"
        b.line(1,2,5,10,navy,3)
        b.line(3,2,10,9,navy,2)
        b.line(14,1,23,9,navy,3)
        b.line(14,1,20,6,"7c93af")
        b.line(5,8,33,8,navy,4)
        b.rect(2,8,7,2,navy)
        b.rect(9,7,24,1,edge)
        b.rect(11,8,23,2,metal)
        b.rect(28,4,4,3,navy)
        b.rect(25,5,8,2,navy)
        b.rect(27,5,4,1,"8ceff0")
        b.line(33,8,40,10,navy)
        b.rect(34,9,4,2,navy)
        b.line(22,10,13,14,navy,2)
        b.line(22,9,14,13,metal,2)
        b.rect(2,3,4,2,stripe)
        start = (3,1,0,2)[phase]
        b.rect(start,9,7-start,1,"ff732a")
        b.rect(start+1,8,5-start,1,"ffae38")
        b.rect(start+1,10,5-start,1,"ff5438")
        b.rect(4,9,3,1,"ffed93")
        return b
    if kind == "raider":
        # Long framed canopy, yellow cowl, cranked wings and wheel spats.
        b.line(2,1,5,8,navy,3)
        b.line(5,1,10,7,navy,2)
        b.rect(4,2,3,4,gold)
        b.rect(2,4,6,1,navy)
        b.line(13,0,21,7,navy,3)
        b.line(14,1,21,7,"55826b",2)
        b.rect(16,4,14,4,navy)
        b.rect(19,3,9,2,navy)
        for x in (18,22,26):
            b.rect(x,5,3,2,"9ff7f5")
        b.rect(2,7,36,4,navy)
        b.rect(12,7,26,6,navy)
        b.rect(8,8,27,2,"48705c")
        b.rect(12,10,23,1,"c8d29b")
        b.rect(10,8,2,3,gold)
        b.rect(31,7,6,5,gold)
        b.rect(34,7,3,5,"ff6432")
        b.line(26,10,21,13,navy,2)
        b.rect(20,13,7,3,navy)
        b.rect(21,14,4,1,gold)
        b.line(23,9,16,12,navy,2)
        b.line(16,12,12,14,navy,2)
        b.line(22,9,13,13,"8da569")
        hub = 9
    elif kind == "mono":
        metal, edge, stripe = "414359","98a5b8","ef9b3b"
        b.rect(5,6,29,5,navy)
        b.rect(2,6,4,3,navy)
        b.line(3,1,5,6,navy,3)
        b.line(5,1,10,6,navy,2)
        b.rect(4,3,4,2,stripe)
        b.line(16,0,23,6,navy,3)
        b.rect(14,0,4,2,navy)
        b.rect(20,3,12,4,navy)
        b.rect(22,4,4,1,"83eaf5")
        b.rect(27,4,3,1,"83eaf5")
        b.rect(33,6,5,4,navy)
        b.rect(9,6,27,1,edge)
        b.rect(10,7,27,2,metal)
        b.rect(36,6,2,4,stripe)
        b.line(23,9,15,13,navy,3)
        b.line(23,9,15,13,metal,2)
        b.rect(14,14,5,2,navy)
        b.rect(38,7,3,2,navy)
        b.rect(13,7,3,2,stripe)
        hub = 8
    else:
        # Open cockpit, twin gold wings with bracing, fixed landing gear.
        red = "c73832"
        b.line(4,5,7,10,navy,3)
        b.line(6,5,11,10,navy,2)
        b.rect(5,6,3,2,red)
        b.rect(2,9,15,2,navy)
        b.rect(8,9,12,3,navy)
        b.rect(14,8,23,6,navy)
        b.rect(8,10,27,1,"ff7843")
        b.rect(15,11,20,2,red)
        b.rect(18,6,3,3,navy)
        b.rect(21,7,2,2,"95fafa")
        b.rect(33,8,3,6,"ffcb50")
        b.rect(36,9,3,4,navy)
        for x in (14,28):
            b.line(x,4,x+3,14,navy)
            b.line(x+4,4,x+1,14,navy)
        for y in (1,13):
            b.rect(10,y,23,3,navy)
            b.rect(11,y,21,1,"ffdc76")
            b.rect(13,y+1,17,1,"e88226")
        b.line(22,15,25,18,navy)
        b.line(29,15,26,18,navy)
        b.rect(24,17,4,3,navy)
        b.rect(25,18,2,1,blue)
        hub = 11
    b.rect(38,hub-1,3,2,navy)
    propeller(b,40,hub,phase,6)
    return b


def rotated(src, angle, size):
    b = Bitmap(size,size)
    centre = (size-1)/2
    u, v = math.cos(math.radians(angle)), math.sin(math.radians(angle))
    for y in range(size):
        for x in range(size):
            dx, dy = x-centre, y-centre
            sx = round(dx*u+dy*v+(src.w-1)/2)
            sy = round(dy*u-dx*v+(src.h-1)/2)
            if 0 <= sx < src.w and 0 <= sy < src.h:
                b.data[y][x] = src.data[sy][sx]
    return b


def diving(kind, angle):
    # Bank the original pixel art and scorch the fuselage around the fire.
    if kind == "heavy":
        b = rotated(heavy(False, True, False), angle, 80)
    else:
        b = rotated(aircraft(kind, False), angle, 48)
    for row in b.data:
        for x, colour in enumerate(row):
            if colour:
                row[x] = blend(colour, "27192c", .28)
    c = b.w//2-2
    b.disk(c,c,4,"392235")
    b.line(c-6,c-5,c,c,"ed4736",3)
    b.line(c-1,c-7,c,c,"ff6934",2)
    b.disk(c,c,2,"ffae33")
    b.rect(c,c-1,2,2,"fff6ac")
    return b


def gun(active, index):
    b = Bitmap(48,32)
    accent = gold if active else blue
    b.rect(8,11,32,8,navy)
    b.rect(10,12,28,5,steel)
    b.rect(12,10,24,6,shadow)
    b.disk(24,10,9,navy)
    b.disk(24,10,7,steel)
    b.rect(17,6,14,2,"91a4ab")
    b.rect(13,9,22,2,accent)
    b.disk(24,10,5,navy)
    b.disk(24,10,3,accent)
    b.rect(2,18,44,2,accent)
    b.rect(13,20,22,12,accent if active else shadow)
    b.text(19,22,"0"+str(index+1),navy if active else white)
    return b

def wreck(phase):
    b = Bitmap(48,46)
    b.rect(8,25,32,8,navy)
    b.rect(10,27,28,4,"493945")
    b.line(19,26,7,21,navy,4)
    b.line(19,26,7,21,steel)
    b.rect(15,23,17,6,navy)
    for x,y,r in [(21,19,4),(25,14,5),(29,9,4),(30,4,2)]:
        b.disk(x+phase,y,r,"383242" if y>10 else "524055")
    for x,h in [(18,6),(22,11),(26,8),(29,5)]:
        height = h+phase*(2 if x>22 else -2)
        b.line(x,25,x+phase,25-height,"e74724",3)
        b.line(x+1,26,x+1,27-height//2,gold,2)
    b.rect(2,32,44,2,"cc432e")
    b.rect(13,34,22,12,shadow)
    b.line(19,36,27,43,"ff6748",2)
    b.line(19,43,27,36,"ff6748",2)
    return b


def burst(stage, hit):
    b = Bitmap(52,52)
    radius = [7,12,17,21,22,24][stage]
    if hit:
        for i in range(10):
            a = i*math.pi/5
            x,y = (round(26+f(a)*radius*.56) for f in (math.cos,math.sin))
            b.disk(x,y,[5,8,10,8,6,4][stage],["fff7cf","ffa033","f7542c","904249","573b52","45364c"][stage])
    for i in range(42):
        a = i*math.pi/21
        u,v = math.cos(a),math.sin(a)
        if i%(1+stage//2)==0:
            b.rect(round(26+radius*u),round(26+radius*v),2,2,"ffdd75" if stage<4 else "cb6049")
        if i%3==0 and stage < 5:
            b.line(round(26+radius*u*.55),round(26+radius*v*.55),
                   round(26+(radius+2)*u),round(26+(radius+2)*v),"fff0ac")
    if stage<4:
        b.disk(26,26, [5,9,8,4][stage], "ff7d20")
        b.disk(26,26, [3,6,5,2][stage], "fff6cb")
    return b


def reticle():
    b=Bitmap(23,23)
    for i in range(0,360,5):
        a=i*math.pi/180
        x,y=(round(11+f(a)*7) for f in (math.cos,math.sin))
        b.rect(x-1,y-1,3,3,navy)
    for i in range(0,360,5):
        a=i*math.pi/180
        b.rect(round(11+math.cos(a)*7),round(11+math.sin(a)*7),1,1,teal)
    for j in (0,16):
        b.rect(10,j,3,7,navy)
        b.rect(j,10,7,3,navy)
        b.rect(11,j,1,7,white)
        b.rect(j,11,7,1,white)
    b.disk(11,11,1,navy)
    b.rect(11,11,1,1,white)
    return b


def tube_poses():
    # Combat uses the original aim and recoil indices in draw.inc.
    for frame, length in enumerate((20, 14, 16, 18)):
        for j in range(17):
            yield f"tube{frame}_{j}", frame, length, j-8, abs(j-8)-8
    # A one-pixel step at the muzzle keeps the slow title sweep smooth.
    for x in range(-16, 17):
        yield f"scan{x+16}", 0, 20, x, -math.sqrt(400-x*x)


def sprites():
    for kind in ("jet", "mono", "bi"):
        for phase in range(4):
            b = aircraft(kind, phase)
            yield f"{kind}{phase or ''}r", b, 21, b.h//2
            b.data = [row[::-1] for row in b.data]
            yield f"{kind}{phase or ''}l", b, 21, b.h//2
    b = aircraft("stealth", False)
    yield "stealthr", b, 21, 8
    b.data = [row[::-1] for row in b.data]
    yield "stealthl", b, 21, 8
    for name, damaged in (("heavy",False),("hurt",True)):
        for phase in range(4):
            b = heavy(phase,damaged)
            yield f"{name}{phase or ''}r",b,36,16
            b.data = [row[::-1] for row in b.data]
            yield f"{name}{phase or ''}l",b,36,16
    for i, angle in enumerate(range(-60,61,15)):
        for phase in range(4):
            b = rotated(aircraft("raider",phase),angle,48)
            yield f"run{i}_{phase}r",b,24,24
            b.data = [row[::-1] for row in b.data]
            yield f"run{i}_{phase}l",b,24,24
    types = ("jet","mono","bi","stealth","heavy","raider")
    for bank, angle in enumerate((12,33,52,73)):
        for i, kind in enumerate(types):
            b = diving(kind, angle)
            index = (bank*len(types)+i)*2
            yield f"dive{index}", b, b.w//2, b.h//2
            b.data = [row[::-1] for row in b.data]
            yield f"dive{index+1}", b, b.w//2, b.h//2
    for i in range(12):
        b = Bitmap(19,19)
        r = min(7, 3+i//2)
        b.disk(9,9,r,"343044")
        b.disk(8,7,r-1,"524756")
        b.disk(12,9,r-2,"453949")
        b.disk(8,6,r-2,"70616a")
        if i < 4:
            b.disk(9,9,3-i//2,("ff7731","f35132","af3f37","78373a")[i])
        if i >= 7:
            for y, row in enumerate(b.data):
                for x in range(b.w):
                    if (3*x+7*y+x*y)%11 < 2*(i-6):
                        row[x] = None
        yield f"smoke{i}", b, 9+(i%3-1), 9+i//2
    for i, radius in enumerate((6,10,13,16,18,20)):
        b = Bitmap(46,46)
        for ray in range(14):
            a = ray*math.pi/7
            x = round(23+radius*math.cos(a))
            y = round(23+radius*math.sin(a))
            b.rect(x,y,2 if i<4 else 1,1,"ffdc61" if ray%2 else "ff6830")
        if i < 3:
            b.disk(23,23,7-2*i,"ff6731")
            b.disk(23,23,5-2*i,"fff6cb")
        yield f"flash{i}", b, 23, 23
    for on in range(2):
        for i in range(len(gun_centres)):
            yield f"gun{on}{i}", gun(on,i),24,10
    for remaining in range(11):
        b = Bitmap(32, 4)
        b.rect(0, 0, 32, 4, navy)
        for segment in range(10):
            lit = "60e5be" if remaining == 0 else gold
            b.rect(1+3*segment, 1, 2, 2, lit if segment < 10-remaining else steel)
        yield f"meter{remaining}", b, 16, 2
    for name,frame,length,dx,dy in tube_poses():
        b=Bitmap(75,52)
        m = math.hypot(dx,dy)
        dx,dy = dx/m,dy/m
        def along(distance,side=0):
            return round(37+distance*dx-side*dy),round(37+distance*dy+side*dx)
        x,y = along(length)
        b.line(35,35,x-2,y-2,navy,5)
        b.line(36,36,x-1,y-1,steel,3)
        b.line(36,36,x-1,y-1,blue)
        b.rect(x-3,y-3,7,6,navy)
        b.rect(x-2,y-2,5,3,"738e9b")
        b.rect(x-2,y-2,5,1,white)
        if frame == 1:
            for reach,side in ((18,-4),(21,0),(17,6),(13,-8),(10,7)):
                b.line(*along(length+3),*along(length+reach,side),"ff6327",2)
            for offset,r,c in ((7,6,"ff842b"),(7,5,"ffd260"),(6,3,"fffbe6")):
                b.disk(*along(length+offset),r,c)
            b.line(*along(length+4),*along(length+15),"fffbe6",2)
        if frame == 2:
            for reach,side in ((9,-3),(13,1),(8,5)):
                b.rect(*along(length+reach,side),2,1,"ffae43")
            b.disk(*along(length+4),2,"ffe993")
        yield name, b,37,37
    for i in range(10):
        b=Bitmap(10,14)
        b.text(0,0,str(i),white,2)
        yield f"num{i}",b,0,0
    for i in range(10):
        b=Bitmap(5,7)
        b.text(0,0,str(i),white)
        yield f"digit{i}",b,0,0
    for hit in range(2):
        for j in range(6):
            yield f"boom{hit}{j}",burst(j,hit),26,26
    b=Bitmap(7,7)
    b.disk(3,3,3,"c44522")
    b.disk(3,3,2,gold)
    b.disk(3,3,1,"fffede")
    yield "round",b,3,3
    b=Bitmap(3,3)
    b.disk(1,1,1,"ffdd8e")
    yield "ember",b,1,1
    yield "sight",reticle(),11,11
    yield "ruin",wreck(0),24,24
    yield "ruin2",wreck(1),24,24
    b = Bitmap(34,9)
    b.rect(0,0,34,9,navy)
    b.line(2,6,6,2,gold,2)
    b.rect(5,1,1,3,gold)
    b.rect(6,3,3,1,gold)
    b.rect(7,1,2,2,navy)
    b.text(24,1,"S",gold)
    yield "fix",b,17,4
    wide = Bitmap(52,9)
    wide.rect(0,0,52,9,navy)
    for x,y,w,c in b.runs():
        wide.rect(x if x < 10 else x+18,y,w,1,c)
    yield "longfix",wide,35,4
    b = Bitmap(9,17)
    b.rect(1,0,2,5,navy)
    b.rect(6,0,2,5,navy)
    b.rect(2,3,5,3,navy)
    b.rect(3,5,3,4,navy)
    b.rect(1,7,7,7,navy)
    b.disk(4,13,3,navy)
    b.rect(2,8,2,5,"879eb2")
    b.rect(2,10,5,2,"ff6639")
    b.rect(3,14,3,1,gold)
    yield "bomb",b,4,9
    for i, angle in enumerate((15,30,45,57)):
        yield f"drift{i}r",rotated(b,-angle,21),10,11
        yield f"drift{i}l",rotated(b,angle,21),10,11
    for name, label in [("credit","TARGET HIT"), ("double","DOUBLE KILL"), ("damaged","BOMBER HIT")]:
        b = Bitmap(156,15)
        b.rect(0,0,156,15,navy)
        b.text(12,4,label,teal,bold=1)
        b.rect(90,7,5,1,gold)
        b.rect(92,5,1,5,gold)
        yield name,b,78,7
    for name, label, x, colour in [("left","AIRCRAFT LEFT",18,blue),
                                   ("down","AIRCRAFT DOWN",33,teal),
                                   ("danger","BOMBS FALLING",33,gold)]:
        b = Bitmap(156,15)
        b.rect(0,0,156,15,navy)
        b.text(x,4,label,colour,bold=1)
        yield name,b,78,7
    b = Bitmap(224,122)
    b.rect(0,0,224,122,navy)
    b.rect(2,2,220,118,steel)
    b.rect(3,3,218,116,shadow)
    b.rect(3,3,218,2,teal)
    b.text(24,13,"WAVE",teal,2)
    b.text(144,13,"CLEAR",teal,2)
    b.rect(14,35,196,1,steel)
    b.text(17,44,"GUNS SAFE",blue)
    b.text(116,44,"BONUS",gold)
    b.rect(158,47,5,1,gold)
    b.rect(160,45,1,5,gold)
    b.rect(14,60,196,1,steel)
    b.text(17,69,"NEXT WAVE",blue)
    b.text(116,69,"AIRCRAFT",blue)
    b.rect(14,86,196,25,navy)
    b.text(50,95,"INCOMING IN",gold,bold=1)
    b.text(153,95,"S",gold)
    yield "cleared",b,112,61
    for side in ("r", "l"):
        b = Bitmap(114,23)
        b.rect(0,0,114,23,navy)
        for x,y in ((20,11),(9,5),(9,17)):
            b.line(x-3,y-3,x+1,y,teal)
            b.line(x-3,y+3,x+1,y,teal)
            b.rect(x-3,y,7,1,teal)
        if side == "l":
            b.data = [row[:30][::-1]+row[30:] for row in b.data]
        b.text(31,8,"FORMATION IN",gold,bold=1)
        yield "alert"+side,b,0,0
    for side in ("r", "l"):
        b = Bitmap(114,23)
        b.rect(0,0,114,23,navy)
        b.rect(5,10,20,3,gold)
        b.rect(12,4,4,15,gold)
        b.rect(6,7,2,9,gold)
        if side == "l":
            b.data = [row[:30][::-1]+row[30:] for row in b.data]
        b.text(34,8,"BOMBER IN","ff8254",bold=1)
        yield "bomber"+side,b,0,0
    for side in ("r", "l"):
        b = Bitmap(114,23)
        b.rect(0,0,114,23,navy)
        b.line(5,4,18,16,gold,3)
        b.rect(11,16,10,3,gold)
        b.rect(18,9,3,10,gold)
        if side == "l":
            b.data = [row[:26][::-1]+row[26:] for row in b.data]
        b.text(29,8,"DIVE BOMBER","ff8254",bold=1)
        yield "dive"+side,b,0,0
    b = Bitmap(222,160)
    b.rect(0,0,222,160,navy)
    b.rect(2,2,218,156,steel)
    b.rect(3,3,216,154,shadow)
    b.rect(3,3,216,2,"ff6748")
    b.text(54,12,"GAME OVER",white,2,1)
    b.text(16,35,"SCORE",gold,2)
    b.rect(13,56,196,1,steel)
    b.text(17,62,"BEST STREAK",blue)
    b.text(143,62,"WAVE",blue)
    b.text(17,78,"HIGH SCORES",gold,bold=1)
    for row in range(5):
        y = 90+row*10
        b.rect(13,y-1,196,9,navy if row%2 == 0 else shadow)
        b.text(18,y,"0"+str(row+1),blue)
    b.text(48,145,"LEFT CLICK TO RESTART",gold)
    yield "over",b,111,80
    for name, text, colour in (
        ("saveerr","SAVE FAILED - RETRYING - ESC TO EXIT","ff6748"),
        ("recovered","HIGH SCORES RECOVERED FROM BACKUP",teal),
        ("invalid","DAMAGED SCORE FILE - ORIGINAL PRESERVED",gold),
        ("readerr","CANNOT READ HIGH SCORES",gold),
    ):
        b = Bitmap(400,21)
        b.rect(0,0,400,21,navy)
        b.text(200-3*len(text),7,text,colour)
        yield name,b,200,10
    b = Bitmap(19,13)
    b.rect(0,9,19,4,navy)
    b.rect(3,8,13,2,steel)
    b.disk(9,5,5,navy)
    b.disk(9,5,4,"7997af")
    b.disk(9,5,3,"c6f6ff")
    b.disk(9,5,2,"fffff0")
    yield "lamp",b,9,5
    yield from menu_art()


def menu_art():
    def centre(b,y,label,colour,size=1,bold=0):
        x = (b.w-len(label)*(6*size+bold)+size)//2
        b.text(x,y,label,colour,size,bold)

    # Use the entire width of the sky for the flying display behind the logo.
    b = Bitmap(400,125)
    b.rect(0,0,400,26,navy)
    b.rect(0,25,400,1,steel)
    b.text(168,9,"BEST",gold,bold=1)
    for y,label,size,top,base in ((38,"ANTI-AIRCRAFT",3,"ffffef","a6d5e0"),
                                  (68,"GUNNER",7,"ffed99","ff902e")):
        title = Bitmap(400,7*size)
        centre(title,0,label,top,size,1)
        for x,v,w,c in title.runs():
            b.rect(x-2,y+v-2,w+4,8,navy)
        for x,v,w,c in title.runs():
            b.rect(x,y+v+3,w,1,"76363c" if size == 7 else steel)
        for x,v,w,c in title.runs():
            colour = blend(top,base,v/(size*7-1))
            b.rect(x,y+v,w,1,white if v == 0 else colour)
    for x in (21,335):
        for j in range(3):
            w = 44-9*j
            u = x+(44-w if x < 100 else 0)
            b.rect(u-1,82+8*j,w+2,7,navy)
            b.rect(u,83+8*j,w,4,gold)
            b.rect(u,83+8*j,w,1,white)
    yield "logo",b,0,0

    b = Bitmap(400,23)
    b.rect(0,0,400,23,navy)
    b.rect(0,0,400,1,steel)
    for x,label,key in ((29,"CLICK TO SELECT",white),(154,"P  PAUSE",blue),
                        (233,"M  SOUND",blue),(318,"ESC  EXIT",gold)):
        b.text(x,8,label,key)
    yield "footer",b,0,0

    def panel(w,h):
        b = Bitmap(w,h)
        b.rect(0,0,w,h,navy)
        b.rect(2,2,w-4,h-4,steel)
        b.rect(3,3,w-6,h-6,shadow)
        b.rect(3,3,w-6,2,teal)
        return b

    levels = ("EASY","NORMAL","HARD")
    for i,label in enumerate(levels):
        b = Bitmap(42,7)
        centre(b,0,label,teal,bold=1)
        yield f"level{i}",b,0,0
    for size,prefix in ((1,"tag"),(2,"big")):
        for i,c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ-"):
            b = Bitmap(5*size,7*size)
            b.text(0,0,c,teal if size == 1 else white,size)
            yield f"{prefix}{i}",b,0,0

    b = panel(374,210)
    centre(b,13,"HIGH SCORES",gold,2,1)
    for i,label in enumerate(levels):
        left = 8+121*i
        b.rect(left,39,116,15,navy)
        b.text(left+58-len(label)*7//2,43,label,teal,bold=1)
        for j in range(5):
            y = 61+20*j
            b.rect(left,y-5,116,17,navy if j%2 == 0 else "1e3049")
            b.text(left+5,y,"0"+str(j+1),blue)
    yield "tables",b,0,0

    b = panel(340,202)
    centre(b,14,"NEW HIGH SCORE",gold,2,1)
    b.rect(142,43,43,1,steel)
    for i in range(3):
        b.rect(137+24*i,56,18,22,navy)
        b.rect(137+24*i,78,18,1,teal)
    centre(b,86,"TYPE OR CLICK YOUR INITIALS",blue)
    for i,c in enumerate("ABCDEFGHIJKLMNOPQRSTUVWXYZ"):
        x,y = 14+24*(i%13),96+24*(i//13)
        b.rect(x+1,y+1,22,22,steel)
        b.rect(x+2,y+2,20,20,navy)
        b.text(x+7,y+5,c,white,2)
    for x,label,colour in ((53,"DELETE",steel),(173,"SAVE SCORE",gold)):
        b.rect(x,159,114,22,navy)
        b.rect(x+1,160,112,19,colour)
        b.text(x+57-len(label)*7//2,166,label,white if x == 53 else navy,bold=1)
    centre(b,187,"SAVE WITH BLANKS TO LEAVE YOUR NAME OFF",blue)
    yield "sign",b,0,0

    b = panel(268,162)
    centre(b,18,"PAUSED",white,3,1)
    centre(b,50,"P TO RESUME",blue)
    yield "paused",b,0,0
    b = panel(330,232)
    centre(b,15,"HOW TO PLAY",gold,2,1)
    centre(b,38,"DEFEND YOUR FOUR GUNS",white,1,1)
    for i,(key,label) in enumerate((
            ("MOUSE","AIM AHEAD OF MOVING AIRCRAFT"),
            ("LEFT CLICK","FIRE A SHELL AT THE CROSSHAIR"),
            ("RIGHT CLICK","SWITCH GUNS WHILE RELOADING"),
            ("P / M","PAUSE OR RESUME / TOGGLE SOUND"),
            ("ESC","EXIT GAME"))):
        b.text(18,58+15*i,key,teal,bold=1)
        b.text(119,58+15*i,label,white)
    b.rect(18,132,294,1,steel)
    for i,line in enumerate(("SHOOT FALLING BOMBS BEFORE THEY LAND",
                             "HEAVY BOMBERS NEED TWO HITS",
                             "RELOAD 1 SEC / REPAIRS 20 THEN 25 THEN 30 SEC",
                             "LOSE ALL FOUR GUNS AND THE ROUND ENDS")):
        centre(b,143+13*i,line,blue)
    yield "guide",b,0,0

    # Pairs are normal and hover. Difficulty has a third selected state.
    for name,label,w,h in (("easy","EASY",74,22),("normal","NORMAL",74,22),
            ("hard","HARD",74,22),("start","START GAME",234,28),
            ("resume","RESUME",234,28),("help","INSTRUCTIONS",114,22),
            ("on","SOUND ON",114,22),("off","SOUND OFF",114,22),
            ("scores","HIGH SCORES",114,22),
            ("end","END ROUND - TITLE SCREEN",234,22),("back","BACK",114,22)):
        primary = name in ("start","resume")
        for i in range(3 if w == 74 else 2):
            b = Bitmap(w,h)
            b.rect(0,0,w,h,navy)
            border = (gold if primary else steel,white,teal)[i]
            fill = (gold if primary else shadow,"ffe7a3" if primary else steel,teal)[i]
            b.rect(1,1,w-2,h-3,border)
            b.rect(2,2,w-4,h-5,fill)
            centre(b,6 if primary else 7,label,navy if primary or i == 2 else white,
                   2 if primary else 1,1)
            yield f"btn{name}{i}",b,0,0
    for i in range(2):
        b = Bitmap(22,19)
        b.rect(0,0,22,19,navy)
        c = gold if i else teal
        b.rect(2,7,6,6,c)
        for j in range(5):
            b.rect(6+j,7-j,1,6+2*j,c)
        if i:
            b.line(13,7,18,12,c)
            b.line(13,12,18,7,c)
        else:
            for x,h in ((13,2),(16,4)):
                b.rect(x,9-h,1,2*h+1,c)
                b.rect(x-1,8-h,1,1,c)
                b.rect(x-1,10+h,1,1,c)
        yield f"speaker{i}",b,0,0
    b = Bitmap(66,20)
    b.rect(0,0,66,20,navy)
    centre(b,6,"TITLE",gold,bold=1)
    yield "totitle",b,0,0
    b = Bitmap(13,17)
    for y in range(13):
        b.rect(0,y,1+y,1,navy)
        if 1 < y < 11:
            b.rect(1,y,y-1,1,white)
    b.line(4,9,6,12,navy,3)
    b.line(5,10,7,13,gold)
    yield "cursor",b,0,0


def cloud(index):
    # Colour keys follow the same four lighting palettes as the hills.
    shadow = ("86b6d8","ac7183","5c497a","253655")
    body = ("c4e3ee","ea9784","916082","34476b")
    rim = ("f6ffff","ffdb9e","ea917b","617699")
    b = Bitmap(100,24)
    lobes = (
        ((14,4),(24,8),(34,10),(48,15),(62,9),(73,6),(81,4)),
        ((17,4),(32,5),(46,6),(57,10),(69,8),(80,3)),
        ((20,6),(30,9),(43,7),(56,4),(75,5)))[index]
    for colour,dx,dy in ((rim,0,0),(body,1,2),(shadow,-2,7)):
        for x,r in lobes:
            b.disk(x+dx,16+dy,r,colour)
    b.rect(8,15,75,2,body)
    b.rect(4,17,90,2,shadow)
    b.rect(0,19,100,5,None)
    b.rect(21+index*10,19,50-index*10,1,rim)
    b.rect(0,21,29+index*6,1,body)
    b.rect(73-index*12,22,23,1,body)
    return b


def effect(index):
    # Original 20 kHz gun report, air burst, hit and ground explosion.
    # Each voice peaks at 42 so the three-way mix fits in a signed byte.
    rng = random.Random(731+index)
    pitch,decay,filter_rate,crack = (
        (100,23,.16,.75), (178,34,.32,.65),
        (72,16,.11,.8), (49,12,.065,.36))[index]
    low = rumble = 0
    result = bytearray()
    for i in range(6000):
        t = i/20000
        noise = rng.uniform(-1,1)
        low += (noise-low)*filter_rate
        rumble += (low-rumble)*.035
        knock = math.sin(math.tau*pitch*(t+.018*(1-math.exp(-95*t))))
        body = .56*knock*math.exp(-28*t) + low*1.2 + 3*rumble
        attack = crack*noise*math.exp(-115*t)
        envelope = min(1,i/12,(5999-i)/600)
        value = math.tanh(1.5*(body*math.exp(-decay*t)+attack))
        result.append(round(42*value*envelope)&255)
    return result


def ima_table():
    """One 128-byte row per IMA step. Each nibble selects a delta and next row."""
    steps = (
        7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,
        60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,
        337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,
        1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,
        4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,
        15289,16818,18500,20350,22385,24623,27086,29794,32767)
    changes = (-1, -1, -1, -1, 2, 4, 6, 8)
    for index, step in enumerate(steps):
        for code in range(16):
            magnitude = code & 7
            # IMA WAV truncates each shifted term before addition.
            delta = step >> 3
            for bit in range(3):
                if magnitude & (1 << bit):
                    delta += step >> (2-bit)
            following = max(0, min(88, index + changes[magnitude]))
            yield struct.pack(">ihxx", -delta if code & 8 else delta, following*128)


def export(dest):
    # Sample a smooth descent and pull-up once, outside the frame loop.
    # Two directions and four propeller phases per pitch.
    with (dest/"profile").open("wb") as path:
        for dx in range(-240,241):
            angle = math.pi*dx/240
            height = round(248+128*math.cos(angle))
            slope = -128*math.pi/240*math.sin(angle)
            pitch = 4+round(math.degrees(math.atan(slope))/15)
            path.write(struct.pack(">HH",height,32*pitch))
    # A table of relative offsets is followed by horizontal spans.
    # The 68000 expands each span into two scan lines of native 16-bit colour.
    offsets, body, definitions = [], bytearray(), []
    definitions.append(f"nguns EQU {len(gun_centres)}")
    definitions.extend(f"gun{i}x EQU {x}" for i, x in enumerate(gun_centres))
    boxes = bytearray()
    def bounded_runs(bitmap, cx, cy):
        runs = list(bitmap.runs())
        xs = [(x-cx, x+w-cx) for x,y,w,c in runs] or [(0,0)]
        ys = [y-cy for x,y,w,c in runs] or [0]
        boxes.extend(struct.pack(">4h", 2*min(a for a,b in xs), 2*min(ys),
                                 2*max(b for a,b in xs)-1, 2*max(ys)+1))
        return runs

    for name,b,cx,cy in sprites():
        definitions.append(f"im_{name} EQU {len(offsets)*4}")
        offsets.append(len(body))
        for x,y,w,c in bounded_runs(b,cx,cy):
            body += struct.pack(">hhh",2*(x-cx),2*(y-cy),2*w) + rgb(c)
        body += b"\x7f\xff"
    palette = {}
    def colour_key(colours):
        return palette.setdefault(colours,2*len(palette))
    for i in range(3):
        definitions.append(f"im_cloud{i} EQU {len(offsets)*4}")
        offsets.append(len(body))
        for x,y,w,colours in bounded_runs(cloud(i),0,0):
            body += struct.pack(">hhhH",2*x,2*y,2*w,colour_key(colours))
        body += b"\x7f\xff"
    definitions.append(f"im_sky EQU {len(offsets)*4}")
    offsets.append(len(body))
    sky = Bitmap(400,300)
    sky.data = [list(zip(*rows)) for rows in zip(*(landscape(i).data for i in range(4)))]
    for x,y,w,colours in sky.runs():
        body += struct.pack(">HH",w-1,colour_key(colours))
    definitions.append(f"im_palette EQU {len(offsets)*4}")
    definitions.append(f"palbytes EQU {2*len(palette)}")
    offsets.append(len(body))
    for i in range(4):
        for step in range(25):
            for colours in palette:
                body += rgb(blend(colours[i],colours[(i+1)%4],step/25))
    definitions.append(f"im_sweep EQU {len(offsets)*4}")
    offsets.append(len(body))
    for i in range(256):
        body += struct.pack(">h",round(170+310*math.sin(i*math.pi/128)))
    definitions.append(f"im_gunsweep EQU {len(offsets)*4}")
    offsets.append(len(body))
    body += bytes(4*(16+round(16*math.sin(i*math.pi/128))) for i in range(256))
    for i,name in enumerate(("report","burst","hit","ground")):
        definitions.append(f"snd_{name} EQU {len(offsets)*4}")
        offsets.append(len(body))
        body += effect(i)
    body += bytes(400)  # silent block after the last voice
    definitions.append(f"im_ima EQU {len(offsets)*4}")
    offsets.append(len(body))
    body += b"".join(ima_table())
    definitions.append(f"im_boxes EQU {len(offsets)*4}")
    offsets.append(len(body))
    body += boxes
    header = b"".join(struct.pack(">I",offset+4*len(offsets)) for offset in offsets)
    (dest/"pixels").write_bytes(header+body)
    (dest/"assets_in").write_bytes(("\n".join(definitions)+"\n").encode("ascii"))


if __name__ == "__main__":
    export(Path(sys.argv[1]))
