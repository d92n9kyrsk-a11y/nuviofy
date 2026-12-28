#!/usr/bin/env python3
"""Gera src/ajustes_ux_guia_dados.inc a partir de design/guia-de-uso/guia.json.

Casa (2026-12-15): the usage guide was rewritten for Nuviofy. Everything an
entry needs now lives in the JSON (the old ALVO/TELA/EXEMPLO/VISUAL tables of
this script described Legacy's 104 entries and are gone):

    caps      id, t (title), ic (Lucide icon), sub (one sentence, shown in the
              list header and in the inspector of the chapter)
    entradas  id, cap, t, ic, novo, txt, onde, prova and optionally
              alvo    the Settings option "Abrir em Ajustes" focuses (AJ_*)
              tela    the screen the button opens (GT_*)
              exemplo the demo scene of "Ver exemplo" (GX_*)
              txt_android  a macro of ajustes.c with the text of the Android app
              visual  the inspector picture (GV_*); without it the inspector
                      shows the preview of the alvo, below the text

    python3 tools/guia_inc.py              writes the .inc
    python3 tools/guia_inc.py --conferir   only checks (tests/guia_percorsi.sh)

Casa (2026-12-27): both stop when a path that starts with "Ajustes" is not in the
settings any more (category, topic, row, as TELA and the row names say), or when
the option of "Abrir em Ajustes" is in none of its paths. The settings were
reordered twice and the paths had been fixed by hand in the .inc only, so the next
generation would have put the old ones back: --conferir also says when they differ.

i18n: every text goes through i18n() when drawn; the keys are the Portuguese
of the JSON. "onde" alternatives are separated by " | " and the pieces by
" › "; each piece is a key (mostly existing Settings names).
"""
import json, pathlib, re, sys

RAIZ = pathlib.Path(__file__).resolve().parent.parent
JSON = RAIZ / "design" / "guia-de-uso" / "guia.json"
SAIDA = RAIZ / "src" / "ajustes_ux_guia_dados.inc"
ICONES = RAIZ / "deploy" / "app" / "art" / "icones"

TELAS = {"GT_NADA", "GT_GUIA_TV", "GT_BIBLIOTECA", "GT_AGENDA", "GT_EXPLORAR", "GT_PERFIL"}
EXEMPLOS = {"GX_NADA", "GX_N180_FONTES", "GX_N180_ILHA", "GX_N170_ILHA", "GX_N170_SPOT"}
VISUAIS = {"GV_NADA", "GV_GUIA", "GV_LAYOUTS", "GV_FILEIRAS", "GV_FONTES", "GV_ILHA", "GV_ASS",
           "GV_VIDRO", "GV_N170_SPOT", "GV_N170_ILHA"}


def c(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def icone(nome):
    assert (ICONES / ("aj_" + nome + ".png")).exists(), "icone ausente: aj_%s.png" % nome
    return c("aj_" + nome)


def conferir(ent):
    fonte = (RAIZ / "src" / "ajustes.c").read_text(encoding="utf-8")
    tela = (RAIZ / "src" / "ajustes_ux_tela.inc").read_text(encoding="utf-8")
    texto = r'("(?:[^"\\]|\\.)*")'
    tab = fonte[fonte.index("static const Opcao OPCOES[AJ_N] = {"):]
    nomes = re.findall(r'\b(?:ESC|NUM|LER|ACAO)\(' + texto, tab[:tab.index("\n};")])
    novos = fonte[fonte.index("static const char *rotuloNovo(int op) {"):]
    nomes += re.findall(r'return ' + texto, novos[:novos.index("\n}\n")])
    # Casa (2026-12-28): the names that depend on the state ("Procurar atualização") are in rotuloOpcao.
    atual = fonte[fonte.index("static const char *rotuloOpcao(int op) {"):]
    nomes += re.findall(r'return ' + texto, atual[:atual.index("\n}\n")])
    nomes = {json.loads(x) for x in nomes}
    onde, sec, rot = {}, None, None
    temas = {}
    for m in re.finditer(r'\b(SEC|ROTS?A?|OPCA?)\((?:"([^"]*)"|(AJ_\w+))', tela):
        if m[1] == "SEC":
            sec, rot = m[2], None
            temas[sec] = set()
        elif m[1].startswith("ROT"):
            rot = m[2]
            temas[sec].add(rot)
        elif m[3] and sec:
            onde[m[3]] = (sec, rot)
    erros = []
    for e in ent:
        trilhas = [[p.strip() for p in t.split(" › ")] for t in e["onde"].split(" | ")]
        casas = set()
        for t in trilhas:
            if t[0] != "Ajustes":
                continue
            if len(t) < 3 or t[1] not in temas or t[2] not in temas[t[1]]:
                erros.append("%s: %s" % (e["id"], " › ".join(t)))
                continue
            casas.add((t[1], t[2]))
            if len(t) > 3 and t[3] not in nomes:
                erros.append("%s: nenhuma linha se chama %s" % (e["id"], t[3]))
        alvo = e.get("alvo")
        if alvo and casas and onde.get(alvo) not in casas:
            erros.append("%s: %s fica em %s" % (e["id"], alvo, onde.get(alvo)))
    return erros


def main():
    g = json.loads(JSON.read_text(encoding="utf-8"))
    caps = g["caps"]
    ids = [k["id"] for k in caps]
    ent = g["entradas"]
    # ajustes_ux_secoes.inc reads GUIA_CAPS[0..5]; the "Algum problema?" card opens
    # the chapter whose icon is aj_life-buoy (guiaIrCapitulo).
    assert len(caps) >= 6, len(caps)
    assert any(k["ic"] == "life-buoy" for k in caps), "falta o capitulo aj_life-buoy"
    assert len(set(e["id"] for e in ent)) == len(ent), "ids repetidos"
    out = ["// GERADO por tools/guia_inc.py a partir de design/guia-de-uso/guia.json.",
           "// NAO EDITE A MAO: mude o JSON e rode de novo.",
           "static const GuiaCap GUIA_CAPS[] = {"]
    for k in caps:
        out.append("  { %s, %s, %s }," % (c(k["t"]), icone(k["ic"]), c(k["sub"])))
    out.append("};")
    out.append("static const GuiaEnt GUIA_ENT[] = {")
    for e in ent:
        assert e["cap"] in ids, e["id"]
        alvo = e.get("alvo") or "-1"
        tela = e.get("tela") or "GT_NADA"
        ex = e.get("exemplo") or "GX_NADA"
        vis = e.get("visual") or "GV_NADA"
        assert alvo == "-1" or alvo.startswith("AJ_"), e["id"]
        assert tela in TELAS and ex in EXEMPLOS and vis in VISUAIS, e["id"]
        trilhas = [[p.strip() for p in t.split(" › ")] for t in e["onde"].split(" | ")]
        onde = " | ".join(" › ".join(t) for t in trilhas)
        txt = "    " + c(e["txt"]) + ","
        if e.get("txt_android"):
            assert re.fullmatch(r"[A-Z0-9_]+", e["txt_android"]), e["id"]
            txt = "#ifdef NV_ANDROID\n    %s,\n#else\n%s\n#endif" % (e["txt_android"], txt)
        out.append("  { %d, %s, %s, %d, %s,\n%s\n    %s, %s, %s, %s, %s }," % (
            ids.index(e["cap"]), c(e["t"]), icone(e["ic"]), 1 if e.get("novo") else 0,
            c(e["id"]), txt, c(onde), alvo, tela, ex, vis))
    out.append("};")
    out.append("#define GUIA_NCAPS %d" % len(caps))
    out.append("#define GUIA_NENT %d" % len(ent))
    out.append("")
    erros = conferir(ent)
    if "--conferir" in sys.argv[1:] and SAIDA.read_text(encoding="utf-8") != "\n".join(out):
        erros.append("%s nao e o que o JSON gera" % SAIDA.relative_to(RAIZ))
    if erros:
        sys.exit("guia: " + "\nguia: ".join(erros))
    if "--conferir" in sys.argv[1:]:
        print("guia: %d recursos, percursos certos" % len(ent))
        return
    SAIDA.write_text("\n".join(out), encoding="utf-8")
    print("%s: %d capitulos, %d recursos, %d novos" % (SAIDA.relative_to(RAIZ), len(caps), len(ent),
          sum(1 for e in ent if e.get("novo"))))


if __name__ == "__main__":
    main()
