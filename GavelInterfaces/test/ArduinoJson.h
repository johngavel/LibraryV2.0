#ifndef __GAVEL_INTERFACES_TEST_ARDUINOJSON_H
#define __GAVEL_INTERFACES_TEST_ARDUINOJSON_H

#include "Arduino.h"

#include <cstring>
#include <map>
#include <string>
#include <vector>

struct DeserializationError {
  bool err = false;
  explicit operator bool() const { return err; }
};

class JsonObject;
class JsonArray;

struct JsonValue {
  enum Type { NONE, INT, BOOL, STR, OBJ, ARR } type = NONE;
  long num = 0;
  bool b = false;
  std::string str;
  std::map<std::string, JsonValue> obj;
  std::vector<JsonValue> arr;

  JsonValue& operator=(int v) {
    type = INT;
    num = v;
    return *this;
  }
  JsonValue& operator=(unsigned int v) {
    type = INT;
    num = v;
    return *this;
  }
  JsonValue& operator=(unsigned short v) {
    type = INT;
    num = v;
    return *this;
  }
  JsonValue& operator=(long v) {
    type = INT;
    num = v;
    return *this;
  }
  JsonValue& operator=(unsigned long v) {
    type = INT;
    num = static_cast<long>(v);
    return *this;
  }
  JsonValue& operator=(bool v) {
    type = BOOL;
    b = v;
    return *this;
  }
  JsonValue& operator=(const char* v) {
    type = STR;
    str = v ? v : "";
    return *this;
  }

  JsonValue& operator[](const char* key) {
    if (type == NONE) type = OBJ;
    return obj[key ? key : ""];
  }

  template <typename T> T to();

  operator int() const { return static_cast<int>(num); }
  operator bool() const { return type == BOOL ? b : (num != 0); }
  operator const char*() const { return str.c_str(); }
};

class JsonObject {
public:
  JsonObject(JsonValue* v) : val_(v) {
    if (val_) val_->type = JsonValue::OBJ;
  }
  JsonValue& operator[](const char* key) { return (*val_)[key]; }

private:
  JsonValue* val_;
};

class JsonArray {
public:
  JsonArray(JsonValue* v) : val_(v) {
    if (val_) val_->type = JsonValue::ARR;
  }
  template <typename T> T add();
  size_t size() const { return val_ ? val_->arr.size() : 0; }

private:
  JsonValue* val_;
};

template <> inline JsonArray JsonValue::to<JsonArray>() {
  type = ARR;
  arr.clear();
  return JsonArray(this);
}

template <> inline JsonObject JsonValue::to<JsonObject>() {
  type = OBJ;
  obj.clear();
  return JsonObject(this);
}

template <> inline JsonObject JsonArray::add<JsonObject>() {
  val_->arr.emplace_back();
  return JsonObject(&val_->arr.back());
}

class JsonDocument {
public:
  JsonValue root;
  JsonValue& operator[](const char* key) { return root[key]; }
};

inline std::string serializeValue(const JsonValue& v) {
  switch (v.type) {
  case JsonValue::INT: return std::to_string(v.num);
  case JsonValue::BOOL: return v.b ? "true" : "false";
  case JsonValue::STR: return "\"" + v.str + "\"";
  case JsonValue::OBJ: {
    std::string s = "{";
    bool first = true;
    for (const auto& kv : v.obj) {
      if (!first) s += ",";
      first = false;
      s += "\"" + kv.first + "\":" + serializeValue(kv.second);
    }
    return s + "}";
  }
  case JsonValue::ARR: {
    std::string s = "[";
    for (size_t i = 0; i < v.arr.size(); ++i) {
      if (i > 0) s += ",";
      s += serializeValue(v.arr[i]);
    }
    return s + "]";
  }
  default: return "null";
  }
}

inline size_t serializeJson(const JsonDocument& doc, char* buf, size_t len) {
  std::string s = serializeValue(doc.root);
  if (!buf || len == 0) return 0;
  size_t n = (s.size() < len - 1) ? s.size() : (len - 1);
  std::memcpy(buf, s.data(), n);
  buf[n] = '\0';
  return n;
}

inline size_t serializeJson(const JsonDocument& doc, Stream& stream) {
  std::string s = serializeValue(doc.root);
  return stream.write(reinterpret_cast<const uint8_t*>(s.data()), s.size());
}

inline DeserializationError deserializeJson(JsonDocument& doc, const char* input) {
  if (!input || input[0] != '{') return DeserializationError{true};
  doc.root = JsonValue();
  doc.root.type = JsonValue::OBJ;
  // Minimal key-value check for {"ok":true} or {"val":123}
  std::string s(input);
  if (s.find("\"ok\":true") != std::string::npos) doc.root["ok"] = true;
  if (s.find("\"val\":42") != std::string::npos) doc.root["val"] = 42;
  return DeserializationError{false};
}

inline DeserializationError deserializeJson(JsonDocument& doc, const char* input, size_t length) {
  if (!input || length == 0) return DeserializationError{true};
  std::string s(input, strnlen(input, length));
  return deserializeJson(doc, s.c_str());
}

inline DeserializationError deserializeJson(JsonDocument& doc, Stream& stream) {
  char buf[256];
  size_t i = 0;
  while (stream.available() > 0 && i < sizeof(buf) - 1) {
    int c = stream.read();
    if (c < 0) break;
    buf[i++] = static_cast<char>(c);
  }
  buf[i] = '\0';
  return deserializeJson(doc, buf);
}

#endif // __GAVEL_INTERFACES_TEST_ARDUINOJSON_H
