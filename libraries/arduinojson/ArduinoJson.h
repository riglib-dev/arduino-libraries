// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Riglib
// Clean-room RFC 8259 JSON DOM, recursive-descent parser, and serializer
// compatible with ArduinoJson v7 (JsonDocument) and v6 (Static/DynamicJsonDocument).
#pragma once

#include <Arduino.h>
#include <Print.h>
#include <Stream.h>
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

class DeserializationError {
public:
  enum Code : uint8_t {
    Ok = 0,
    EmptyInput,
    IncompleteInput,
    InvalidInput,
    NoMemory,
    TooDeep
  };

  DeserializationError() : _code(Ok) {}
  DeserializationError(Code c) : _code(c) {}

  Code code() const { return _code; }
  explicit operator bool() const { return _code != Ok; }
  bool operator==(Code c) const { return _code == c; }
  bool operator!=(Code c) const { return _code != c; }
  bool operator==(const DeserializationError &o) const { return _code == o._code; }
  bool operator!=(const DeserializationError &o) const { return _code != o._code; }

  const char *c_str() const {
    switch (_code) {
      case Ok: return "Ok";
      case EmptyInput: return "EmptyInput";
      case IncompleteInput: return "IncompleteInput";
      case InvalidInput: return "InvalidInput";
      case NoMemory: return "NoMemory";
      case TooDeep: return "TooDeep";
      default: return "Unknown";
    }
  }

private:
  Code _code;
};

namespace riglib_json {

enum NodeKind : uint8_t {
  KIND_NULL = 0,
  KIND_BOOL,
  KIND_INT,
  KIND_FLOAT,
  KIND_STRING,
  KIND_OBJECT,
  KIND_ARRAY
};

struct Node {
  NodeKind kind;
  int16_t next;       // next sibling in object/array
  int16_t firstChild; // head child for object/array
  int16_t lastChild;  // tail child for O(1) append
  char *key;          // non-null when member of an object
  union {
    bool b;
    long i;
    double f;
    char *s;
  } val;
};

inline char *dupStr(const char *s, size_t len) {
  char *p = (char *)malloc(len + 1U);
  if (!p) return nullptr;
  if (len > 0 && s) memcpy(p, s, len);
  p[len] = '\0';
  return p;
}

inline char *dupCStr(const char *s) {
  return dupStr(s ? s : "", s ? strlen(s) : 0U);
}

} // namespace riglib_json

class JsonDocument;
class JsonVariant;
class JsonObject;
class JsonArray;

class JsonDocument {
public:
  JsonDocument() = default;
  explicit JsonDocument(size_t) {}

  ~JsonDocument() { releaseAll(); }

  JsonDocument(const JsonDocument &) = delete;
  JsonDocument &operator=(const JsonDocument &) = delete;

  void clear() {
    releaseAll();
  }

  bool isNull() const {
    return _root < 0 || _nodes[_root].kind == riglib_json::KIND_NULL;
  }

  size_t size() const { return countChildren(_root); }

  bool containsKey(const char *key) const {
    return findChild(_root, key) >= 0;
  }

  bool containsKey(const String &key) const {
    return containsKey(key.c_str());
  }

  inline JsonVariant operator[](const char *key);
  inline JsonVariant operator[](const String &key);
  inline JsonVariant operator[](size_t index);
  inline JsonVariant operator[](int index);

  template <typename T> inline T to();
  template <typename T> inline T as();
  inline JsonObject createNestedObject(const char *key);
  inline JsonArray createNestedArray(const char *key);

  // Internal node pool helpers (index-based so realloc never invalidates handles)
  int16_t rootIndex() const { return _root; }

  int16_t ensureRoot(riglib_json::NodeKind kind) {
    if (_root < 0) {
      _root = allocNode(kind);
    } else if (_nodes[_root].kind == riglib_json::KIND_NULL) {
      _nodes[_root].kind = kind;
    }
    return _root;
  }

  int16_t resetRoot(riglib_json::NodeKind kind) {
    clear();
    _root = allocNode(kind);
    return _root;
  }

  int16_t allocNode(riglib_json::NodeKind kind) {
    if (_count >= _cap) {
      uint16_t nextCap = _cap == 0 ? 16 : (uint16_t)(_cap * 2U);
      if (nextCap > 2048) return -1;
      riglib_json::Node *grown = (riglib_json::Node *)realloc(_nodes, (size_t)nextCap * sizeof(riglib_json::Node));
      if (!grown) return -1;
      _nodes = grown;
      _cap = nextCap;
    }
    int16_t idx = (int16_t)_count++;
    riglib_json::Node &n = _nodes[idx];
    n.kind = kind;
    n.next = -1;
    n.firstChild = -1;
    n.lastChild = -1;
    n.key = nullptr;
    n.val.i = 0;
    return idx;
  }

  riglib_json::Node *nodeAt(int16_t idx) {
    return (idx >= 0 && (uint16_t)idx < _count) ? &_nodes[idx] : nullptr;
  }

  const riglib_json::Node *nodeAt(int16_t idx) const {
    return (idx >= 0 && (uint16_t)idx < _count) ? &_nodes[idx] : nullptr;
  }

  int16_t findChild(int16_t parentIdx, const char *key) const {
    const riglib_json::Node *p = nodeAt(parentIdx);
    if (!p || p->kind != riglib_json::KIND_OBJECT || !key) return -1;
    int16_t cur = p->firstChild;
    while (cur >= 0) {
      const riglib_json::Node &c = _nodes[cur];
      if (c.key && strcmp(c.key, key) == 0) return cur;
      cur = c.next;
    }
    return -1;
  }

  int16_t findOrCreateMember(int16_t parentIdx, const char *key) {
    if (!key) return -1;
    riglib_json::Node *p = nodeAt(parentIdx);
    if (!p) return -1;
    if (p->kind == riglib_json::KIND_NULL) {
      p->kind = riglib_json::KIND_OBJECT;
    }
    if (p->kind != riglib_json::KIND_OBJECT) return -1;
    int16_t existing = findChild(parentIdx, key);
    if (existing >= 0) return existing;
    int16_t child = allocNode(riglib_json::KIND_NULL);
    if (child < 0) return -1;
    char *kcopy = riglib_json::dupCStr(key);
    if (!kcopy) return -1;
    _nodes[child].key = kcopy;
    appendChild(parentIdx, child);
    return child;
  }

  int16_t childAtIndex(int16_t parentIdx, size_t index) const {
    const riglib_json::Node *p = nodeAt(parentIdx);
    if (!p || p->kind != riglib_json::KIND_ARRAY) return -1;
    int16_t cur = p->firstChild;
    size_t i = 0;
    while (cur >= 0) {
      if (i == index) return cur;
      cur = _nodes[cur].next;
      ++i;
    }
    return -1;
  }

  int16_t appendArrayChild(int16_t parentIdx, riglib_json::NodeKind kind) {
    riglib_json::Node *p = nodeAt(parentIdx);
    if (!p) return -1;
    if (p->kind == riglib_json::KIND_NULL) {
      p->kind = riglib_json::KIND_ARRAY;
    }
    if (p->kind != riglib_json::KIND_ARRAY) return -1;
    int16_t child = allocNode(kind);
    if (child < 0) return -1;
    appendChild(parentIdx, child);
    return child;
  }

  void appendChild(int16_t parentIdx, int16_t childIdx) {
    riglib_json::Node &p = _nodes[parentIdx];
    if (p.firstChild < 0) {
      p.firstChild = childIdx;
      p.lastChild = childIdx;
    } else {
      _nodes[p.lastChild].next = childIdx;
      p.lastChild = childIdx;
    }
  }

  size_t countChildren(int16_t idx) const {
    const riglib_json::Node *p = nodeAt(idx);
    if (!p || (p->kind != riglib_json::KIND_OBJECT && p->kind != riglib_json::KIND_ARRAY)) return 0;
    size_t n = 0;
    int16_t cur = p->firstChild;
    while (cur >= 0) {
      ++n;
      cur = _nodes[cur].next;
    }
    return n;
  }

  void setNodeNull(int16_t idx) {
    riglib_json::Node *n = nodeAt(idx);
    if (!n) return;
    clearNodeValue(*n);
    n->kind = riglib_json::KIND_NULL;
  }

  void setNodeBool(int16_t idx, bool v) {
    riglib_json::Node *n = nodeAt(idx);
    if (!n) return;
    clearNodeValue(*n);
    n->kind = riglib_json::KIND_BOOL;
    n->val.b = v;
  }

  void setNodeInt(int16_t idx, long v) {
    riglib_json::Node *n = nodeAt(idx);
    if (!n) return;
    clearNodeValue(*n);
    n->kind = riglib_json::KIND_INT;
    n->val.i = v;
  }

  void setNodeFloat(int16_t idx, double v) {
    riglib_json::Node *n = nodeAt(idx);
    if (!n) return;
    clearNodeValue(*n);
    n->kind = riglib_json::KIND_FLOAT;
    n->val.f = v;
  }

  bool setNodeString(int16_t idx, const char *s, size_t len) {
    riglib_json::Node *n = nodeAt(idx);
    if (!n) return false;
    char *copy = riglib_json::dupStr(s, len);
    if (!copy) return false;
    clearNodeValue(*n);
    n->kind = riglib_json::KIND_STRING;
    n->val.s = copy;
    return true;
  }

  void setNodeContainer(int16_t idx, riglib_json::NodeKind kind) {
    riglib_json::Node *n = nodeAt(idx);
    if (!n) return;
    clearNodeValue(*n);
    n->kind = kind;
    n->firstChild = -1;
    n->lastChild = -1;
  }

private:
  void clearNodeValue(riglib_json::Node &n) {
    if (n.kind == riglib_json::KIND_STRING && n.val.s) {
      free(n.val.s);
      n.val.s = nullptr;
    }
    n.firstChild = -1;
    n.lastChild = -1;
    n.val.i = 0;
  }

  void releaseAll() {
    if (_nodes) {
      for (uint16_t i = 0; i < _count; ++i) {
        if (_nodes[i].key) free(_nodes[i].key);
        if (_nodes[i].kind == riglib_json::KIND_STRING && _nodes[i].val.s) {
          free(_nodes[i].val.s);
        }
      }
      free(_nodes);
      _nodes = nullptr;
    }
    _count = 0;
    _cap = 0;
    _root = -1;
  }

  riglib_json::Node *_nodes = nullptr;
  uint16_t _count = 0;
  uint16_t _cap = 0;
  int16_t _root = -1;
};

template <size_t N>
class StaticJsonDocument : public JsonDocument {
public:
  StaticJsonDocument() : JsonDocument(N) {}
};

class DynamicJsonDocument : public JsonDocument {
public:
  explicit DynamicJsonDocument(size_t cap) : JsonDocument(cap) {}
};

class JsonVariant {
public:
  JsonVariant(JsonDocument *doc = nullptr, int16_t idx = -1,
              int16_t pendingParent = -1, const char *pendingKey = nullptr)
      : _doc(doc), _idx(idx), _pendingParent(pendingParent), _pendingKey(pendingKey) {}

  bool isNull() const {
    const riglib_json::Node *n = readNode();
    return !n || n->kind == riglib_json::KIND_NULL;
  }

  template <typename T> bool is() const;
  template <typename T> T as() const;
  template <typename T> T to();

  // Assignment operators (materialize pending object member lazily on write)
  JsonVariant &operator=(decltype(nullptr)) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeNull(idx);
    return *this;
  }
  JsonVariant &operator=(bool v) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeBool(idx, v);
    return *this;
  }
  JsonVariant &operator=(int v) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeInt(idx, (long)v);
    return *this;
  }
  JsonVariant &operator=(unsigned int v) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeInt(idx, (long)v);
    return *this;
  }
  JsonVariant &operator=(long v) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeInt(idx, v);
    return *this;
  }
  JsonVariant &operator=(unsigned long v) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeInt(idx, (long)v);
    return *this;
  }
  JsonVariant &operator=(float v) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeFloat(idx, (double)v);
    return *this;
  }
  JsonVariant &operator=(double v) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeFloat(idx, v);
    return *this;
  }
  JsonVariant &operator=(const char *s) {
    int16_t idx = ensureWritable();
    if (idx >= 0) {
      if (s) _doc->setNodeString(idx, s, strlen(s));
      else _doc->setNodeNull(idx);
    }
    return *this;
  }
  JsonVariant &operator=(const String &s) {
    int16_t idx = ensureWritable();
    if (idx >= 0) _doc->setNodeString(idx, s.c_str(), s.length());
    return *this;
  }

  // Nested indexing
  JsonVariant operator[](const char *key) {
    if (!_doc || !key) return JsonVariant();
    int16_t idx = resolveExisting();
    if (idx >= 0) {
      int16_t child = _doc->findChild(idx, key);
      return JsonVariant(_doc, child, idx, key);
    }
    // Materialize intermediate parent object so doc["a"]["b"] = 1 works
    idx = ensureWritable();
    if (idx < 0) return JsonVariant();
    if (_doc->nodeAt(idx)->kind == riglib_json::KIND_NULL) {
      _doc->setNodeContainer(idx, riglib_json::KIND_OBJECT);
    }
    int16_t child = _doc->findChild(idx, key);
    return JsonVariant(_doc, child, idx, key);
  }

  JsonVariant operator[](const String &key) { return (*this)[key.c_str()]; }

  JsonVariant operator[](size_t index) {
    if (!_doc) return JsonVariant();
    int16_t idx = resolveExisting();
    if (idx < 0) return JsonVariant();
    return JsonVariant(_doc, _doc->childAtIndex(idx, index));
  }

  JsonVariant operator[](int index) {
    return index < 0 ? JsonVariant() : (*this)[(size_t)index];
  }

  // Default fallback pipe operator (doc["key"] | defaultValue)
  template <typename T>
  T operator|(T defaultValue) const {
    return isNull() ? defaultValue : as<T>();
  }

  const char *operator|(const char *defaultValue) const {
    const riglib_json::Node *n = readNode();
    return (n && n->kind == riglib_json::KIND_STRING && n->val.s) ? n->val.s : defaultValue;
  }

  // Implicit conversions (defined after explicit as<T> specializations)
  inline operator bool() const;
  inline operator int() const;
  inline operator unsigned int() const;
  inline operator long() const;
  inline operator unsigned long() const;
  inline operator float() const;
  inline operator double() const;
  inline operator const char *() const;
  inline operator String() const;

  size_t size() const {
    return _doc ? _doc->countChildren(resolveExisting()) : 0;
  }

  int16_t ensureWritable() {
    if (!_doc) return -1;
    if (_idx >= 0) return _idx;
    if (_pendingKey && _pendingParent >= 0) {
      _idx = _doc->findOrCreateMember(_pendingParent, _pendingKey);
      return _idx;
    }
    return -1;
  }

  int16_t resolveExisting() const {
    if (!_doc) return -1;
    if (_idx >= 0) return _idx;
    if (_pendingKey && _pendingParent >= 0) {
      return _doc->findChild(_pendingParent, _pendingKey);
    }
    return -1;
  }

  const riglib_json::Node *readNode() const {
    return _doc ? _doc->nodeAt(resolveExisting()) : nullptr;
  }

  JsonDocument *doc() const { return _doc; }

private:
  JsonDocument *_doc;
  int16_t _idx;
  int16_t _pendingParent;
  const char *_pendingKey;
};

class JsonObject {
public:
  JsonObject(JsonDocument *doc = nullptr, int16_t idx = -1) : _doc(doc), _idx(idx) {}

  bool isNull() const {
    const riglib_json::Node *n = _doc ? _doc->nodeAt(_idx) : nullptr;
    return !n || n->kind != riglib_json::KIND_OBJECT;
  }

  size_t size() const { return _doc ? _doc->countChildren(_idx) : 0; }

  bool containsKey(const char *key) const {
    return _doc && _doc->findChild(_idx, key) >= 0;
  }

  JsonVariant operator[](const char *key) {
    if (!_doc || _idx < 0 || !key) return JsonVariant();
    int16_t child = _doc->findChild(_idx, key);
    return JsonVariant(_doc, child, _idx, key);
  }

  JsonVariant operator[](const String &key) { return (*this)[key.c_str()]; }

  JsonObject createNestedObject(const char *key) {
    if (!_doc || _idx < 0 || !key) return JsonObject();
    int16_t child = _doc->findOrCreateMember(_idx, key);
    if (child < 0) return JsonObject();
    _doc->setNodeContainer(child, riglib_json::KIND_OBJECT);
    return JsonObject(_doc, child);
  }

  inline JsonArray createNestedArray(const char *key);

  explicit operator bool() const { return !isNull(); }

private:
  JsonDocument *_doc;
  int16_t _idx;
};

class JsonArray {
public:
  JsonArray(JsonDocument *doc = nullptr, int16_t idx = -1) : _doc(doc), _idx(idx) {}

  bool isNull() const {
    const riglib_json::Node *n = _doc ? _doc->nodeAt(_idx) : nullptr;
    return !n || n->kind != riglib_json::KIND_ARRAY;
  }

  size_t size() const { return _doc ? _doc->countChildren(_idx) : 0; }

  JsonVariant operator[](size_t index) {
    if (!_doc || _idx < 0) return JsonVariant();
    return JsonVariant(_doc, _doc->childAtIndex(_idx, index));
  }

  JsonVariant operator[](int index) {
    return index < 0 ? JsonVariant() : (*this)[(size_t)index];
  }

  template <typename T>
  bool add(const T &value) {
    if (!_doc || _idx < 0) return false;
    int16_t child = _doc->appendArrayChild(_idx, riglib_json::KIND_NULL);
    if (child < 0) return false;
    JsonVariant v(_doc, child);
    v = value;
    return true;
  }

  template <typename T>
  T add();

  inline JsonObject createNestedObject();
  inline JsonArray createNestedArray();

  explicit operator bool() const { return !isNull(); }

private:
  JsonDocument *_doc;
  int16_t _idx;
};

inline JsonArray JsonObject::createNestedArray(const char *key) {
  if (!_doc || _idx < 0 || !key) return JsonArray();
  int16_t child = _doc->findOrCreateMember(_idx, key);
  if (child < 0) return JsonArray();
  _doc->setNodeContainer(child, riglib_json::KIND_ARRAY);
  return JsonArray(_doc, child);
}

template <> inline JsonObject JsonArray::add<JsonObject>() {
  if (!_doc || _idx < 0) return JsonObject();
  int16_t c = _doc->appendArrayChild(_idx, riglib_json::KIND_OBJECT);
  return JsonObject(_doc, c);
}

template <> inline JsonArray JsonArray::add<JsonArray>() {
  if (!_doc || _idx < 0) return JsonArray();
  int16_t c = _doc->appendArrayChild(_idx, riglib_json::KIND_ARRAY);
  return JsonArray(_doc, c);
}

inline JsonObject JsonArray::createNestedObject() { return add<JsonObject>(); }
inline JsonArray JsonArray::createNestedArray() { return add<JsonArray>(); }

// JsonVariant::is<T>() specializations
template <> inline bool JsonVariant::is<bool>() const {
  const riglib_json::Node *n = readNode();
  return n && n->kind == riglib_json::KIND_BOOL;
}
template <> inline bool JsonVariant::is<int>() const {
  const riglib_json::Node *n = readNode();
  return n && (n->kind == riglib_json::KIND_INT || n->kind == riglib_json::KIND_FLOAT);
}
template <> inline bool JsonVariant::is<long>() const { return is<int>(); }
template <> inline bool JsonVariant::is<float>() const { return is<int>(); }
template <> inline bool JsonVariant::is<double>() const { return is<int>(); }
template <> inline bool JsonVariant::is<const char *>() const {
  const riglib_json::Node *n = readNode();
  return n && n->kind == riglib_json::KIND_STRING;
}
template <> inline bool JsonVariant::is<String>() const { return is<const char *>(); }
template <> inline bool JsonVariant::is<JsonObject>() const {
  const riglib_json::Node *n = readNode();
  return n && n->kind == riglib_json::KIND_OBJECT;
}
template <> inline bool JsonVariant::is<JsonArray>() const {
  const riglib_json::Node *n = readNode();
  return n && n->kind == riglib_json::KIND_ARRAY;
}

// JsonVariant::as<T>() specializations
template <> inline bool JsonVariant::as<bool>() const {
  const riglib_json::Node *n = readNode();
  if (!n) return false;
  switch (n->kind) {
    case riglib_json::KIND_BOOL: return n->val.b;
    case riglib_json::KIND_INT: return n->val.i != 0;
    case riglib_json::KIND_FLOAT: return n->val.f != 0.0;
    case riglib_json::KIND_STRING: return n->val.s && n->val.s[0] != '\0';
    default: return false;
  }
}

template <> inline long JsonVariant::as<long>() const {
  const riglib_json::Node *n = readNode();
  if (!n) return 0;
  switch (n->kind) {
    case riglib_json::KIND_INT: return n->val.i;
    case riglib_json::KIND_FLOAT: return (long)n->val.f;
    case riglib_json::KIND_BOOL: return n->val.b ? 1L : 0L;
    case riglib_json::KIND_STRING: return n->val.s ? strtol(n->val.s, nullptr, 10) : 0L;
    default: return 0;
  }
}

template <> inline int JsonVariant::as<int>() const { return (int)as<long>(); }
template <> inline unsigned int JsonVariant::as<unsigned int>() const { return (unsigned int)as<long>(); }
template <> inline unsigned long JsonVariant::as<unsigned long>() const { return (unsigned long)as<long>(); }

template <> inline double JsonVariant::as<double>() const {
  const riglib_json::Node *n = readNode();
  if (!n) return 0.0;
  switch (n->kind) {
    case riglib_json::KIND_FLOAT: return n->val.f;
    case riglib_json::KIND_INT: return (double)n->val.i;
    case riglib_json::KIND_BOOL: return n->val.b ? 1.0 : 0.0;
    case riglib_json::KIND_STRING: return n->val.s ? atof(n->val.s) : 0.0;
    default: return 0.0;
  }
}

template <> inline float JsonVariant::as<float>() const { return (float)as<double>(); }

template <> inline const char *JsonVariant::as<const char *>() const {
  const riglib_json::Node *n = readNode();
  if (!n) return nullptr;
  if (n->kind == riglib_json::KIND_STRING) return n->val.s;
  return nullptr;
}

template <> inline String JsonVariant::as<String>() const {
  const riglib_json::Node *n = readNode();
  if (!n) return String();
  switch (n->kind) {
    case riglib_json::KIND_STRING: return String(n->val.s ? n->val.s : "");
    case riglib_json::KIND_INT: return String(n->val.i);
    case riglib_json::KIND_FLOAT: return String(n->val.f, 4);
    case riglib_json::KIND_BOOL: return n->val.b ? String("true") : String("false");
    default: return String();
  }
}

template <> inline JsonObject JsonVariant::as<JsonObject>() const {
  int16_t idx = resolveExisting();
  const riglib_json::Node *n = _doc ? _doc->nodeAt(idx) : nullptr;
  return (n && n->kind == riglib_json::KIND_OBJECT) ? JsonObject(_doc, idx) : JsonObject();
}

template <> inline JsonArray JsonVariant::as<JsonArray>() const {
  int16_t idx = resolveExisting();
  const riglib_json::Node *n = _doc ? _doc->nodeAt(idx) : nullptr;
  return (n && n->kind == riglib_json::KIND_ARRAY) ? JsonArray(_doc, idx) : JsonArray();
}

template <> inline JsonObject JsonVariant::to<JsonObject>() {
  int16_t idx = ensureWritable();
  if (idx < 0) return JsonObject();
  _doc->setNodeContainer(idx, riglib_json::KIND_OBJECT);
  return JsonObject(_doc, idx);
}

template <> inline JsonArray JsonVariant::to<JsonArray>() {
  int16_t idx = ensureWritable();
  if (idx < 0) return JsonArray();
  _doc->setNodeContainer(idx, riglib_json::KIND_ARRAY);
  return JsonArray(_doc, idx);
}

inline JsonVariant::operator bool() const { return as<bool>(); }
inline JsonVariant::operator int() const { return as<int>(); }
inline JsonVariant::operator unsigned int() const { return as<unsigned int>(); }
inline JsonVariant::operator long() const { return as<long>(); }
inline JsonVariant::operator unsigned long() const { return as<unsigned long>(); }
inline JsonVariant::operator float() const { return as<float>(); }
inline JsonVariant::operator double() const { return as<double>(); }
inline JsonVariant::operator const char *() const { return as<const char *>(); }
inline JsonVariant::operator String() const { return as<String>(); }

// JsonDocument inline accessors
inline JsonVariant JsonDocument::operator[](const char *key) {
  int16_t r = ensureRoot(riglib_json::KIND_OBJECT);
  int16_t child = findChild(r, key);
  return JsonVariant(this, child, r, key);
}

inline JsonVariant JsonDocument::operator[](const String &key) {
  return (*this)[key.c_str()];
}

inline JsonVariant JsonDocument::operator[](size_t index) {
  return JsonVariant(this, childAtIndex(_root, index));
}

inline JsonVariant JsonDocument::operator[](int index) {
  return index < 0 ? JsonVariant() : (*this)[(size_t)index];
}

template <> inline JsonObject JsonDocument::to<JsonObject>() {
  return JsonObject(this, resetRoot(riglib_json::KIND_OBJECT));
}

template <> inline JsonArray JsonDocument::to<JsonArray>() {
  return JsonArray(this, resetRoot(riglib_json::KIND_ARRAY));
}

template <> inline JsonObject JsonDocument::as<JsonObject>() {
  const riglib_json::Node *n = nodeAt(_root);
  return (n && n->kind == riglib_json::KIND_OBJECT) ? JsonObject(this, _root) : JsonObject();
}

template <> inline JsonArray JsonDocument::as<JsonArray>() {
  const riglib_json::Node *n = nodeAt(_root);
  return (n && n->kind == riglib_json::KIND_ARRAY) ? JsonArray(this, _root) : JsonArray();
}

inline JsonObject JsonDocument::createNestedObject(const char *key) {
  int16_t r = ensureRoot(riglib_json::KIND_OBJECT);
  return JsonObject(this, r).createNestedObject(key);
}

inline JsonArray JsonDocument::createNestedArray(const char *key) {
  int16_t r = ensureRoot(riglib_json::KIND_OBJECT);
  return JsonObject(this, r).createNestedArray(key);
}

namespace riglib_json {

class Parser {
public:
  Parser(JsonDocument &doc, const char *src, size_t len)
      : _doc(doc), _src(src), _len(len), _pos(0) {}

  DeserializationError parse() {
    _doc.clear();
    skipWs();
    if (_pos >= _len) return DeserializationError::EmptyInput;
    int16_t root = _doc.resetRoot(KIND_NULL);
    if (root < 0) return DeserializationError::NoMemory;
    DeserializationError err = parseValue(root, 0);
    if (err) {
      _doc.clear();
      return err;
    }
    skipWs();
    if (_pos < _len) {
      _doc.clear();
      return DeserializationError::InvalidInput;
    }
    return DeserializationError::Ok;
  }

private:
  static constexpr uint8_t MAX_DEPTH = 16;

  void skipWs() {
    while (_pos < _len) {
      char c = _src[_pos];
      if (c == ' ' || c == '\t' || c == '\r' || c == '\n') ++_pos;
      else break;
    }
  }

  DeserializationError parseValue(int16_t targetIdx, uint8_t depth) {
    if (depth > MAX_DEPTH) return DeserializationError::TooDeep;
    skipWs();
    if (_pos >= _len) return DeserializationError::IncompleteInput;
    char c = _src[_pos];
    if (c == '{') return parseObject(targetIdx, depth);
    if (c == '[') return parseArray(targetIdx, depth);
    if (c == '"') return parseStringValue(targetIdx);
    if (c == 't' && matchLiteral("true", 4)) {
      _doc.setNodeBool(targetIdx, true);
      return DeserializationError::Ok;
    }
    if (c == 'f' && matchLiteral("false", 5)) {
      _doc.setNodeBool(targetIdx, false);
      return DeserializationError::Ok;
    }
    if (c == 'n' && matchLiteral("null", 4)) {
      _doc.setNodeNull(targetIdx);
      return DeserializationError::Ok;
    }
    if (c == '-' || (c >= '0' && c <= '9')) return parseNumber(targetIdx);
    return DeserializationError::InvalidInput;
  }

  bool matchLiteral(const char *lit, size_t n) {
    if (_pos + n > _len) return false;
    if (memcmp(_src + _pos, lit, n) != 0) return false;
    _pos += n;
    return true;
  }

  char *parseRawString(size_t &outLen, DeserializationError &err) {
    outLen = 0;
    if (_pos >= _len || _src[_pos] != '"') {
      err = DeserializationError::InvalidInput;
      return nullptr;
    }
    ++_pos;
    size_t cap = 32;
    char *buf = (char *)malloc(cap);
    if (!buf) {
      err = DeserializationError::NoMemory;
      return nullptr;
    }
    while (_pos < _len) {
      char c = _src[_pos++];
      if (c == '"') {
        buf[outLen] = '\0';
        err = DeserializationError::Ok;
        return buf;
      }
      if (c == '\\') {
        if (_pos >= _len) {
          free(buf);
          err = DeserializationError::IncompleteInput;
          return nullptr;
        }
        char esc = _src[_pos++];
        switch (esc) {
          case '"': c = '"'; break;
          case '\\': c = '\\'; break;
          case '/': c = '/'; break;
          case 'b': c = '\b'; break;
          case 'f': c = '\f'; break;
          case 'n': c = '\n'; break;
          case 'r': c = '\r'; break;
          case 't': c = '\t'; break;
          case 'u': {
            if (_pos + 4 > _len) {
              free(buf);
              err = DeserializationError::IncompleteInput;
              return nullptr;
            }
            uint16_t cp = 0;
            for (int k = 0; k < 4; ++k) {
              char h = _src[_pos++];
              uint8_t d = 0;
              if (h >= '0' && h <= '9') d = (uint8_t)(h - '0');
              else if (h >= 'a' && h <= 'f') d = (uint8_t)(h - 'a' + 10);
              else if (h >= 'A' && h <= 'F') d = (uint8_t)(h - 'A' + 10);
              else {
                free(buf);
                err = DeserializationError::InvalidInput;
                return nullptr;
              }
              cp = (uint16_t)((cp << 4) | d);
            }
            c = cp < 0x80 ? (char)cp : '?';
            break;
          }
          default:
            free(buf);
            err = DeserializationError::InvalidInput;
            return nullptr;
        }
      }
      if (outLen + 2 >= cap) {
        cap *= 2U;
        char *grown = (char *)realloc(buf, cap);
        if (!grown) {
          free(buf);
          err = DeserializationError::NoMemory;
          return nullptr;
        }
        buf = grown;
      }
      buf[outLen++] = c;
    }
    free(buf);
    err = DeserializationError::IncompleteInput;
    return nullptr;
  }

  DeserializationError parseStringValue(int16_t targetIdx) {
    size_t len = 0;
    DeserializationError err;
    char *str = parseRawString(len, err);
    if (!str) return err;
    bool ok = _doc.setNodeString(targetIdx, str, len);
    free(str);
    return ok ? DeserializationError::Ok : DeserializationError::NoMemory;
  }

  DeserializationError parseNumber(int16_t targetIdx) {
    size_t start = _pos;
    bool isFloat = false;
    if (_pos < _len && _src[_pos] == '-') ++_pos;
    if (_pos >= _len || !isdigit((unsigned char)_src[_pos])) return DeserializationError::InvalidInput;
    while (_pos < _len && isdigit((unsigned char)_src[_pos])) ++_pos;
    if (_pos < _len && _src[_pos] == '.') {
      isFloat = true;
      ++_pos;
      if (_pos >= _len || !isdigit((unsigned char)_src[_pos])) return DeserializationError::InvalidInput;
      while (_pos < _len && isdigit((unsigned char)_src[_pos])) ++_pos;
    }
    if (_pos < _len && (_src[_pos] == 'e' || _src[_pos] == 'E')) {
      isFloat = true;
      ++_pos;
      if (_pos < _len && (_src[_pos] == '+' || _src[_pos] == '-')) ++_pos;
      if (_pos >= _len || !isdigit((unsigned char)_src[_pos])) return DeserializationError::InvalidInput;
      while (_pos < _len && isdigit((unsigned char)_src[_pos])) ++_pos;
    }
    size_t n = _pos - start;
    char tmp[36];
    if (n >= sizeof(tmp)) return DeserializationError::InvalidInput;
    memcpy(tmp, _src + start, n);
    tmp[n] = '\0';
    if (isFloat) {
      _doc.setNodeFloat(targetIdx, atof(tmp));
    } else {
      _doc.setNodeInt(targetIdx, strtol(tmp, nullptr, 10));
    }
    return DeserializationError::Ok;
  }

  DeserializationError parseObject(int16_t targetIdx, uint8_t depth) {
    ++_pos; // skip '{'
    _doc.setNodeContainer(targetIdx, KIND_OBJECT);
    skipWs();
    if (_pos < _len && _src[_pos] == '}') {
      ++_pos;
      return DeserializationError::Ok;
    }
    while (_pos < _len) {
      skipWs();
      size_t klen = 0;
      DeserializationError err;
      char *key = parseRawString(klen, err);
      if (!key) return err;
      skipWs();
      if (_pos >= _len || _src[_pos] != ':') {
        free(key);
        return _pos >= _len ? DeserializationError::IncompleteInput : DeserializationError::InvalidInput;
      }
      ++_pos;
      int16_t child = _doc.findOrCreateMember(targetIdx, key);
      free(key);
      if (child < 0) return DeserializationError::NoMemory;
      err = parseValue(child, (uint8_t)(depth + 1U));
      if (err) return err;
      skipWs();
      if (_pos >= _len) return DeserializationError::IncompleteInput;
      if (_src[_pos] == ',') {
        ++_pos;
        continue;
      }
      if (_src[_pos] == '}') {
        ++_pos;
        return DeserializationError::Ok;
      }
      return DeserializationError::InvalidInput;
    }
    return DeserializationError::IncompleteInput;
  }

  DeserializationError parseArray(int16_t targetIdx, uint8_t depth) {
    ++_pos; // skip '['
    _doc.setNodeContainer(targetIdx, KIND_ARRAY);
    skipWs();
    if (_pos < _len && _src[_pos] == ']') {
      ++_pos;
      return DeserializationError::Ok;
    }
    while (_pos < _len) {
      int16_t child = _doc.appendArrayChild(targetIdx, KIND_NULL);
      if (child < 0) return DeserializationError::NoMemory;
      DeserializationError err = parseValue(child, (uint8_t)(depth + 1U));
      if (err) return err;
      skipWs();
      if (_pos >= _len) return DeserializationError::IncompleteInput;
      if (_src[_pos] == ',') {
        ++_pos;
        continue;
      }
      if (_src[_pos] == ']') {
        ++_pos;
        return DeserializationError::Ok;
      }
      return DeserializationError::InvalidInput;
    }
    return DeserializationError::IncompleteInput;
  }

  JsonDocument &_doc;
  const char *_src;
  size_t _len;
  size_t _pos;
};

struct WriterSink {
  virtual void writeChar(char c) = 0;
  void writeStr(const char *s) {
    if (!s) return;
    while (*s) writeChar(*s++);
  }
  size_t written = 0;
};

struct StringSink : WriterSink {
  String &out;
  explicit StringSink(String &s) : out(s) {}
  void writeChar(char c) override {
    out += c;
    ++written;
  }
};

struct PrintSink : WriterSink {
  Print &out;
  explicit PrintSink(Print &p) : out(p) {}
  void writeChar(char c) override {
    out.write((uint8_t)c);
    ++written;
  }
};

struct BufferSink : WriterSink {
  char *buf;
  size_t cap;
  BufferSink(char *b, size_t c) : buf(b), cap(c) {}
  void writeChar(char c) override {
    if (buf && cap > 0 && written + 1 < cap) {
      buf[written] = c;
    }
    ++written;
  }
  void finish() {
    if (buf && cap > 0) {
      buf[written < cap ? written : (cap - 1U)] = '\0';
    }
  }
};

struct MeasureSink : WriterSink {
  void writeChar(char) override { ++written; }
};

inline void writeEscapedString(WriterSink &sink, const char *s) {
  sink.writeChar('"');
  if (s) {
    while (*s) {
      char c = *s++;
      switch (c) {
        case '"': sink.writeStr("\\\""); break;
        case '\\': sink.writeStr("\\\\"); break;
        case '\b': sink.writeStr("\\b"); break;
        case '\f': sink.writeStr("\\f"); break;
        case '\n': sink.writeStr("\\n"); break;
        case '\r': sink.writeStr("\\r"); break;
        case '\t': sink.writeStr("\\t"); break;
        default: sink.writeChar(c); break;
      }
    }
  }
  sink.writeChar('"');
}

inline void writeIndent(WriterSink &sink, uint8_t depth) {
  for (uint8_t i = 0; i < depth; ++i) sink.writeStr("  ");
}

inline void serializeNode(const JsonDocument &doc, int16_t idx, WriterSink &sink,
                          bool pretty, uint8_t depth) {
  const Node *n = doc.nodeAt(idx);
  if (!n) {
    sink.writeStr("null");
    return;
  }
  switch (n->kind) {
    case KIND_NULL:
      sink.writeStr("null");
      break;
    case KIND_BOOL:
      sink.writeStr(n->val.b ? "true" : "false");
      break;
    case KIND_INT: {
      char buf[24];
      snprintf(buf, sizeof(buf), "%ld", n->val.i);
      sink.writeStr(buf);
      break;
    }
    case KIND_FLOAT: {
      if (isnan(n->val.f) || isinf(n->val.f)) {
        sink.writeStr("null");
      } else {
        char buf[32];
#if defined(__AVR__)
        dtostrf(n->val.f, 1, 4, buf);
#else
        snprintf(buf, sizeof(buf), "%.4f", n->val.f);
#endif
        // Trim trailing zeros after decimal point for compact output
        char *dot = strchr(buf, '.');
        if (dot) {
          char *end = buf + strlen(buf) - 1;
          while (end > dot && *end == '0') *end-- = '\0';
          if (end == dot) *end = '\0';
        }
        char *p = buf;
        while (*p == ' ') ++p;
        sink.writeStr(p);
      }
      break;
    }
    case KIND_STRING:
      writeEscapedString(sink, n->val.s);
      break;
    case KIND_OBJECT: {
      sink.writeChar('{');
      int16_t cur = n->firstChild;
      bool first = true;
      while (cur >= 0) {
        const Node *c = doc.nodeAt(cur);
        if (!first) sink.writeChar(',');
        if (pretty) {
          sink.writeChar('\n');
          writeIndent(sink, (uint8_t)(depth + 1U));
        }
        writeEscapedString(sink, c->key ? c->key : "");
        sink.writeStr(pretty ? ": " : ":");
        serializeNode(doc, cur, sink, pretty, (uint8_t)(depth + 1U));
        first = false;
        cur = c->next;
      }
      if (pretty && !first) {
        sink.writeChar('\n');
        writeIndent(sink, depth);
      }
      sink.writeChar('}');
      break;
    }
    case KIND_ARRAY: {
      sink.writeChar('[');
      int16_t cur = n->firstChild;
      bool first = true;
      while (cur >= 0) {
        const Node *c = doc.nodeAt(cur);
        if (!first) sink.writeChar(',');
        if (pretty) {
          sink.writeChar('\n');
          writeIndent(sink, (uint8_t)(depth + 1U));
        }
        serializeNode(doc, cur, sink, pretty, (uint8_t)(depth + 1U));
        first = false;
        cur = c->next;
      }
      if (pretty && !first) {
        sink.writeChar('\n');
        writeIndent(sink, depth);
      }
      sink.writeChar(']');
      break;
    }
  }
}

} // namespace riglib_json

inline DeserializationError deserializeJson(JsonDocument &doc, const char *input) {
  if (!input) return DeserializationError::EmptyInput;
  riglib_json::Parser p(doc, input, strlen(input));
  return p.parse();
}

inline DeserializationError deserializeJson(JsonDocument &doc, const char *input, size_t len) {
  if (!input || len == 0) return DeserializationError::EmptyInput;
  riglib_json::Parser p(doc, input, len);
  return p.parse();
}

inline DeserializationError deserializeJson(JsonDocument &doc, const String &input) {
  riglib_json::Parser p(doc, input.c_str(), input.length());
  return p.parse();
}

inline DeserializationError deserializeJson(JsonDocument &doc, Stream &stream) {
  String buf = stream.readString();
  return deserializeJson(doc, buf);
}

inline size_t serializeJson(const JsonDocument &doc, String &output) {
  riglib_json::StringSink sink(output);
  riglib_json::serializeNode(doc, doc.rootIndex(), sink, false, 0);
  return sink.written;
}

inline size_t serializeJson(const JsonDocument &doc, Print &output) {
  riglib_json::PrintSink sink(output);
  riglib_json::serializeNode(doc, doc.rootIndex(), sink, false, 0);
  return sink.written;
}

inline size_t serializeJson(const JsonDocument &doc, char *output, size_t outputSize) {
  riglib_json::BufferSink sink(output, outputSize);
  riglib_json::serializeNode(doc, doc.rootIndex(), sink, false, 0);
  sink.finish();
  return sink.written;
}

inline size_t serializeJsonPretty(const JsonDocument &doc, String &output) {
  riglib_json::StringSink sink(output);
  riglib_json::serializeNode(doc, doc.rootIndex(), sink, true, 0);
  return sink.written;
}

inline size_t serializeJsonPretty(const JsonDocument &doc, Print &output) {
  riglib_json::PrintSink sink(output);
  riglib_json::serializeNode(doc, doc.rootIndex(), sink, true, 0);
  return sink.written;
}

inline size_t measureJson(const JsonDocument &doc) {
  riglib_json::MeasureSink sink;
  riglib_json::serializeNode(doc, doc.rootIndex(), sink, false, 0);
  return sink.written;
}
