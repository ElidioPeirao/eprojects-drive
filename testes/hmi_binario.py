"""Leitor/escritor conservador do formato local HMI v0x21, sem executar o Editor."""
import struct
from collections import OrderedDict

U32=struct.Struct('<I')
TABLE=[]
for i in range(256):
    value=i<<24
    for _ in range(8):
        value=((value<<1) ^ (0x04C11DB7 if value&0x80000000 else 0))&0xffffffff
    TABLE.append(value)

def crc(data,seed=0xffffffff,word=False):
    step=4 if word else 1
    for p in range(0,len(data),step):
        seed^=int.from_bytes(data[p:p+step],'little')
        for _ in range(4):
            seed=((seed<<8)&0xffffffff)^TABLE[seed>>24]
    return seed

def checksum(blob,kind):
    spans={'page':[(4,None),(4,8),(12,16),(20,21),(21,22)],
           'main':[(4,None),(16,20),(4,8),(10,11),(14,15)]}[kind]
    value=0xffffffff
    for a,b in spans:value=crc(blob[a:b],value)
    return value

def fix(blob,kind):return U32.pack(checksum(blob,kind))+blob[4:]

def read_hmi(data):
    count=U32.unpack_from(data)[0]; end=4+count*28
    assert data[:end+4]==data[0x80000:0x80000+end+4],'diretorios diferentes'
    assert crc(data[:end]+b'ADEC',word=True)==U32.unpack_from(data,end)[0],'CRC diretorio'
    items=OrderedDict()
    for i in range(count):
        row=data[4+i*28:32+i*28]
        if row[24]:continue
        name=row[:16].split(b'\0')[0].decode('ascii')
        pos,size=struct.unpack_from('<II',row,16)
        assert pos>=0x700000 and pos+size<=len(data),(name,pos,size)
        assert name not in items,name
        items[name]=data[pos:pos+size]
    return items

def get_string(blob,pos):
    length=U32.unpack_from(blob,pos)[0];pos+=4
    return blob[pos:pos+length],pos+length

def put_string(value):
    if isinstance(value,str):value=value.encode('latin1')
    return U32.pack(len(value))+value

def read_component(blob):
    heading,pos=get_string(blob,0);count=int(heading.split(b'-')[1]);attrs=OrderedDict()
    for _ in range(count):
        tag=U32.unpack_from(blob,pos)[0];size=tag&15
        name=blob[pos+4:pos+12].split(b'\0')[0].decode('ascii')
        attrs[name]=[tag,blob[pos+12:pos+20],blob[pos+20:pos+20+size]]
        pos+=20+size
    events=OrderedDict()
    while pos<len(blob):
        heading,pos=get_string(blob,pos)
        if not heading:break
        name,n=heading.decode('ascii').rsplit('-',1);lines=[]
        for _ in range(int(n)):
            line,pos=get_string(blob,pos);lines.append(line.decode('latin1'))
        events[name]=lines
    assert pos==len(blob),(pos,len(blob))
    return attrs,events

def write_component(attrs,events):
    blob=put_string(f'att-{len(attrs)}')
    for name,(tag,reserved,value) in attrs.items():
        assert len(value)==tag&15,(name,tag,len(value))
        blob+=U32.pack(tag)+name.encode().ljust(8,b'\0')+reserved+value
    for name,lines in events.items():
        blob+=put_string(f'{name}-{len(lines)}')
        for line in lines:blob+=put_string(line)
    return blob+U32.pack(0)

def read_page(blob):
    assert checksum(blob,'page')==U32.unpack_from(blob)[0],'CRC pagina'
    assert len(blob)==U32.unpack_from(blob,4)[0]
    count=U32.unpack_from(blob,12)[0];parts=[]
    for i in range(count):
        start,size,_=struct.unpack_from('<III',blob,56+12*i)
        component=blob[56+start:56+start+size]
        parts.append(read_component(component))
    return blob[:56],parts

def write_page(header,parts,name):
    header=bytearray(header);header[24:40]=name.encode('latin1').ljust(16,b'\0')
    struct.pack_into('<I',header,12,len(parts))
    chunks=[write_component(*p) for p in parts];offset=len(parts)*12;directory=b''
    for chunk in chunks:
        directory+=struct.pack('<III',offset,len(chunk),0);offset+=len(chunk)
    blob=header+directory+b''.join(chunks)
    struct.pack_into('<I',blob,4,len(blob))
    return fix(blob,'page')

def set_attr(attrs,key,value):
    tag,reserved,old=attrs[key]
    if isinstance(value,str):
        new=value.encode('latin1');assert len(new)<=15
        tag=0x10+len(new)
    else:new=value.to_bytes(len(old),'little')
    attrs[key]=[tag,reserved,new]

def make_hmi(template,items):
    data=bytearray(template[:0x700000]);directory=U32.pack(len(items))
    for name,blob in items.items():
        directory+=name.encode('latin1').ljust(16,b'\0')+struct.pack('<II',len(data),len(blob))+b'\0'*4
        data+=blob
    directory+=U32.pack(crc(directory+b'ADEC',word=True))
    for offset in [0,0x80000]:
        data[offset:offset+0x80000]=b'\0'*0x80000
        data[offset:offset+len(directory)]=directory
    return data

