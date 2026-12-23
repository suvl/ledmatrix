#!/usr/bin/env python3
"""Checks the portal's translations (portal/i18n/pt.json and fr.json, keyed by the English text). Python 3, standard library only:
    python3 -I tools/test_portal_i18n.py
The English text has three homes, and each is read here on its own:
  1. the HTML of portal/portal.template.html (whole sentences, with the elements inside them as <0>words</0> or <0/>, and the title,
     placeholder and aria-label attributes), worked out the same way as collectTexts() in the page does,
  2. the _t('...') and _n(n, '...', '...') calls of its script,
  3. the firmware: every sentence the display can send, scanned from the sources, so that a sentence added there without a translation
     fails here.
Every one of them needs an entry in both files, every entry must be used, and a translation keeps the placeholders and elements of its
English text. The class Omissions at the end breaks a copy of the inputs in each way and checks that it is noticed."""
import html.parser
import json
import os
import re
import sys
import unittest

sys.dont_write_bytecode = True
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
TEMPLATE = "portal/portal.template.html"
FIRMWARE = ["problems.h", "otalogic.h", "updatesig.h", "devicename.h", "ota.cpp", "settings.cpp", "live.cpp", "net.cpp"]
# The size of the text buffers a sentence passes through (ProblemEntry::why and Flow::error, then `note` in ota.cpp and Health::why_)
LONG_CAP, SHORT_CAP = 159, 95
# Entries that are rightly the same as the English in one or both languages.
SAME = {"Latitude", "Longitude", "Radius (km)", "{n} %", "Version {v}", "Version {v} ({size} KB)", "Installation", "Firmware", "logo", "B · pages"}


def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()


def plain(s):  # the page looks a text up with the plain apostrophe
    return s.replace("\u2019", "'")


# ---- 1. the HTML ------------------------------------------------------------------------------------------------------------------
class Node:
    def __init__(self, tag, attrs):
        self.tag, self.attrs, self.kids = tag, dict(attrs), []

    def text(self):
        return "".join(k if isinstance(k, str) else k.text() for k in self.kids)


class Tree(html.parser.HTMLParser):
    VOID = {"input", "br", "hr", "img", "meta", "link"}

    def __init__(self, page):
        super().__init__(convert_charrefs=True)
        self.stack = [Node("#root", [])]
        self.root = self.stack[0]
        self.feed(page)
        self.close()

    def handle_starttag(self, tag, attrs):
        n = Node(tag, attrs)
        self.stack[-1].kids.append(n)
        if tag not in self.VOID:
            self.stack.append(n)

    def handle_endtag(self, tag):
        assert self.stack[-1].tag == tag, "the template's HTML does not nest: </%s> closes <%s>" % (tag, self.stack[-1].tag)
        self.stack.pop()

    def handle_data(self, data):
        self.stack[-1].kids.append(data)


def html_texts(template):
    """The keys of the page's own text, as collectTexts() in the page builds them."""
    page = template.replace("__EDITION_OPTIONS__", "")
    found = []

    def walk(n, inside):
        if n.tag == "script" or n.attrs.get("translate") == "no":
            return
        found.extend(n.attrs[a] for a in ("title", "placeholder", "aria-label") if a in n.attrs)
        sentence = not inside and any(isinstance(k, str) and re.search("[a-zA-Z]", k) for k in n.kids)
        if sentence:
            kids, out, i = list(n.kids), "", 0
            while not isinstance(kids[0], str) and kids[0].tag == "input":
                kids.pop(0)
            for k in kids:
                if isinstance(k, str):
                    out += k
                else:
                    out += "<%d/>" % i if k.attrs.get("id") or k.tag == "code" else "<%d>%s</%d>" % (i, k.text(), i)
                    i += 1
            found.append(re.sub(r"[ \t\r\n]+", " ", out).strip())
        for k in n.kids:
            if not isinstance(k, str):
                walk(k, inside or sentence)

    body = [k for k in Tree(page).root.kids if not isinstance(k, str) and k.tag == "html"][0]
    walk([k for k in body.kids if not isinstance(k, str) and k.tag == "body"][0], False)
    return found


# ---- 2. the script ----------------------------------------------------------------------------------------------------------------
JS_TOKEN = re.compile(r"""//[^\n]*|/\*.*?\*/|'(?:\\.|[^'\\\n])*'|"(?:\\.|[^"\\\n])*\"""", re.S)
LIT = r"'((?:\\.|[^'\\\n])*)'"


def js_text(lit):
    return re.sub(r"\\(u([0-9a-fA-F]{4})|.)", lambda m: chr(int(m.group(2), 16)) if m.group(2) else m.group(1), lit)


def script_of(template):
    js = template[template.rindex("<script>") + 8:template.rindex("</script>")]
    return JS_TOKEN.sub(lambda m: " " if m.group(0)[:2] in ("//", "/*") else m.group(0), js)


def script_texts(template):
    """(the texts of the _t and _n calls, the DEV_PATTERNS, what is wrong with the calls)"""
    js, bad, found = script_of(template), [], []
    calls = list(re.finditer(r"\b_t\(\s*(?:%s\s*[,)])?" % LIT, js))
    for m in calls:
        if m.group(1) is None:
            bad.append("_t() without a plain '...' text: " + js[m.start():m.start() + 60])
        else:
            found.append(js_text(m.group(1)))
    for m in re.finditer(r"\b_n\(", js):
        two = re.match(r"_n\([^']*?,\s*%s,\s*%s\s*[,)]" % (LIT, LIT), js[m.start():])
        if two:
            found.extend(js_text(t) for t in two.groups())
        else:
            bad.append("_n() without two plain '...' texts: " + js[m.start():m.start() + 60])
    pats = re.search(r"DEV_PATTERNS = \[(.*?)\n  \]", js, re.S).group(1)
    patterns = [js_text(t) for t in re.findall(LIT, pats)]
    # what is left must hold no sentence: a text shown without going through _t ('#...' is a selector)
    rest = re.sub(r"\b_t\(\s*" + LIT, "", js.replace(pats, ""))
    rest = re.sub(r"\b_n\([^']*?,\s*%s,\s*%s" % (LIT, LIT), "", rest)
    for t in re.findall(LIT, rest):
        if not t.startswith("#") and re.search(r"[A-Z][a-z]+ [a-z]+|[a-z]{2,} [a-z]{2,} [a-z]{2,}", js_text(t)):
            bad.append("a text outside _t(): " + t)
    return found, patterns, bad


# ---- 3. the firmware --------------------------------------------------------------------------------------------------------------
C_TOKEN = re.compile(r"""//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""", re.S)
CSTR = r'"((?:\\.|[^"\\\n])*)"'


def c_source(text):
    """The source without comments, and with "a" "b" joined into "ab"."""
    text = C_TOKEN.sub(lambda m: " " if m.group(0)[:2] in ("//", "/*") else m.group(0), text)
    return re.sub(r'(?<!\\)"\s*\n?\s*"(?=[^,;)\s])', "", text)


def c_text(lit):
    return re.sub(r"\\(.)", r"\1", lit)


def body_of(src, start):
    """The text from `start` to the closing brace of the function there."""
    at = src.index(start)
    return src[at:src.index("\n}", at)]


def variants(fmt):
    """A printf format as the sentences it makes, each with {} for a value: "second%s" is a plural, so it makes two."""
    if re.search(r"[a-z]%s", fmt):
        return variants(re.sub(r"(?<=[a-z])%s", "", fmt)) + variants(re.sub(r"(?<=[a-z])%s", "s", fmt))
    return [re.sub(r"%[a-z]", "{}", fmt)]


def firmware_texts(src):
    """{where: [sentences]} of everything the display can send to the page, a value written as {}."""
    s = {k: c_source(v) for k, v in src.items()}
    out = {}
    returns = lambda body: [c_text(t) for t in re.findall(r"\breturn " + CSTR, body) if t and t != "?"]
    pr, ot = s["problems.h"], s["otalogic.h"]
    words = body_of(pr, "inline void problemWords(")
    out["problem kinds"] = returns(body_of(pr, "problemKindName("))
    out["problem sentences"] = [c_text(t) for t in re.findall(r"\bs = " + CSTR, words)] + \
        [v for t in re.findall(r"snprintf\(why, whyCap, " + CSTR, words) if t != "%s" for v in variants(c_text(t))] + \
        [c_text(t) for t in re.findall(r"\? raw : " + CSTR, words)]
    out["refusals"] = returns(body_of(ot, "refusalText(")) + returns(body_of(ot, "refusalFallback("))
    out["code sentences"] = [c_text(t) for t in re.findall(r"\bSENTENCE_\w+\[\] = " + CSTR, ot)] + \
        [v for t in re.findall(r"snprintf\(out, cap, " + CSTR, body_of(ot, "throttleSentence(")) for v in variants(c_text(t))]
    health = ot[ot.index("class Health {"):ot.index("inline bool isProbation(")]
    out["rollback reasons"] = [c_text(t) for t in re.findall(CSTR, health) if " " in t] + [c_text(t) for t in re.findall(r"\bWHY_\w+\[\] = " + CSTR, ot)] + \
        [c_text(t) for t in re.findall(r"\bwhy = " + CSTR, s["ota.cpp"])]
    out["update answers"] = [c_text(t) for t in re.findall(r"\b(?:reply|uploadRefuse)\([45]\d\d, " + CSTR, s["ota.cpp"]) if t]
    out["display name errors"] = returns(body_of(s["devicename.h"], "message(Error e)"))
    out["settings errors"] = [c_text(t) for t in re.findall(r"\berror = " + CSTR, s["settings.cpp"])]
    station = s["net.cpp"]
    out["request refusals"] = [re.sub(r'^\{"error":"(.*)"\}$', r"\1", c_text(t)) for t in re.findall(r'server\.send\(4\d\d, "(?:text/plain|application/json)", ' + CSTR + r"\)", station)]
    live = s["live.cpp"]
    out["live problems"] = [c_text(t) for t in re.findall(r"\bnoteProblem\(ProblemKind::\w+, " + CSTR, live)]
    tests = body_of(live, "String liveSelfTestJson(")
    out["self-test"] = [c_text(t) for t in re.findall(r"\{" + CSTR + r", [^,{}]+, \"/", tests)] + [c_text(t) for t in re.findall(r'o\["result"\] = ' + CSTR, tests)]
    # and whatever else reads like a sentence in these files, however it is sent: a new way of sending one must not go unseen
    seen = {t for group in out.values() for t in group}
    stray = []
    for name in src:
        if name == "net.cpp":  # it also writes the setup page, which has its own translations
            continue
        code = re.sub(r"(?m)^\s*#(?:error|warning)[^\n]*", "", s[name])
        code = re.sub(r"\bstatic_assert\((?:%s|[^;\"])*;" % CSTR.replace("(", "(?:", 1), "", code)
        code = re.sub(r"\bSerial\.\w+\((?:%s|[^;\"])*;" % CSTR.replace("(", "(?:", 1), "", code)
        for t in re.findall(CSTR, code):
            if re.match(r"[A-Z][a-z]* .*[a-z].*[.!?]$", c_text(t)):
                stray += [v for v in variants(c_text(t)) if v not in seen]
    out["other sentences"] = stray
    return out


# ---- the checks: each returns a list of what is wrong ------------------------------------------------------------------------------
TAG = re.compile(r"</?\d+/?>")


def check(pt, fr, template, src):
    bad = []
    if list(pt) != list(fr):
        bad += ["only in one of pt.json and fr.json: " + k for k in sorted(set(pt) ^ set(fr))] or ["pt.json and fr.json are not in the same order"]
    calls, patterns, wrong = script_texts(template)
    bad += wrong
    page = [plain(t) for t in html_texts(template) + calls]
    device, by_shape = [], {re.sub(r"\{\w+\}", "{}", p): p for p in patterns}
    for where, texts in firmware_texts(src).items():
        for t in texts:
            if "{}" in t:
                if t not in by_shape:
                    bad.append("%s: not in the page's DEV_PATTERNS: %s" % (where, t))
                    continue
                t = by_shape[t]
            elif len(t) > LONG_CAP and any(o != t and o[:LONG_CAP] == t[:LONG_CAP] for o in pt):
                bad.append("%s: the same as another sentence once the display has cut it: %s" % (where, t))
            device.append(t)
            for name, table in (("pt", pt), ("fr", fr)):
                if t not in table:
                    bad.append("%s: not in %s.json: %s" % (where, name, t))
    bad += ["DEV_PATTERNS holds a sentence the firmware does not send: " + p for p in patterns if p not in device]
    for name, table in (("pt", pt), ("fr", fr)):
        bad += ["page: not in %s.json: %s" % (name, t) for t in dict.fromkeys(page) if t not in table]
        for k, v in table.items():
            if not isinstance(v, str) or not v.strip() or v != v.strip():
                bad.append("%s.json: empty, or with a space at an end: %s" % (name, k))
                continue
            if k != plain(k):
                bad.append("%s.json: the key must have the plain apostrophe: %s" % (name, k))
            if sorted(re.findall(r"\{\w+\}", k)) != sorted(re.findall(r"\{\w+\}", v)):
                bad.append("%s.json: the placeholders differ: %s" % (name, k))
            # the elements (their links, ids and code) are the page's own nodes: a translation can only name them, each one once
            if sorted(TAG.findall(k)) != sorted(TAG.findall(v)) or re.search("[<>]", TAG.sub("", v)):
                bad.append("%s.json: the elements differ: %s" % (name, k))
            if v == k and k not in SAME and re.search("[a-z]{3}", TAG.sub("", re.sub(r"\{\w+\}", "", k))):
                bad.append("%s.json: not translated: %s" % (name, k))
    used = set(page) | set(device)
    bad += ["no longer used: " + k for k in dict.fromkeys(list(pt) + list(fr)) if k not in used]
    return bad


def check_portuguese(pt):  # European Portuguese, and no "você"
    brazilian = re.compile(r"\b(tela|senha|arquivo|você|vocês|salvar|salvo|salva|usuário|registro|baixar|celular|conexão|\w*ctions?|est(?:á|ão) \w+ndo)\b", re.I)
    return ["pt.json: %s: %s" % (m.group(0), v) for v in pt.values() for m in [brazilian.search(v)] if m]


def check_french(fr):  # a no-break space before : ; ? ! and inside the guillemets
    wrong = re.compile("(?<!\u00a0)[:;?!](?=\\s|$)|(?<!\u00a0)»|«(?!\u00a0)| \u00a0|\u00a0 |'")
    return ["fr.json: %r in: %s" % (m.group(0), v) for v in fr.values() for m in [wrong.search(v)] if m]


def inputs():
    return (json.loads(read("portal/i18n/pt.json")), json.loads(read("portal/i18n/fr.json")), read(TEMPLATE),
            {f: read("arduino/ledmatrix/" + f) for f in FIRMWARE})


class Translations(unittest.TestCase):
    maxDiff = None

    def test_everything_is_translated_and_nothing_is_left_over(self):
        self.assertEqual(check(*inputs()), [])

    def test_the_language_itself(self):
        pt, fr, _, _ = inputs()
        self.assertEqual(check_portuguese(pt) + check_french(fr), [])

    def test_the_scans_find_what_they_should(self):
        # a scan that finds nothing any more (the source was reorganised) must fail here, not pass in silence
        _, _, template, src = inputs()
        found = firmware_texts(src)
        least = {"problem kinds": 7, "problem sentences": 45, "refusals": 13, "code sentences": 4, "rollback reasons": 7, "update answers": 7, "display name errors": 5,
                 "settings errors": 28, "request refusals": 3, "live problems": 1, "self-test": 4, "other sentences": 0}
        self.assertEqual([w for w in least if len(found[w]) < least[w]], [], {w: len(t) for w, t in found.items()})
        self.assertEqual(set(least), set(found))
        self.assertGreater(len(html_texts(template)), 100)
        self.assertGreater(len(script_texts(template)[0]), 130)

    def test_the_buffer_sizes_are_the_firmwares(self):
        _, _, template, src = inputs()
        self.assertIn("char why[%d]" % (LONG_CAP + 1), src["problems.h"])
        self.assertIn("char error[%d]" % (LONG_CAP + 1), src["otalogic.h"])
        self.assertIn("char why_[%d]" % (SHORT_CAP + 1), src["otalogic.h"])
        self.assertIn("char note[%d]" % (SHORT_CAP + 1), src["ota.cpp"])
        self.assertIn("DEV_CUT = %d;" % SHORT_CAP, template)
        found = firmware_texts(src)
        # what passes through the short buffers fits in them, and a sentence with a value is never cut: only whole ones are looked up by their start
        for t in found["rollback reasons"] + found["code sentences"] + found["refusals"]:
            self.assertLessEqual(len(t.replace("{}", "3600")), SHORT_CAP, t)
        for t in found["problem sentences"]:
            if "{}" in t:
                self.assertLessEqual(len(t.replace("{}", "9999.9999.9999")), LONG_CAP, t)

    def test_the_chooser_lists_the_languages_of_the_firmware(self):
        c = read("arduino/ledmatrix/lang.h")
        rows = [re.findall('"([^"]+)"', re.search(n + r"\[COUNT\] = \{([^}]*)\}", c).group(1)) for n in ("CODES", "TAGS", "NAMES")]
        t = read(TEMPLATE)
        opts = re.search(r'<select id="lang"[^>]*>(.*?)</select>', t).group(1)
        self.assertEqual(re.findall(r'<option value="(\w+)">([^<]+)</option>', opts), list(zip(rows[0], rows[2])))
        self.assertIn("LANGS = [%s]" % ", ".join("'%s'" % x for x in rows[0]), t)
        self.assertIn("TAGS = { %s }" % ", ".join("%s: '%s'" % x for x in zip(rows[0], rows[1])), t)

    def test_the_built_page_holds_the_translations(self):
        pt, fr, _, _ = inputs()
        page = read("arduino/ledmatrix/portal_page.h")
        self.assertEqual(json.JSONDecoder().raw_decode(page, page.index("I18N = ") + 7)[0], {k: [pt[k], fr[k]] for k in pt},
                         "portal_page.h is stale: run python3 tools/build_web.py")


class Omissions(unittest.TestCase):
    """The checks above, on inputs broken on purpose: each kind of mistake must be reported."""

    def setUp(self):
        self.pt, self.fr, self.template, self.src = inputs()

    def reported(self, words):
        bad = check(self.pt, self.fr, self.template, self.src)
        self.assertTrue(any(words in b for b in bad), "not noticed: %s\n%s" % (words, bad))

    def swap(self, old, new):
        self.assertIn(old, self.template)
        self.template = self.template.replace(old, new, 1)

    def add(self, name, old, new):
        self.assertIn(old, self.src[name])
        self.src[name] = self.src[name].replace(old, new, 1)

    def test_a_key_in_one_language_only(self):
        del self.fr["Save"]
        self.reported("only in one of pt.json and fr.json: Save")

    def test_an_entry_nobody_uses(self):
        self.pt["Old text."] = self.fr["Old text."] = "x"
        self.reported("no longer used: Old text.")

    def test_a_new_text_in_the_html(self):
        self.swap("<h2>Layouts</h2>", "<h2>Layouts</h2><p>New words here.</p>")
        self.reported("page: not in pt.json: New words here.")

    def test_a_new_attribute(self):
        self.swap('id="q" placeholder="', 'id="q" title="Hover words" placeholder="')
        self.reported("page: not in fr.json: Hover words")

    def test_a_new_call_in_the_script(self):
        self.swap("_t('Saving…')", "_t('Saving it…')")
        self.reported("page: not in pt.json: Saving it…")

    def test_a_text_that_skips_the_translation(self):
        self.swap("_t('The test could not run.')", "'The test could not run.'")
        self.reported("a text outside _t(): The test could not run.")

    def test_a_call_with_something_else_than_a_text(self):
        self.swap("_t('Saving…')", "_t(saving)")
        self.reported("_t() without a plain")

    def test_placeholders(self):
        k = "Checked {ago}."
        self.fr[k] = self.fr[k].replace("{ago}", "{il_y_a}")
        self.reported("fr.json: the placeholders differ: " + k)

    def test_elements(self):
        k = next(k for k in self.pt if "<1>" in k)
        good = self.pt[k]
        for broken in (good.replace("<1>", "").replace("</1>", ""), good + "<b>x</b>", good.replace("<1>", "<2>")):
            self.pt[k] = broken
            self.reported("pt.json: the elements differ: " + k)

    def test_an_entry_left_in_english(self):
        self.pt["Save"] = "Save"
        self.reported("pt.json: not translated: Save")

    def test_new_sentences_in_the_firmware(self):
        for name, old, new, words in [
            ("problems.h", 's = "The server did not answer in time.";', 's = "The server "\n        "is asleep.";', "problem sentences: not in pt.json: The server is asleep."),
            ("problems.h", 'return "logo";', 'return "stars";', "problem kinds: not in fr.json: stars"),
            ("problems.h", "is limiting requests (HTTP 429)", "is limiting requests (HTTP %d)", "not in the page's DEV_PATTERNS"),
            ("otalogic.h", 'return "A check is already running.";', 'return "A check runs.";', "refusals: not in pt.json: A check runs."),
            ("otalogic.h", 'return "The file is too big.";', 'return "Too big.";', "refusals: not in pt.json: Too big."),
            ("otalogic.h", "The new version kept restarting.", "It kept restarting.", "rollback reasons: not in pt.json"),
            ("otalogic.h", "The panel stalled for more than a second.", "The panel stalled.", "rollback reasons: not in pt.json"),
            ("otalogic.h", "That code is not right.", "Wrong code.", "code sentences: not in pt.json"),
            ("ota.cpp", '"No file was sent."', '"Nothing was sent."', "update answers: not in pt.json"),
            ("ota.cpp", "Reply apiState() {", 'Reply apiX() { String m = "A sentence sent in a new way."; }\nReply apiState() {', "other sentences: not in pt.json"),
            ("updatesig.h", "namespace updatesig {", 'namespace updatesig {\ninline const char *w() { return "The signature is strange."; }', "other sentences: not in pt.json"),
            ("devicename.h", "The display name cannot be empty.", "Give it a name.", "display name errors: not in pt.json"),
            ("settings.cpp", "That was not valid JSON.", "That is no JSON.", "settings errors: not in pt.json"),
            ("net.cpp", "came from another web page", "came from elsewhere", "request refusals: not in pt.json"),
            ("net.cpp", "Try the connection test afterwards.", "Test later.", "request refusals: not in pt.json"),
            ("live.cpp", "the time servers did not answer", "no time server answered", "live problems: not in pt.json"),
            ("live.cpp", '"dual-stack host"', '"host with both"', "self-test: not in pt.json"),
            ("live.cpp", "skipped: no service address saved", "skipped: no address", "self-test: not in pt.json"),
        ]:
            with self.subTest(new=new):
                self.setUp()
                self.add(name, old, new)
                self.reported(words)

    def test_the_language_checks(self):
        self.assertTrue(check_portuguese({"a": "O ecrã está reiniciando."}) and check_portuguese({"a": "Escreva a senha."}))
        self.assertFalse(check_portuguese({"a": "O ecrã está a reiniciar."}))
        self.assertTrue(check_french({"a": "Prêt ?"}) and check_french({"a": "« oui »"}) and check_french({"a": "l'heure"}))
        self.assertFalse(check_french({"a": "Prêt\u00a0? «\u00a0oui\u00a0» à 23:30"}))


if __name__ == "__main__":
    unittest.main()
