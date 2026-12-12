"""Exporta os três modelos glTF 2.0 usando só Python 3 e um compilador C++17."""
from pathlib import Path
import argparse
import json
import math
import struct
import subprocess
import tempfile

BASE = Path(__file__).resolve().parent

# Números e nomes seguem o enum Tipo em mesh.h.
PBR = {
    0: ("Fosco", 0, .68),
    1: ("Metal acetinado", .8, .37),
    2: ("Pintura", .22, .26),
    3: ("Vidro fumê", .38, .1),
    5: ("Cromo", .98, .13),
    6: ("Borracha", 0, .82),
    13: ("Luz", 0, .24),
    14: ("Sinalização", 0, .28),
    15: ("Rotor", .34, .44),
}

def material(chave, extensoes):
    tipo, r, g, b, intensidade = chave
    nome, metal, aspereza = PBR[int(tipo)]
    rgb = [r,g,b]
    pbr = dict(baseColorFactor=rgb+[1], metallicFactor=metal, roughnessFactor=aspereza)
    mat = dict(name=nome, doubleSided=True, pbrMetallicRoughness=pbr)
    if tipo in (13,14):
        mat["emissiveFactor"] = [x*min(1,intensidade) for x in rgb]
        if intensidade > 1:
            ext = "KHR_materials_emissive_strength"
            mat["extensions"] = {ext:dict(emissiveStrength=intensidade)}
            extensoes.add(ext)
    if tipo == 2:
        ext = "KHR_materials_clearcoat"
        mat["extensions"] = {ext:dict(clearcoatFactor=.8,clearcoatRoughnessFactor=.18)}
        extensoes.add(ext)
    return mat

def sub(a,b):
    return tuple(i-j for i,j in zip(a,b))

def dot(a,b):
    return sum(i*j for i,j in zip(a,b))

def cross(a,b):
    x,y,z=a
    r,s,t=b
    return y*t-z*s,z*r-x*t,x*s-y*r

def un(v):
    d=math.sqrt(dot(v,v))
    return tuple(x/d for x in v)

def agrupar(dados):
    grupos={}
    original=0
    for f in struct.iter_unpack("=23f",dados):
        original+=1
        if not all(map(math.isfinite,f)):
            raise ValueError("Coordenada inválida")
        pontos=[f[i:i+3] for i in (5,11,17)]
        normais=[f[i:i+3] for i in (8,14,20)]
        a,b,c=pontos
        normal=cross(sub(b,a),sub(c,a))
        if dot(normal,normal)<1e-22:
            continue
        # A cena usa superfícies de duas faces. Ajusta a ordem em cada
        # triângulo para que a face da frente acompanhe as normais fornecidas.
        if sum(dot(normal,n) for n in normais)<0:
            pontos.reverse()
            normais.reverse()
            normal=tuple(-x for x in normal)
        lista=grupos.setdefault(f[:5],[])
        for p,n in zip(pontos,normais):
            if dot(n,n)<1e-18:
                n=normal
            lista.append(p+un(n))
    return grupos, original

def bloco(tag,dados,espaco=b"\x00"):
    dados = dados+espaco*((-len(dados))%4)
    return struct.pack("<I4s",len(dados),tag)+dados

def gravar(alvo,grupos,original):
    primitivas=[]
    materiais=[]
    vistas=[]
    acessos=[]
    extensoes=set()
    corpo=bytearray()
    total=0

    def registrar(dados,destino,acesso):
        acessos.append(dict(bufferView=len(vistas),**acesso))
        vistas.append(dict(buffer=0,byteOffset=len(corpo),byteLength=len(dados),target=destino))
        corpo.extend(dados)
        return len(acessos)-1

    for chave,lista in grupos.items():
        # Compartilha vértices apenas se a normal também coincidir.
        vertices={}
        indices=[]
        vistos=set()
        for i in range(0,len(lista),3):
            trio=[vertices.setdefault(v,len(vertices)) for v in lista[i:i+3]]
            key=tuple(sorted(trio))
            if key not in vistos:
                vistos.add(key)
                indices.extend(trio)
        total+=len(indices)//3
        material_atual=material(chave,extensoes)
        material_atual["name"]+=f" {len(materiais)+1:02d}"
        materiais.append(material_atual)
        limites=list(zip(*vertices))[:3]
        atr={}
        for canal,deslocamento in (("POSITION",0),("NORMAL",3)):
            desc=dict(type="VEC3",componentType=5126,count=len(vertices))
            if canal=="POSITION":
                desc.update(min=list(map(min,limites)),max=list(map(max,limites)))
            dados=b"".join(struct.pack("<3f",*v[deslocamento:deslocamento+3]) for v in vertices)
            atr[canal]=registrar(dados,34962,desc)
        ref=registrar(struct.pack(f"<{len(indices)}I",*indices),34963,
                      dict(type="SCALAR",componentType=5125,count=len(indices)))
        primitivas.append(dict(mode=4,indices=ref,material=len(materiais)-1,attributes=atr))

    nome=alvo.stem
    cena=dict(asset=dict(version="2.0",generator="Alta Maré / C++17"),
              scene=0,scenes=[dict(nodes=[0])],nodes=[dict(name=nome,mesh=0)],
              meshes=[dict(name=nome,primitives=primitivas)],
              extensionsUsed=sorted(extensoes), materials=materiais,
              buffers=[dict(byteLength=len(corpo))],bufferViews=vistas,accessors=acessos)
    cab=bloco(b"JSON",json.dumps(cena,ensure_ascii=False,allow_nan=False,separators=(",",":")).encode(),b" ")
    binario=bloco(b"BIN\x00",bytes(corpo))
    alvo.write_bytes(struct.pack("<4sII",b"glTF",2,12+len(cab)+len(binario))+cab+binario)
    print(f"{alvo.name} | C++ {original} | GLB {total} | {len(materiais)} materiais")

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fontes",type=Path,default=BASE.parent/"src",help="Pasta com os quatro cabeçalhos do filme")
    parser.add_argument("--tempo",type=float,default=0,help="Instante em segundos entre 0 e 30")
    parser.add_argument("--saida",type=Path,default=BASE.parent/"build"/"modelos")
    args=parser.parse_args()
    if not 0<=args.tempo<=30:
        parser.error("O tempo deve estar entre zero e trinta segundos.")
    args.saida.mkdir(exist_ok=True,parents=True)
    nomes={"esportivo":"Esportivo","viatura":"Viatura","helicoptero":"Helicoptero"}
    with tempfile.TemporaryDirectory() as temp:
        exe=Path(temp)/"exportar"
        subprocess.run(["g++","-std=c++17","-I",args.fontes,BASE/"exportar.cpp","-o",exe],check=True)
        for chave,nome in nomes.items():
            dados=subprocess.check_output([exe,chave,str(args.tempo)])
            gravar(args.saida/(nome+".glb"),*agrupar(dados))

if __name__=="__main__":
    main()
