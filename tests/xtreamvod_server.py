"""Fake Xtream panel for tests/xtreamvod.sh: player_api.php with a film list, a series list and their details.

Everything is invented. Never prints anything. /control/* is for the test only.
"""
import json
import sys
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

USER, PASS = "mario.fixture", "segreta#fixture 1"
lock = threading.Lock()
state = {"status": "Active", "lists": 0, "infos": 0, "mode": "ok", "slow": 0.0}

FILMS = [
    {"stream_id": 101, "name": "|IT| Dune (2021) [4K]", "container_extension": "mkv", "tmdb": "438631"},
    {"stream_id": "102", "name": "IT - Dune (1984)", "container_extension": "avi"},
    {"stream_id": 103, "name": "The Batman", "year": "2022", "container_extension": "mp4"},
    {"stream_id": 104, "name": "Alien (1979)", "container_extension": "mkv"},
    {"stream_id": 105, "name": "Aliens (1986)", "container_extension": "mkv"},
    # no year: the panel's details decide
    {"stream_id": 106, "name": "Heat", "container_extension": "mkv"},
    {"stream_id": 107, "name": "Crash", "container_extension": "mkv"},
    # one year off: details again
    {"stream_id": 108, "name": "EN| No Country for Old Men (2008)", "container_extension": "mkv"},
    {"stream_id": 109, "name": "Robin Hood Story (2009)", "container_extension": "mkv"},
    {"stream_id": 110, "name": "Dune (2021)", "container_extension": "mkv", "is_adult": "1", "tmdb": "438631"},
    # the TMDB id wins over an equal name and year
    {"stream_id": 111, "name": "Twins Apart (2001)", "container_extension": "mkv", "tmdb": 999},
    {"stream_id": 112, "name": "Мстители 4", "container_extension": "mkv"},
    {"stream_id": 113, "name": "Il favoloso mondo di \"Amélie\" - 2001 {x}]", "container_extension": "mkv", "tmdb": 194},
    {"stream_id": 114, "name": "Bad Ext (2003)", "container_extension": "../m/k"},
    {"stream_id": 0, "name": "No id (2003)"},
    {"stream_id": 115, "name": None},
]
SERIES = [
    {"series_id": 501, "name": "IT| The Diplomat (2023)", "tmdb": "208891", "releaseDate": "2023-04-20"},
    {"series_id": 502, "name": "The Office (US)", "releaseDate": "2005-03-24"},
    {"series_id": 503, "name": "The Office (UK)", "releaseDate": "2001-07-09"},
    {"series_id": 504, "name": "Lista Matrice", "releaseDate": "2010-01-01"},
]
FILM_INFO = {
    "106": {"info": {"tmdb_id": 949, "releasedate": "1995-12-15"}},
    "107": {"info": {"tmdb_id": 884, "releasedate": "1996-10-04"}},
    "108": {"info": {"tmdb_id": "6977"}},
    "109": {"info": {"tmdb_id": "12345"}},
}


def ep(i, season, num, **k):
    return dict({"id": str(i), "episode_num": num, "season": season, "title": "S%02dE%02d" % (season, int(num)),
                 "container_extension": "mkv", "info": {"plot": "]}\"{["}}, **k)


SERIES_INFO = {
    "501": {"seasons": [], "info": {"name": "x", "tmdb": "208891"},
            "episodes": {"1": [ep(9101, 1, 1), ep(9102, 1, 2)], "2": [ep(9201, 2, 1), ep(9203, 2, "3")]}},
    "502": {"info": {"releaseDate": "2005-03-24"}, "episodes": {"1": [ep(9301, 1, 1)]}},
    "503": {"info": {"releaseDate": "2001-07-09"}, "episodes": {"1": [ep(9401, 1, 1)]}},
    "504": {"info": {}, "episodes": [[ep(9501, 1, 1)], [ep(9502, 2, 1)]]},
}


class H(BaseHTTPRequestHandler):
    def log_message(self, *a):
        pass

    def send(self, body, code=200):
        data = body if isinstance(body, bytes) else json.dumps(body, ensure_ascii=False).encode()
        self.send_response(code)
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        if u.path.startswith("/control/"):
            with lock:
                if u.path == "/control/set":
                    for k, v in q.items():
                        state[k] = float(v) if k == "slow" else v
                return self.send({k: state[k] for k in ("lists", "infos")})
        if u.path != "/player_api.php":
            return self.send(b"no", 404)
        if q.get("username") != USER or q.get("password") != PASS:
            return self.send({"user_info": {"auth": 0}})
        a = q.get("action", "")
        if state["slow"] and a:
            time.sleep(state["slow"])
        if not a:
            return self.send({"user_info": {"auth": 1, "status": state["status"], "exp_date": None,
                                            "max_connections": "1", "active_cons": "0"}, "server_info": {}})
        if a in ("get_vod_streams", "get_series"):
            with lock:
                state["lists"] += 1
            if state["mode"] == "html":
                return self.send(b"<html>busy</html>")
            if state["mode"] == "message":
                return self.send({"message": "Too many requests"})
            if state["mode"] == "empty":
                return self.send([])
            if state["mode"] == "cut":   # closes half way
                body = json.dumps(FILMS).encode()[:300]
                self.send_response(200)
                self.end_headers()
                return self.wfile.write(body)
            big = [{"stream_id": 100000 + i, "series_id": 100000 + i, "name": "Filler number %d (%d)" % (i, 1950 + i % 70),
                    "stream_icon": "http://x/%d.png" % i, "plot": "y" * 100} for i in range(30000)]
            head = FILMS if a == "get_vod_streams" else SERIES
            return self.send(big[:15000] + head + big[15000:])
        with lock:
            state["infos"] += 1
        if a == "get_vod_info":
            return self.send(FILM_INFO.get(q.get("vod_id"), {"info": []}))
        if a == "get_series_info":
            return self.send(SERIES_INFO.get(q.get("series_id"), []))
        self.send([], 404)


class Panel(ThreadingHTTPServer):
    def handle_error(self, *a):   # the client hangs up on purpose in some cases
        pass


s = Panel(("127.0.0.1", 0), H)
s.daemon_threads = True
with open(sys.argv[1], "w") as f:
    f.write("%d\n" % s.server_address[1])
s.serve_forever()
