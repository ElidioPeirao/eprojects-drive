"""Compact theme patches: reuse neutral geometry; keep semantic lamps unchanged."""
from PIL import Image, ImageFilter
import json

COLORS=[(255,121,0),(49,219,255),(0,255,0),(255,255,255)]

def recolor(im, source, target):
    # Reconstruct antialias coverage over the two neutral surfaces. No hue shift
    # on warnings, green connection status, or Racing shift lamps.
    out=im.copy(); px=out.load()
    for y in range(im.height):
        for x in range(im.width):
            r,g,b=px[x,y]
            if r>g*1.35 and g>b*1.35 and r>45 and b<90:
                alpha=min(1,max(0,(r-b)/max(1,source[0]-source[2])))
                base=b
                px[x,y]=tuple(round(base*(1-alpha)+v*alpha) for v in target)
    return out

def regions(im):
    mask=Image.new('L',im.size)
    mask.putdata([255 if r>g*1.35 and g>b*1.35 and r>45 and b<90 else 0 for r,g,b in im.getdata()])
    mask=mask.filter(ImageFilter.MaxFilter(5))
    pixels=mask.load();seen=set();boxes=[]
    for y in range(im.height):
        for x in range(im.width):
            if not pixels[x,y] or (x,y) in seen:continue
            queue=[(x,y)];seen.add((x,y));xmin=xmax=x;ymin=ymax=y
            while queue:
                xx,yy=queue.pop();xmin=min(xmin,xx);xmax=max(xmax,xx);ymin=min(ymin,yy);ymax=max(ymax,yy)
                for nx,ny in ((xx-1,yy),(xx+1,yy),(xx,yy-1),(xx,yy+1)):
                    if 0<=nx<im.width and 0<=ny<im.height and pixels[nx,ny] and (nx,ny) not in seen:
                        seen.add((nx,ny));queue.append((nx,ny))
            boxes.append((xmin,ymin,xmax+1,ymax+1))
    # Merge text fragments into short runs, while keeping patches small.
    changed=True
    while changed:
        changed=False
        for i,a in enumerate(boxes):
            for j in range(i+1,len(boxes)):
                b=boxes[j]
                if a[0]<=b[2]+3 and b[0]<=a[2]+3 and a[1]<=b[3]+2 and b[1]<=a[3]+2:
                    boxes[i]=(min(a[0],b[0]),min(a[1],b[1]),max(a[2],b[2]),max(a[3],b[3]));boxes.pop(j);changed=True;break
            if changed:break
    return boxes

def prepare_themes(b,v):
    base_count=len(b.ASSETS)
    original_pixels=sum(im.width*im.height for im in b.ASSETS)
    # Replace redundant bitmap labels with native runtime labels, keeping resource
    # numbers stable. This frees memory for all four themes.
    retired=set()
    for group in (v['label_pics'],v['unit_pics']):
        for rows in group.values():
            for row in rows:retired.update(row)
    for i in retired:b.ASSETS[i]=Image.new('RGB',(2,2),v['CARD'])
    mapping=[list(range(base_count)) for _ in COLORS]
    # Digits get genuine antialiased colored sprites, so runtime UART traffic is
    # identical for every theme and stable zero/decimal rendering is preserved.
    for g in v['glyphs']:
        for k in range(12):
            idx=g['first']+k;src=b.ASSETS[idx]; bg=v['CARD']; tinted=[]
            for color in COLORS:
                im=Image.new('RGB',src.size);data=[]
                for rgb in src.getdata():
                    a=max(0,min(1,(rgb[0]-bg[0])/(v['WHITE'][0]-bg[0])))
                    data.append(tuple(round(bg[j]+a*(color[j]-bg[j])) for j in range(3)))
                im.putdata(data);tinted.append(im)
            b.ASSETS[idx]=tinted[0]
            for theme in range(1,4):mapping[theme][idx]=len(b.ASSETS);b.ASSETS.append(tinted[theme])
    for idx in (v['checkbox_first']+1,v['toggle_first']+1):
        src=b.ASSETS[idx]
        for theme in range(1,4):mapping[theme][idx]=len(b.ASSETS);b.ASSETS.append(recolor(src,v['ORANGE'],COLORS[theme]))
    events={};patches={}
    for page in b.PAGES:
        src=b.ASSETS[b.BACKGROUND_MAP[page]]
        boxes=regions(src)
        # Racing shift lamps carry semantic colors and never follow the theme.
        if page=='racing':boxes=[box for box in boxes if not (box[1]<82 and box[3]>48)]
        per_theme=[];lines=[]
        for theme,color in enumerate(COLORS):
            entries=[]
            if theme:
                themed=recolor(src,v['ORANGE'],color)
                for box in boxes:
                    idx=len(b.ASSETS);b.ASSETS.append(themed.crop(box));entries.append([*box[:2],idx])
            per_theme.append(entries)
            lines+=['if(theme=='+str(theme)+')','{']
            lines += [f'pic {x},{y},{idx}' for x,y,idx in entries]
            for name,box,initial,font,foreground in b.FIELDS[page]:
                if foreground==v['ORANGE']:lines.append(name+'.pco='+str(b.c565(color)))
                if v['FIELDS_BG'].get((page,name))==v['ORANGE']:lines.append(name+'.bco='+str(b.c565(color)))
            lines.append('}')
        patches[page]=per_theme;events[page]=lines
    total=sum(im.width*im.height*2+24 for im in b.ASSETS)
    assert total<16*1024*1024-400000, f'Insufficient TFT space: {total}'
    header='#pragma once\nstatic const unsigned THEME_BASE_COUNT='+str(base_count)+';\n'
    header+='static const uint16_t THEME_PICS[4][THEME_BASE_COUNT]={\n'+',\n'.join('{'+','.join(map(str,row))+'}' for row in mapping)+'};\n'
    (b.TOP/'assets/theme_1_1_0.json').write_text(json.dumps({'colors':COLORS,'mapping':mapping,'patches':patches,'resources':len(b.ASSETS),'image_bytes':total,'original_image_bytes':original_pixels*2},indent=2),encoding='utf-8')
    print('1.1.0 resources:',len(b.ASSETS),'image bytes:',total,flush=True)
    return {'header':header,'events':events,'mapping':mapping,'patches':patches}
