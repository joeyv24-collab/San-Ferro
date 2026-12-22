"""Minimal binary FBX reader (no dependencies besides zlib/struct)."""
import struct, zlib
class Node:
    __slots__=('name','props','children')
    def __init__(s,n,p,c): s.name=n; s.props=p; s.children=c
    def find(s,name):
        for c in s.children:
            if c.name==name: return c
    def findall(s,name): return [c for c in s.children if c.name==name]
def _prop(d,o):
    t=chr(d[o]); o+=1
    if t=='Y': return struct.unpack_from('<h',d,o)[0],o+2
    if t=='C': return d[o]!=0,o+1
    if t=='I': return struct.unpack_from('<i',d,o)[0],o+4
    if t=='F': return struct.unpack_from('<f',d,o)[0],o+4
    if t=='D': return struct.unpack_from('<d',d,o)[0],o+8
    if t=='L': return struct.unpack_from('<q',d,o)[0],o+8
    if t in 'fdlib':
        n,enc,cl=struct.unpack_from('<III',d,o); o+=12
        raw=d[o:o+cl]; o+=cl
        if enc==1: raw=zlib.decompress(raw)
        fmt={'f':'f','d':'d','l':'q','i':'i','b':'b'}[t]
        return list(struct.unpack('<%d%s'%(n,fmt),raw)),o
    if t in 'SR':
        n=struct.unpack_from('<I',d,o)[0]; o+=4
        v=d[o:o+n]; o+=n
        return (v.decode('utf8','replace') if t=='S' else v),o
    raise ValueError('bad prop type %r at %d'%(t,o))
def _node(d,o,v):
    if v>=7500: end,np_,pl=struct.unpack_from('<QQQ',d,o); o+=24
    else: end,np_,pl=struct.unpack_from('<III',d,o); o+=12
    if end==0: return None,o
    nl=d[o]; o+=1; name=d[o:o+nl].decode(); o+=nl
    props=[]
    for _ in range(np_):
        p,o=_prop(d,o); props.append(p)
    ch=[]
    null=25 if v>=7500 else 13
    while o<end-null if end-o>null else False:
        c,o=_node(d,o,v)
        if c is None: break
        ch.append(c)
    return Node(name,props,ch),end
def read(path):
    d=open(path,'rb').read()
    assert d[:20]==b'Kaydara FBX Binary  ', 'not binary FBX'
    v=struct.unpack_from('<I',d,23)[0]; o=27
    root=[]
    while o<len(d):
        n,o2=_node(d,o,v)
        if n is None: break
        root.append(n); o=o2
    return Node('root',[],root),v
