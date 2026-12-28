#!/usr/bin/env python3
"""Titles that go through the translations (2026-12-27, B67).

Every drawing function of src/text.c looks its string up in the tables, so the title of a film, a series or an episode, the
name of a person, of a channel or of a collection changes when it is equal to a text of the app: the series "Dom" is drawn
as "Sun" in English, "Extras" as "Extra" in Italian. Those strings go through the txt_*_crua functions, which draw the text as
it is. This lists the calls that still translate one of them, with file and line.

  python3 tools/titoli-crudi.py           the list; exits 1 while there is something in it
"""
import collections, pathlib, re, sys
SRC = pathlib.Path(__file__).resolve().parent.parent / "src"
CALL = re.compile(r"\b(txt_(?:linha|bloco|largura|tracking|glifos)\w*|sinopse_bloco\w*|afTexto|nesteLinha|linhaEm|txtIlha|"
                  r"txtI|cabecalho|corta|tx|texto|ajTxtC?)\s*\(")
# Content in the argument itself.
CAMPO = re.compile(r"(?:->|\.)(titulo|nomeEpisodio|agoraTit|proxTit|pessoa|pessoaNome|artista|quem|curto)\b(?!\s*\()|"
                   r"(?:\b(?:a|am|p|c|b|o|e|ep|rc|F|eq|d|perf\.a|elenco\[i\]|gi\[g\]|pess\[q\]|l|px|faItem\[i\])(?:->|\.))nome\b|"
                   r"\bextras_(?:relacionado|colecao)_titulo\(|\bextras_(?:colecao|estudio)_nome\(|\bextras_comentario\w*_usuario\(|"
                   r"\bpessoa_(?:nome|credito_titulo)\(|\bfolder->(?:title|group)\b|\bbuscasrec_termo\(|\btituloDe\(")
# Content that reaches the call through a local name.
LOCALI = {
  "agendaviso.c": "titulo", "amigosfil.c": "nome", "amigostitulo_ui.c": "titulo", "biblioteca.c": "tit", "canaisfil.c": "linha",
  "aovivoui.c": "sub", "central.c": "tit", "ctxmenu.c": "nome", "detail.c": "nome epNome", "epcoment.c": "user",
  "guia.c": "tt nomeL nome", "logotitulo.c": "nome", "perfil.c": "nm", "pessoas.c": "nome", "posplay.c": "nome",
  "player.c": "nome sep+1 nome+4", "reacao.c": "title", "salvospainel.c": "nome tit tituloAnt popTitulo", "trailer.c": "titulo?titulo:\"\"",
  "vertudo.c": "titulo", "home.c": "nome", "home_continua.inc": "nome", "busca.c": "consulta visOut",
}
# Not content: the entries of the Settings, the cards of the news and of the guides, the names of the app's own lists.
FUORI = re.compile(r"^(ajustes(?!_ux_ilha|_ux_secoes|_ux_visual)|novidades|dicascontrole|guiafontes|avisos|diagnostico|registro|recintro|pipintro|livetvdiag|"
                   r"estatvivoui|badges|celular|celbotao|atualizacao|faixas|legendasui|fontesnova|text\.c|idioma\.c)")
NO = re.compile(r'TELA\[|TEMAS|GUIA_|^i18n\(|SERVICO\[|\bL\[i\]\.nome')
# Texts of the app under a name that elsewhere is content: the notices of the island and the pages of the people.
APP = {("ilha.c", "v->titulo"), ("ilha.c", "c->titulo"), ("pessoas.c", "tituloDe()"),
       # a catalog or a tab of a collection, a category of the guide
       ("vertudo.c", "titulo"), ("vertudo.c", 'l->nome[0] ? l->nome : "\u2014"'), ("guia.c", "F->gi[g].nome")}
def args(t, i):
    d, s, o, q = 0, i, [], None
    while i < len(t):
        c = t[i]
        if q:
            if c == "\\": i += 1
            elif c == q: q = None
        elif c in "\"'": q = c
        elif c in "([{": d += 1
        elif c in ")]}":
            if d == 0: return o + [t[s:i].strip()]
            d -= 1
        elif c == "," and d == 0: o.append(t[s:i].strip()); s = i + 1
        i += 1
    return o
trovati = collections.OrderedDict()
for f in sorted([*SRC.glob("*.c"), *SRC.glob("*.inc")]):
    if FUORI.match(f.name): continue
    t = f.read_text(errors="replace")
    loc = LOCALI.get(f.name, "").split()
    for m in CALL.finditer(t):
        if "_crua" in m[1]: continue
        riga = t[t.rfind("\n", 0, m.start()) + 1:m.start()]
        if "//" in riga or riga.startswith("static ") or re.match(r"(float|int|TxtLinha|void) ", riga): continue
        for a in args(t, m.end())[:3]:
            a = re.sub(r"\s+", " ", a)
            if (f.name, a) in APP: continue
            if a.startswith("const char") or NO.search(a) or '"' in a and "?" not in a: continue
            if CAMPO.search(a) or a.replace(" ", "") in loc:
                trovati.setdefault(f.name, collections.OrderedDict()).setdefault(a, []).append((t.count("\n", 0, m.start()) + 1, m[1]))
                break
n = 0
for f, v in trovati.items():
    print(f)
    for a, l in v.items():
        n += len(l)
        print("  %s  <- %s [%s]" % (a[:80], ", ".join(str(x[0]) for x in l), ", ".join(dict.fromkeys(x[1] for x in l))))
print("titoli-crudi: %d calls in %d files" % (n, len(trovati)))
sys.exit(1 if n else 0)
