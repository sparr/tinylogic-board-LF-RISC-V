/* The part of libxml2 that xu4 0.9 uses (../minixml.c): a document tree of elements, text, and
   comments, with attributes. No DTD processing and no validation. */
#pragma once
#include <stddef.h>
#include <stdlib.h>   /* as libxml2's headers, which xu4 relies on for malloc */
#include <string.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned char xmlChar;

typedef enum { XML_ELEMENT_NODE = 1, XML_ATTRIBUTE_NODE = 2, XML_TEXT_NODE = 3,
               XML_COMMENT_NODE = 8, XML_DOCUMENT_NODE = 9 } xmlElementType;

typedef struct _xmlAttr {
    struct _xmlAttr *next;
    const xmlChar *name;
    xmlChar *value;
} xmlAttr, *xmlAttrPtr;

typedef struct _xmlNode {
    void *_private;
    xmlElementType type;
    const xmlChar *name;
    struct _xmlNode *children, *last, *parent, *next, *prev;
    struct _xmlDoc *doc;
    xmlChar *content;
    xmlAttr *properties;
} xmlNode, *xmlNodePtr;

#define xmlChildrenNode children
#define xmlRootNode children

typedef struct _xmlDoc {
    xmlNode *children;
    void *intSubset;   /* always 0: the DOCTYPE is skipped */
} xmlDoc, *xmlDocPtr;

typedef void (*xmlFreeFunc)(void *mem);
extern xmlFreeFunc xmlFree;

xmlDocPtr xmlParseFile(const char *filename);
xmlDocPtr xmlParseMemory(const char *buffer, int size);
void xmlFreeDoc(xmlDocPtr doc);
xmlNodePtr xmlDocGetRootElement(xmlDocPtr doc);
xmlChar *xmlGetProp(xmlNodePtr node, const xmlChar *name);   /* a copy, for xmlFree */
xmlAttrPtr xmlHasProp(xmlNodePtr node, const xmlChar *name);
int xmlNodeIsText(xmlNodePtr node);
int xmlStrcmp(const xmlChar *a, const xmlChar *b);
int xmlStrcasecmp(const xmlChar *a, const xmlChar *b);
xmlChar *xmlNodeGetContent(xmlNodePtr node);
xmlChar *xmlNodeListGetString(xmlDocPtr doc, xmlNodePtr list, int inLine);

/* input callbacks, as libxml2's xmlIO */
typedef int (*xmlInputMatchCallback)(const char *filename);
typedef void *(*xmlInputOpenCallback)(const char *filename);
typedef int (*xmlInputReadCallback)(void *context, char *buffer, int len);
typedef int (*xmlInputCloseCallback)(void *context);
int xmlRegisterInputCallbacks(xmlInputMatchCallback match, xmlInputOpenCallback open,
                              xmlInputReadCallback read, xmlInputCloseCallback close);
int xmlFileMatch(const char *filename);
void *xmlFileOpen(const char *filename);
int xmlFileRead(void *context, char *buffer, int len);
int xmlFileClose(void *context);

/* validation: accepted, never done */
typedef void (*xmlValidityErrorFunc)(void *ctx, const char *msg, ...);
typedef struct { void *userData; xmlValidityErrorFunc error, warning; } xmlValidCtxt;
int xmlValidateDocument(xmlValidCtxt *ctxt, xmlDocPtr doc);

#ifdef __cplusplus
}
#endif
