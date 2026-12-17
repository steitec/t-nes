// t-NES: UTF-8 text for the 40-column screens (GPL-3.0)
#include "TextFit.h"

// length of the sequence starting at s[i], 0 if broken
static size_t seqLen(const std::string &s, size_t i, uint32_t &cp) {
  uint8_t c = (uint8_t)s[i];
  size_t n;
  if (c < 0x80) {
    cp = c;
    return 1;
  } else if ((c & 0xE0) == 0xC0) {
    cp = c & 0x1F;
    n = 2;
  } else if ((c & 0xF0) == 0xE0) {
    cp = c & 0x0F;
    n = 3;
  } else if ((c & 0xF8) == 0xF0) {
    cp = c & 0x07;
    n = 4;
  } else {
    return 0;
  }
  if (i + n > s.size()) {
    return 0;
  }
  for (size_t k = 1; k < n; k++) {
    uint8_t cc = (uint8_t)s[i + k];
    if ((cc & 0xC0) != 0x80) {
      return 0;
    }
    cp = (cp << 6) | (cc & 0x3F);
  }
  return n;
}

std::vector<uint32_t> utf8Decode(const std::string &utf8) {
  std::vector<uint32_t> out;
  for (size_t i = 0; i < utf8.size();) {
    uint32_t cp;
    size_t n = seqLen(utf8, i, cp);
    if (n == 0) {
      out.push_back('?');
      i++;
    } else {
      out.push_back(cp);
      i += n;
    }
  }
  return out;
}

size_t utf8Columns(const std::string &utf8) { return utf8Decode(utf8).size(); }

std::string fitText(const std::string &utf8, size_t maxCols) {
  if (utf8Columns(utf8) <= maxCols) {
    return utf8;
  }
  if (maxCols == 0) {
    return "";
  }
  // keep maxCols - 1 code points (as bytes), then "…"
  size_t i = 0, cols = 0;
  while (i < utf8.size() && cols < maxCols - 1) {
    uint32_t cp;
    size_t n = seqLen(utf8, i, cp);
    i += n ? n : 1;
    cols++;
  }
  return utf8.substr(0, i) + "\xE2\x80\xA6";
}

std::vector<std::string> wrapText(const std::string &utf8, size_t maxCols) {
  std::vector<std::string> lines;
  std::string line, word;
  size_t lineCols = 0, wordCols = 0;
  auto flushWord = [&]() {
    if (wordCols == 0) {
      return;
    }
    if (lineCols > 0 && lineCols + 1 + wordCols > maxCols) {
      lines.push_back(line);
      line.clear();
      lineCols = 0;
    }
    if (lineCols > 0) {
      line += ' ';
      lineCols++;
    }
    line += word;
    lineCols += wordCols;
    word.clear();
    wordCols = 0;
  };
  for (size_t i = 0; i < utf8.size();) {
    size_t len = 1;
    unsigned char c = utf8[i];
    if (c >= 0xF0) len = 4;
    else if (c >= 0xE0) len = 3;
    else if (c >= 0xC0) len = 2;
    std::string cp = utf8.substr(i, len);
    i += len;
    if (cp == " ") {
      flushWord();
      continue;
    }
    if (wordCols == maxCols) { // hard split of a too long word
      if (lineCols > 0) {
        lines.push_back(line);
        line.clear();
        lineCols = 0;
      }
      lines.push_back(word);
      word.clear();
      wordCols = 0;
    }
    word += cp;
    wordCols++;
  }
  flushWord();
  if (lineCols > 0) {
    lines.push_back(line);
  }
  return lines;
}
