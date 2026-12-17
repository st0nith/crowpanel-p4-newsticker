#pragma once
#include <string>
#include <functional>
#include <cstdlib>
#include <cctype>

// Bounded streaming parser for UTF-8 RSS/RDF items and Atom entries.
// Never expands DTDs or external entities. Only direct child titles are used.
class FeedParser {
  std::string token, title, tail;
  int mode = 0, depth = 0, itemDepth = -1, titleDepth = -1;
  char quote = 0;
  std::function<void(const std::string&)> emit;
  void append(char c) { if (titleDepth >= 0 && title.size() < 2048) title += c; }
  static std::string local(std::string s) {
    auto p = s.find(':'); return p == std::string::npos ? s : s.substr(p + 1);
  }
  void tag() {
    if (token.empty() || token[0] == '?' || token[0] == '!') return;
    bool closing = token[0] == '/', empty = token.back() == '/';
    size_t start = closing ? 1 : 0;
    auto end = token.find_first_of(" \t\r\n/", start);
    std::string name = local(token.substr(start, end - start));
    if (closing) {
      if (depth == titleDepth && name == "title") {
        auto text = decode(title);
        if (!text.empty()) emit(text);
        titleDepth = -1; title.clear();
      }
      if (depth == itemDepth) { itemDepth = -1; titleDepth = -1; }
      if (depth > 0) --depth;
    } else {
      ++depth;
      if ((name == "item" || name == "entry") && itemDepth < 0) itemDepth = depth;
      else if (name == "title" && itemDepth >= 0 && depth == itemDepth + 1) {
        titleDepth = depth; title.clear();
      }
      if (empty) {
        if (depth == titleDepth) titleDepth = -1;
        if (depth == itemDepth) itemDepth = -1;
        --depth;
      }
    }
  }
public:
  explicit FeedParser(std::function<void(const std::string&)> callback) : emit(callback) {}
  static std::string decode(const std::string& input) {
    std::string out;
    for (size_t i = 0; i < input.size(); ++i) {
      if (input[i] != '&') { out += input[i]; continue; }
      auto e = input.find(';', i + 1);
      if (e == std::string::npos || e - i > 14) { out += '&'; continue; }
      std::string entity = input.substr(i + 1, e - i - 1), replacement;
      if (entity == "amp") replacement = "&";
      else if (entity == "lt") replacement = "<";
      else if (entity == "gt") replacement = ">";
      else if (entity == "quot") replacement = "\"";
      else if (entity == "apos") replacement = "'";
      else if (entity == "nbsp") replacement = " ";
      else if (!entity.empty() && entity[0] == '#') {
        bool hex = entity.size() > 1 && (entity[1] == 'x' || entity[1] == 'X');
        const char* begin = entity.c_str() + (hex ? 2 : 1); char* stop;
        unsigned long c = strtoul(begin, &stop, hex ? 16 : 10);
        if (stop != begin && *stop == 0 && c > 0 && c <= 0x10ffff && !(c >= 0xd800 && c <= 0xdfff)) {
          if (c < 0x80) replacement += char(c);
          else if (c < 0x800) { replacement += char(0xc0 | c >> 6); replacement += char(0x80 | (c & 63)); }
          else if (c < 0x10000) { replacement += char(0xe0 | c >> 12); replacement += char(0x80 | ((c >> 6) & 63)); replacement += char(0x80 | (c & 63)); }
          else { replacement += char(0xf0 | c >> 18); replacement += char(0x80 | ((c >> 12) & 63)); replacement += char(0x80 | ((c >> 6) & 63)); replacement += char(0x80 | (c & 63)); }
        }
      }
      if (replacement.empty()) out += input.substr(i, e - i + 1); else out += replacement;
      i = e;
    }
    // Atom HTML titles and escaped markup: keep readable text only.
    std::string clean; bool space = true;
    for (size_t i = 0; i < out.size(); ++i) {
      unsigned char c = out[i];
      if (c == '<' && i + 1 < out.size() &&
          (std::isalpha(static_cast<unsigned char>(out[i+1])) || out[i+1] == '/')) {
        auto end = out.find('>', i + 1);
        if (end != std::string::npos) { i = end; continue; }
      }
      if (c <= 32) { if (!space) clean += ' '; space = true; }
      else { clean += char(c); space = false; }
    }
    if (!clean.empty() && clean.back() == ' ') clean.pop_back();
    return clean;
  }
  void put(char c) {
    if (mode == 0) {
      if (c == '<') { mode = 1; token.clear(); quote = 0; }
      else append(c);
    } else if (mode == 1) {
      if (token == "![CDATA" && c == '[') { mode = 2; tail.clear(); return; }
      if (token == "!--") { mode = 3; tail.clear(); }
      if (mode == 3) { put(c); return; }
      if (quote) { if (c == quote) quote = 0; }
      else if (c == '\'' || c == '"') quote = c;
      else if (c == '>') { tag(); mode = 0; return; }
      if (token.size() < 512) token += c;
    } else {
      tail += c;
      const std::string ending = mode == 2 ? "]]>" : "-->";
      if (tail == ending) { mode = 0; tail.clear(); return; }
      if (tail.size() >= 3) { if (mode == 2) append(tail[0]); tail.erase(0, 1); }
    }
  }
};
