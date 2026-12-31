"""Generate per-language Scribbolyth help cheatsheets.

`build_help_tree(lang)` returns a treeData list for one Language.  Comment
delimiters, marker characters and method/constructor tokens all come from the
language configuration, so help_cpp.html and help_python.html describe the
syntax you actually write in each language instead of a single hard-coded
C++ cheatsheet.
"""

import hashlib
import os


def _id(seed):
    return hashlib.sha1(("help:" + seed).encode("utf-8")).hexdigest()[:8]


def _indent(text, spaces=4):
    """Prefix every non-empty line of `text` with `spaces` spaces."""
    pad = " " * spaces
    return "\n".join(pad + ln if ln else "" for ln in text.split("\n"))


class _Syntax:
    """Rendering helpers derived from one Language config."""

    def __init__(self, lang):
        self.lang = lang
        self.slug = os.path.splitext(os.path.basename(lang.source))[0]
        self.lc = lang.line_comment or ""
        self.lm = lang.line_markers
        self.bm = lang.block_markers
        self.bo = lang.block_open or ""
        self.bc = lang.block_close or ""

    def line(self, marker):
        return self.lc + marker if marker else ""

    def block(self, marker):
        return self.bo + marker if (marker and self.bo) else ""

    @property
    def config(self):
        return self.lc + self.lang.config_prefix

    @property
    def uses_block_doc(self):
        return bool(self.bm.get("doc") and self.bo)

    @property
    def doc_open(self):
        return self.block(self.bm.get("doc")) or self.line(self.lm.get("doc"))

    @property
    def pinned_open(self):
        return (self.block(self.bm.get("pinned"))
                or self.line(self.lm.get("pinned")))

    @property
    def sub_open(self):
        return self.block(self.bm.get("sub")) or self.line(self.lm.get("sub"))

    @property
    def block_doc_close(self):
        marker = self.bm.get("doc")
        return self.bo + marker + self.bc if (marker and self.bo) else ""

    @property
    def line_close(self):
        return self.line(self.lm.get("close"))

    @property
    def doc_close(self):
        return self.block_doc_close or self.line_close

    @property
    def folder(self):
        return self.line(self.lm.get("folder"))

    @property
    def manual(self):
        return self.block(self.bm.get("manual"))

    @property
    def append(self):
        return (self.block(self.bm.get("append"))
                or self.line(self.lm.get("append")))

    @property
    def line_append(self):
        return self.line(self.lm.get("append"))

    @property
    def block_append(self):
        return self.block(self.bm.get("append"))

    @property
    def raw_open(self):
        return self.line(self.lm.get("raw_open"))

    @property
    def raw_close(self):
        return self.line(self.lm.get("raw_close"))

    def has(self, cap):
        if cap == "block":
            return bool(self.bo)
        if cap == "doc":
            return bool(self.doc_open)
        if cap == "pinned":
            return bool(self.pinned_open)
        if cap == "sub":
            return bool(self.sub_open)
        if cap == "append":
            return bool(self.append)
        if cap == "folder":
            return bool(self.lm.get("folder"))
        if cap == "manual":
            return bool(self.manual)
        if cap == "raw":
            return bool(self.lm.get("raw_open") and self.lm.get("raw_close"))
        if cap == "method":
            return bool(self.lang.method_token)
        if cap == "ctor":
            return bool(self.lang.ctor_token)
        if cap == "shorthand":
            return bool(self.lang.shorthands and (
                self.uses_block_doc or self.lang.line_shorthand_prefix))
        if cap == "anchor":
            return self.lang.anchor_re is not None
        return False


def _doc_example(s, kind, title, body=()):
    """Example text for a doc/pinned/sub block using the language's markers."""
    body = [b for b in body if b]
    marker = s.bm.get(kind)
    if marker and s.bo:
        lines = [title] + body
        return s.bo + marker + "\n" + "\n".join(lines) + "\n" + s.bc
    marker = s.lm.get(kind)
    if not marker:
        return ""
    out = [s.lc + marker + " " + title]
    if kind == "doc":
        for b in body:
            if s.line_append:
                out.append(s.line_append + " " + b)
            else:
                out.append(b)
    elif body:
        out[0] = s.lc + marker + " " + title + " - " + " ".join(body)
    return "\n".join(out)


def _callable_example(s, title, token, decl, body=()):
    """A doc comment carrying a callable marker, followed by a definition."""
    body = [b for b in body if b]
    if s.uses_block_doc:
        lines = [title] + body + [token]
        doc = s.bo + s.bm["doc"] + "\n" + "\n".join(lines) + "\n" + s.bc
    else:
        out = [s.lc + (s.lm.get("doc") or "") + " " + title]
        for b in body:
            if s.line_append:
                out.append(s.line_append + " " + b)
        out.append(s.lc + token)
        doc = "\n".join(out)
    return doc + "\n" + decl


def _shorthand_example(s, letter, title, body, decl):
    if not s.uses_block_doc:
        return ""
    lines = [title] + [b for b in body if b]
    doc = s.bo + s.bm["doc"] + letter + "\n" + "\n".join(lines) + "\n" + s.bc
    return doc + "\n" + decl


def _snippets(lang):
    """Language-specific example declarations and prose."""
    if lang.callable_parser == "python":
        return {
            "method_title": "pad_right",
            "ctor_title": "Widget",
            "method_decl": "def pad_right(s: str, width: int) -> str:\n    ...",
            "ctor_decl": "class Widget:\n    ...",
            "raw_code": "answer = 42",
            "anchor": "the first source file (anchors are disabled for this language)",
            "ctor_prose": (
                "Like the method marker, but for a class: replaces the marker "
                "with the class signature and its parameters."),
            "method_prose": (
                "Replaces the marker with the signature, name, return type and "
                "parameters of the def/class immediately following the comment. "
                "Left untouched when no definition follows."),
            "file_name": "main.py",
        }
    return {
        "method_title": "PadRight",
        "ctor_title": "Widget opening",
        "method_decl": ("std::string PadRight(const std::string& s, "
                        "std::size_t width)\n{...}"),
        "ctor_decl": ("Widget(std::shared_ptr<State> state, bool* show)\n"
                      "  : state_(std::move(state)), show_(show) {}"),
        "raw_code": "int answer = 42;",
        "anchor": "the file containing `int main`",
        "ctor_prose": (
            "Like !_method but for constructors: replaces the marker with the "
            "signature, constructor name, qualifiers (explicit/noexcept), "
            "parameters and initializer members. The `Called By` list is "
            "generated automatically from constructor call sites; do not write "
            "it by hand."),
        "method_prose": (
            "Replaces the marker with the signature, method name, return type, "
            "qualifiers (const/override/...), and a list of the parameters of "
            "the function/method definition that immediately follows the "
            "comment. The `Called By` list is generated automatically from "
            "calls and callback references; do not write it by hand."),
        "file_name": "main.cpp",
    }


def _worked_example(s, lang, snip):
    """A short end-to-end example written in the target language's grammar."""
    parts = []
    if s.uses_block_doc:
        if s.manual:
            parts += [s.manual + "Introduction]", "Introduction",
                      "Some intro text.", s.bc]
        parts += [s.config + "coderoot=/Source Code", ""]
        parts += [s.bo + (s.bm.get("doc") or "") + " main", "main",
                  "Entry point.", s.bc]
        if s.has("raw"):
            parts += [s.raw_open, "int main() { return 0; }", s.raw_close]
        if s.sub_open:
            parts += [s.bo + (s.bm.get("sub") or "") + " note",
                      "A note about main.", s.bc]
        parts += [s.doc_close]
        if s.manual:
            parts += [s.manual + "Contact]", "Contact", s.bc]
    else:
        if s.folder:
            parts += [s.folder + "Introduction]"]
        parts += [s.config + "coderoot=/Source Code", ""]
        parts += [s.line(s.lm.get("doc")) + " main"]
        if s.line_append:
            parts += [s.line_append + " Entry point."]
        if s.has("raw"):
            parts += [s.raw_open, snip["raw_code"], s.raw_close]
        if s.sub_open:
            parts += [s.line(s.lm.get("sub")) + " note - A note about main."]
        if s.line_close:
            parts += [s.line_close]
        if s.folder:
            parts += [s.folder + "Contact]"]
    return "\n".join(parts)


def _node(s, path, title, content, children=None):
    return {
        "id": _id(s.slug + "/" + path),
        "title": title,
        "content": content,
        "children": children or [],
        "expanded": False,
    }


def build_help_tree(lang):
    """Return the cheatsheet treeData for `lang` as a list of dicts."""
    s = _Syntax(lang)
    snip = _snippets(lang)
    exts = ", ".join(lang.extensions) or "(none)"

    overview = _node(
        s, "Overview", "Overview",
        "DocsGen Cheatsheet\n\n"
        "A mini-doxygen: it harvests structured comments from the source tree "
        "and rebuilds developers/devnotes.html with a clickable outline of "
        "your code.\n\n"
        "This cheatsheet describes the %s grammar (extensions: %s)."
        % (lang.name, exts))

    usage = _node(
        s, "Usage", "Usage",
        "Build the notes\n\n"
        "    ./docsgen/gendocs.sh\n\n"
        "Copies the template (config/scribboleth.html), rewrites the <title>, "
        "harvests the configured source extensions (%s), and injects the tree "
        "into `let treeData`.\n"
        "First run creates a Python venv under docsgen/.venv (only the stdlib "
        "is needed).\n"
        "Output is deterministic: identical sources -> byte-identical output."
        % exts)

    ref_children = []

    ref_children.append(_node(
        s, "repr/config", s.config + "key=value",
        "Config marker (line comment)\n\n"
        "    " + s.config + "coderoot=/Source Code\n"
        "    " + s.config + "structure=/Project Structure\n\n"
        "Recognized keys:\n"
        "    coderoot    path the source-code nodes hang from (default /src)\n"
        "    structure   a single topic node holding an ASCII tree of the "
        "project directories\n"
        "The last marker of each key wins."))

    if s.has("anchor"):
        coderoot_placement = (
            "Files keep their source-relative path under the root, and "
            + snip["anchor"] + " controls where the coderoot section appears "
            "among custom nodes.")
    else:
        coderoot_placement = (
            "Files keep their source-relative path under the root. Anchoring "
            "is disabled for this language, so the coderoot section follows "
            "any custom nodes.")
    ref_children.append(_node(
        s, "repr/coderoot", s.config + "coderoot",
        "Code root node\n\n"
        "    " + s.config + "coderoot=/Source Code\n\n"
        "Creates the folder that all harvested file and doc-block nodes hang "
        "from. The last path segment is the node title (Source Code); when "
        "the marker is omitted the root is /src.\n"
        "The marker is a line comment and can appear anywhere in the source; "
        "the last marker for the key wins. " + coderoot_placement))

    ref_children.append(_node(
        s, "repr/structure", s.config + "structure",
        "Structure topic node\n\n"
        "    " + s.config + "structure=/Project Structure\n"
        "    " + s.config + "structure=/Project Structure=../\n\n"
        "Creates one top-level note named after the last path segment "
        "(Project Structure). Its content is a text tree of the directories "
        "it walks:\n\n"
        "    src/\n"
        "    |-- config/\n"
        "    |   `-- config.cpp\n"
        "    `-- main.cpp\n\n"
        "By default it walks the source root (src/). Append =dir to walk "
        "another directory; relative dir paths resolve against docsgen/, so "
        "../ is the project root. Hidden directories, __pycache__, and the "
        "entries in IGNORE_PATHS at the top of harvest.py are skipped. The "
        "node is placed among the custom nodes according to the marker's "
        "source line."))

    if s.folder:
        ref_children.append(_node(
            s, "repr/folder", s.folder + "path]",
            "Folder-only node (line comment)\n\n"
            "    " + s.folder + "Introduction/Key Codes]\n"
            "    " + s.folder + "./Intro Folder]\n\n"
            "Creates a folder at the path. A leading ./-path is relative to "
            "the current file's node under the source-code root: in "
            "treeview/treeview.cpp, " + s.folder + "./Intro Folder] lands on "
            "<coderoot>/treeview/treeview.cpp/Intro Folder. No content."))

    if s.manual:
        ref_children.append(_node(
            s, "repr/manual", s.manual + "path]",
            "Custom node (block comment)\n\n"
            "    " + s.manual + "Contact]\n"
            "    Contact\n"
            "    " + s.bc + "\n\n"
            "A manual note at the path; the last path segment is the title, "
            "the rest is content. A leading ./-path is relative to the "
            "current file's node, like " + s.folder + "./...]."))

    if s.doc_open:
        ref_children.append(_node(
            s, "repr/doc", s.doc_open,
            "Source-code doc block\n\n"
            + _indent(_doc_example(s, "doc", "widget", ["A widget."])) + "\n\n"
            "Title = first content line. Opens a *region* that stays open "
            "until " + s.doc_close + ", so doc and sub blocks inside it nest "
            "under it. Every file with a doc block becomes a folder node. "
            "Each doc needs its own close marker if you want siblings."))

    if s.pinned_open:
        pinned_body = (
            "Doc block, source order\n\n"
            + _indent(_doc_example(s, "pinned", "Third note",
                                   ["Stays where I put it."])) + "\n\n"
            "Identical to the doc block in every way - same region, title "
            "rule, nesting and attachment rules - except the node is "
            "*pinned*: it keeps its source-order slot instead of being "
            "alphabetized. The region is still closed by " + s.doc_close +
            ". Children inside the region still sort normally.")
        if s.bm.get("pinned") and s.lm.get("pinned"):
            pinned_body += (
                "\nThe line-comment form " + s.line(s.lm["pinned"]) +
                " Text does the same as a one-line block pin (it opens a "
                "region too, so it needs a close marker).")
        ref_children.append(_node(
            s, "repr/pinned", s.pinned_open, pinned_body))

    if s.sub_open:
        body = ["A knob."] if s.uses_block_doc else []
        ref_children.append(_node(
            s, "repr/sub", s.sub_open,
            "Sub-note\n\n"
            + _indent(_doc_example(s, "sub", "knob", body)) + "\n\n"
            "A child of the innermost open doc region in the same file. "
            "Ignored when no doc region is open."))

    closes = [c for c in (s.block_doc_close, s.line_close) if c]
    closes = list(dict.fromkeys(closes))
    if closes:
        close_title = " / ".join(closes)
        close_body = "\n".join("    " + c for c in closes)
        ref_children.append(_node(
            s, "repr/close", close_title,
            "Close the region\n\n"
            + close_body + "\n\n"
            "Closes the innermost open doc region. Creates no node of its "
            "own. A close with nothing open is a no-op."))

    if s.block_append:
        ref_children.append(_node(
            s, "repr/append-block", s.block_append,
            "Append to current node\n\n"
            "    " + s.block_append + " An extra paragraph for the current "
            "node. " + s.bc + "\n\n"
            "Appends its (de-indented) text to the current documentation "
            "node's content."))

    if s.line_append:
        ref_children.append(_node(
            s, "repr/append-line", s.line_append,
            "Append to current node (single line)\n\n"
            "    " + s.line_append + " Extra detail on this line.\n\n"
            "The rest of the line after " + s.line_append + " is appended to "
            "the current documentation node's content, exactly like a "
            "one-line block append."))

    if s.has("ctor"):
        ref_children.append(_node(
            s, "repr/ctor", lang.ctor_token,
            "Describe the following constructor\n\n"
            + _indent(_callable_example(
                s, snip["ctor_title"], lang.ctor_token, snip["ctor_decl"]))
            + "\n\n" + snip["ctor_prose"]))

    if s.has("raw"):
        ref_children.append(_node(
            s, "repr/raw", s.raw_open + " " + s.raw_close,
            "Raw source snippet\n\n"
            "    " + s.raw_open + "\n"
            "    " + snip["raw_code"] + "\n"
            "    " + s.raw_close + "\n\n"
            "Captures the source between the markers verbatim (de-indented) "
            "into the current documentation node. Both markers sit on their "
            "own (possibly indented) lines."))

    if s.has("method"):
        ref_children.append(_node(
            s, "repr/method", lang.method_token,
            "Describe the following definition\n\n"
            + _indent(_callable_example(
                s, snip["method_title"], lang.method_token, snip["method_decl"]))
            + "\n\n" + snip["method_prose"]))

    if s.has("shorthand"):
        for letter, token in sorted(lang.shorthands.items()):
            decl = snip["ctor_decl"] if token == lang.ctor_token else snip["method_decl"]
            kind = "constructor" if token == lang.ctor_token else "method"
            approach = ("comment text is output normally, then the following "
                        "definition is described")
            if s.uses_block_doc:
                title = s.bo + s.bm["doc"] + letter
                example = _shorthand_example(
                    s, letter,
                    snip["method_title"] if kind == "method" else snip["ctor_title"],
                    ["Pads a string."] if kind == "method" else [],
                    decl)
                ref_children.append(_node(
                    s, "repr/shorthand-" + letter, title,
                    "Shorthand: %s doc block\n\n" % kind
                    + _indent(example) + "\n\n"
                    "Same as a " + s.doc_open + " doc block whose text ends "
                    "with a blank line and a `" + token + "` marker: the "
                    + approach + ". The shorthand letter must be followed by "
                    "whitespace, a newline, or the end of the comment, so a title "
                    "that merely starts with '" + letter + "' is left alone."))
            elif lang.line_shorthand_prefix:
                prefix = s.lc + lang.line_shorthand_prefix
                title = prefix + letter
                sample_title = (snip["method_title"] if kind == "method"
                                else snip["ctor_title"])
                example = (title + " " + sample_title + "\n"
                           + decl + "\n"
                           + (s.line_close or ""))
                ref_children.append(_node(
                    s, "repr/shorthand-" + letter, title,
                    "Shorthand: %s doc block\n\n" % kind
                    + _indent(example) + "\n\n"
                    "Same as a " + s.doc_open + " doc block carrying a `"
                    + token + "` marker: the title is taken from this line, "
                    "the following definition is described, and the region "
                    "stays open until " + (s.line_close or "the close marker")
                    + ". The shorthand letter must be followed by whitespace, "
                    "a newline, or end of line."))

    reference = _node(
        s, "Comment Reference", "Comment Reference", "",
        ref_children)

    attachment = _node(
        s, "Attachment Rules", "Attachment Rules",
        "Code snippets (" + s.raw_open + " " + s.raw_close + ") and append "
        "blocks (" + s.append + ") attach to the *current documentation "
        "node*: the innermost open doc region; if none is open, the most "
        "recent doc/sub node in the same file; otherwise they are ignored. "
        "They are appended with a blank line between them.")

    node_model = _node(
        s, "Node Model", "Node Model",
        "Every node is    {id, title, content, children, expanded}\n\n"
        "    folder   content is empty\n"
        "    note     title = first line, body = rest\n"
        "All generated nodes start expanded:false (collapsed).\n"
        "Nodes may have both content and children.\n"
        "In any comment body, a line of just dashes (e.g. ----) becomes an "
        "80-char horizontal rule; code captured by " + s.raw_open + " "
        + s.raw_close + " is never rewritten.")

    if s.has("anchor"):
        ordering_body = (
            "The tree order is anchored to " + snip["anchor"] + ":\n\n"
            "    1. custom nodes before the anchor in that file, plus custom "
            "nodes from any other file\n"
            "    2. the coderoot section (file folders -> doc blocks)\n"
            "    3. custom nodes after the anchor in that file\n"
            "Within a file, actions apply in source order.\n\n")
    else:
        ordering_body = (
            "Anchoring is disabled for this language, so custom nodes keep "
            "the order they are encountered and the coderoot section "
            "follows them.\n\n")
    ordering_body += (
        "Alphabetical sorting (default): the source-code subtree is shown "
        "alphabetically by title (case-insensitive) at every level. Toggle "
        "off with `--no-sort` to keep pure source order.\n\n"
        "Custom nodes, the structure topic node, and pinned doc blocks "
        "(" + s.pinned_open + " ...) are always added in the order they are "
        "encountered - they hold their source slot and never move, even "
        "inside a sorted source subtree.")
    ordering = _node(s, "Ordering", "Ordering", ordering_body)

    worked_body = _worked_example(s, lang, snip)
    worked_body += (
        "\n\nBecomes:\n\n"
        "    Introduction\n"
        "    Source Code\n"
        "      " + snip["file_name"] + "\n"
        "        main  [\"main\" + the snippet + note]\n"
        "    Contact")
    worked = _node(s, "Worked Example", "Worked Example", worked_body)

    return [overview, usage, reference, attachment, node_model, ordering, worked]
