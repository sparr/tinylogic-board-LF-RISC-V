/* The part of libxml2 that xu4 0.9 uses (libxml/tree.h): enough of an XML parser for xu4's own
   configuration files. Elements, attributes, text, comments, CDATA, and the five predefined
   entities and character references; the XML declaration, DOCTYPE, and processing instructions
   are skipped. Errors print where they are and fail the parse. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "libxml/tree.h"

xmlFreeFunc xmlFree = free;

/* Input: the last registered callbacks whose match accepts the name, else stdio */
#define MAX_IO 4
static struct { xmlInputMatchCallback match; xmlInputOpenCallback open;
                xmlInputReadCallback read; xmlInputCloseCallback close; } io[MAX_IO];
static int nio;

int xmlRegisterInputCallbacks(xmlInputMatchCallback match, xmlInputOpenCallback open,
                              xmlInputReadCallback read, xmlInputCloseCallback close) {
    if (nio == MAX_IO) return -1;
    io[nio].match = match; io[nio].open = open; io[nio].read = read; io[nio].close = close;
    return nio++;
}
int xmlFileMatch(const char *filename) { (void)filename; return 1; }
void *xmlFileOpen(const char *filename) { return fopen(filename, "rb"); }
int xmlFileRead(void *context, char *buffer, int len) { return (int)fread(buffer, 1, len, context); }
int xmlFileClose(void *context) { return fclose(context); }

static char *read_all(const char *filename, int *size) {
    xmlInputReadCallback rd = xmlFileRead; xmlInputCloseCallback cl = xmlFileClose;
    void *ctx = NULL;
    for (int i = nio - 1; i >= 0 && !ctx; i--)
        if (io[i].match(filename) && (ctx = io[i].open(filename))) { rd = io[i].read; cl = io[i].close; }
    if (!ctx && !(ctx = xmlFileOpen(filename))) return NULL;
    int cap = 4096, n = 0, r;
    char *buf = malloc(cap + 1);
    while ((r = rd(ctx, buf + n, cap - n)) > 0) {
        n += r;
        if (n == cap) buf = realloc(buf, (cap *= 2) + 1);
    }
    cl(ctx);
    buf[n] = 0;
    *size = n;
    return buf;
}

/* The parser */
typedef struct { const char *p, *end, *start; int bad; } in_t;

static void fail(in_t *in, const char *what) {
    if (in->bad) return;
    int line = 1;
    for (const char *q = in->start; q < in->p; q++) line += *q == '\n';
    fprintf(stderr, "xml: line %d: %s\n", line, what);
    in->bad = 1;
}
static int at(in_t *in, const char *s) { size_t n = strlen(s); return in->end - in->p >= (long)n && !memcmp(in->p, s, n); }
static void skip_ws(in_t *in) { while (in->p < in->end && isspace((unsigned char)*in->p)) in->p++; }
static void skip_past(in_t *in, const char *s) {
    const char *q = strstr(in->p, s);
    if (!q) { fail(in, "unterminated markup"); in->p = in->end; return; }
    in->p = q + strlen(s);
}
static int name_char(int c) { return isalnum(c) || c == '_' || c == ':' || c == '-' || c == '.'; }
static xmlChar *read_name(in_t *in) {
    const char *s = in->p;
    while (in->p < in->end && name_char((unsigned char)*in->p)) in->p++;
    if (in->p == s) { fail(in, "name expected"); return NULL; }
    xmlChar *n = malloc(in->p - s + 1);
    memcpy(n, s, in->p - s); n[in->p - s] = 0;
    return n;
}

/* text up to stop (a character not inside it), with entities replaced */
static xmlChar *read_text(in_t *in, char stop) {
    size_t cap = 64, n = 0;
    xmlChar *t = malloc(cap);
    while (in->p < in->end && *in->p != stop) {
        unsigned c = (unsigned char)*in->p++;
        if (c == '&') {
            static const struct { const char *name; char c; } ents[] = {
                {"amp;", '&'}, {"lt;", '<'}, {"gt;", '>'}, {"quot;", '"'}, {"apos;", '\''} };
            int found = 0;
            for (unsigned i = 0; i < 5 && !found; i++)
                if (at(in, ents[i].name)) { c = (unsigned char)ents[i].c; in->p += strlen(ents[i].name); found = 1; }
            if (!found && at(in, "#")) {
                in->p++;
                int base = 10;
                if (in->p < in->end && *in->p == 'x') { base = 16; in->p++; }
                c = (unsigned)strtoul(in->p, (char **)&in->p, base);
                if (in->p < in->end && *in->p == ';') in->p++;
                if (c > 255) c = '?';
                found = 1;
            }
            if (!found) fail(in, "unknown entity");
        }
        if (n + 2 > cap) t = realloc(t, cap *= 2);
        t[n++] = (xmlChar)c;
    }
    t[n] = 0;
    return t;
}

static xmlNodePtr new_node(xmlElementType type, xmlNodePtr parent) {
    xmlNodePtr n = calloc(1, sizeof *n);
    n->type = type;
    n->parent = parent;
    if (parent) {
        n->prev = parent->last;
        if (parent->last) parent->last->next = n; else parent->children = n;
        parent->last = n;
    }
    return n;
}

static void parse_content(in_t *in, xmlNodePtr parent);

static void parse_element(in_t *in, xmlNodePtr parent) {
    in->p++;   /* '<' */
    xmlNodePtr e = new_node(XML_ELEMENT_NODE, parent);
    e->name = read_name(in);
    xmlAttr **tail = &e->properties;
    for (;;) {
        skip_ws(in);
        if (in->bad || in->p >= in->end) { fail(in, "unterminated tag"); return; }
        if (at(in, "/>")) { in->p += 2; return; }
        if (*in->p == '>') { in->p++; break; }
        xmlAttr *a = calloc(1, sizeof *a);
        a->name = read_name(in);
        skip_ws(in);
        if (in->p >= in->end || *in->p != '=') { fail(in, "'=' expected"); free(a); return; }
        in->p++;
        skip_ws(in);
        char q = in->p < in->end ? *in->p : 0;
        if (q != '"' && q != '\'') { fail(in, "quoted value expected"); free(a); return; }
        in->p++;
        a->value = read_text(in, q);
        in->p++;
        *tail = a; tail = &a->next;
    }
    parse_content(in, e);
    if (in->bad) return;
    in->p += 2;   /* "</" */
    xmlChar *end = read_name(in);
    if (end && strcmp((char *)end, (const char *)e->name)) fail(in, "mismatched end tag");
    free(end);
    skip_ws(in);
    if (in->p < in->end && *in->p == '>') in->p++; else fail(in, "'>' expected");
}

/* children until "</" or the end */
static void parse_content(in_t *in, xmlNodePtr parent) {
    while (in->p < in->end && !in->bad) {
        if (at(in, "</")) return;
        if (at(in, "<!--")) {
            const char *s = in->p + 4;
            skip_past(in, "-->");
            if (parent) {
                xmlNodePtr c = new_node(XML_COMMENT_NODE, parent);
                c->name = (const xmlChar *)"comment";
                size_t n = in->p - 3 - s;
                c->content = malloc(n + 1); memcpy(c->content, s, n); c->content[n] = 0;
            }
        } else if (at(in, "<![CDATA[")) {
            const char *s = in->p + 9;
            skip_past(in, "]]>");
            xmlNodePtr t = new_node(XML_TEXT_NODE, parent);
            t->name = (const xmlChar *)"text";
            size_t n = in->p - 3 - s;
            t->content = malloc(n + 1); memcpy(t->content, s, n); t->content[n] = 0;
        } else if (at(in, "<?")) {
            skip_past(in, "?>");
        } else if (at(in, "<!")) {   /* DOCTYPE, with any internal subset */
            int depth = 0;
            for (; in->p < in->end; in->p++) {
                if (*in->p == '[') depth++;
                else if (*in->p == ']') depth--;
                else if (*in->p == '>' && depth <= 0) { in->p++; break; }
            }
        } else if (*in->p == '<') {
            parse_element(in, parent);
        } else {
            xmlChar *text = read_text(in, '<');
            if (parent) {
                xmlNodePtr t = new_node(XML_TEXT_NODE, parent);
                t->name = (const xmlChar *)"text";
                t->content = text;
            } else free(text);
        }
    }
}

static void free_nodes(xmlNodePtr n) {
    while (n) {
        xmlNodePtr next = n->next;
        free_nodes(n->children);
        for (xmlAttr *a = n->properties, *an; a; a = an) { an = a->next; free((void *)a->name); free(a->value); free(a); }
        if (n->type == XML_ELEMENT_NODE) free((void *)n->name);
        free(n->content);
        free(n);
        n = next;
    }
}

xmlDocPtr xmlParseMemory(const char *buffer, int size) {
    in_t in = { buffer, buffer + size, buffer, 0 };
    xmlNode root = { 0 };
    root.type = XML_DOCUMENT_NODE;
    parse_content(&in, &root);
    if (!in.bad && in.p < in.end) fail(&in, "unexpected end tag");
    if (in.bad) { free_nodes(root.children); return NULL; }
    xmlDocPtr doc = calloc(1, sizeof *doc);
    doc->children = root.children;
    for (xmlNodePtr n = doc->children; n; n = n->next) { n->parent = NULL; n->doc = doc; }
    return doc;
}

xmlDocPtr xmlParseFile(const char *filename) {
    int size;
    char *buf = read_all(filename, &size);
    if (!buf) { fprintf(stderr, "xml: cannot open %s\n", filename); return NULL; }
    xmlDocPtr doc = xmlParseMemory(buf, size);
    if (!doc) fprintf(stderr, "xml: in %s\n", filename);
    free(buf);
    return doc;
}

void xmlFreeDoc(xmlDocPtr doc) {
    if (!doc) return;
    free_nodes(doc->children);
    free(doc);
}

xmlNodePtr xmlDocGetRootElement(xmlDocPtr doc) {
    for (xmlNodePtr n = doc ? doc->children : NULL; n; n = n->next)
        if (n->type == XML_ELEMENT_NODE) return n;
    return NULL;
}

xmlAttrPtr xmlHasProp(xmlNodePtr node, const xmlChar *name) {
    if (!node || node->type != XML_ELEMENT_NODE) return NULL;
    for (xmlAttr *a = node->properties; a; a = a->next)
        if (!strcmp((const char *)a->name, (const char *)name)) return a;
    return NULL;
}

xmlChar *xmlGetProp(xmlNodePtr node, const xmlChar *name) {
    xmlAttr *a = xmlHasProp(node, name);
    return a ? (xmlChar *)strdup((const char *)a->value) : NULL;
}

int xmlNodeIsText(xmlNodePtr node) { return node && node->type == XML_TEXT_NODE; }

int xmlStrcmp(const xmlChar *a, const xmlChar *b) {
    if (a == b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    return strcmp((const char *)a, (const char *)b);
}
int xmlStrcasecmp(const xmlChar *a, const xmlChar *b) {
    if (a == b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    return strcasecmp((const char *)a, (const char *)b);
}

static void cat_text(xmlNodePtr n, char **s, size_t *len) {
    for (; n; n = n->next) {
        if (n->type == XML_TEXT_NODE && n->content) {
            size_t k = strlen((char *)n->content);
            *s = realloc(*s, *len + k + 1);
            memcpy(*s + *len, n->content, k + 1);
            *len += k;
        } else if (n->type == XML_ELEMENT_NODE) cat_text(n->children, s, len);
    }
}
xmlChar *xmlNodeGetContent(xmlNodePtr node) {
    if (!node) return NULL;
    if (node->type == XML_TEXT_NODE) return (xmlChar *)strdup((char *)node->content);
    char *s = strdup(""); size_t len = 0;
    cat_text(node->children, &s, &len);
    return (xmlChar *)s;
}
xmlChar *xmlNodeListGetString(xmlDocPtr doc, xmlNodePtr list, int inLine) {
    (void)doc; (void)inLine;
    char *s = strdup(""); size_t len = 0;
    cat_text(list, &s, &len);
    return (xmlChar *)s;
}

int xmlValidateDocument(xmlValidCtxt *ctxt, xmlDocPtr doc) { (void)ctxt; (void)doc; return 1; }
