#include "StringUtils.h"

#include <Utf8.h>

namespace StringUtils {
namespace {

bool isUnsupportedUiCodepoint(uint32_t /*cp*/) {
  // With the EpdFontFamily fallback chain, codepoints outside the primary UI font
  // are picked up from the SD CJK fallback tier at render time. The previous
  // hardcoded CJK/kana/hangul whitelist no longer applies. Missing glyphs degrade
  // gracefully (logged then skipped) without needing pre-filtering at the string
  // layer.
  return false;
}

std::string trimAsciiSpacesAndDots(std::string text) {
  const auto start = text.find_first_not_of(" .");
  if (start == std::string::npos) {
    return "";
  }
  const auto end = text.find_last_not_of(" .");
  return text.substr(start, end - start + 1);
}

std::string asciiOnly(std::string text) {
  std::string result;
  result.reserve(text.size());
  for (char ch : text) {
    const auto c = static_cast<unsigned char>(ch);
    if (c >= 32 && c < 127) {
      result += static_cast<char>(c);
    }
  }
  return trimAsciiSpacesAndDots(result);
}

}  // namespace

std::string sanitizeFilename(const std::string& name, size_t maxBytes) {
  std::string result;
  result.reserve(std::min(name.size(), maxBytes));

  const auto* text = reinterpret_cast<const unsigned char*>(name.c_str());

  // Skip leading spaces and dots so they don't consume the byte budget
  while (*text == ' ' || *text == '.') {
    text++;
  }

  // Process full UTF-8 codepoints to avoid trimming in the middle of a multibyte sequence
  while (*text != 0) {
    const auto* cpStart = text;
    uint32_t cp = utf8NextCodepoint(&text);

    if (cp == '/' || cp == '\\' || cp == ':' || cp == '*' || cp == '?' || cp == '"' || cp == '<' || cp == '>' ||
        cp == '|') {
      // Replace illegal and control characters with '_'
      if (result.length() + 1 > maxBytes) break;
      result += '_';
    } else if (cp >= 128 || (cp >= 32 && cp < 127)) {
      const size_t cpBytes = text - cpStart;
      if (result.length() + cpBytes > maxBytes) break;
      result.append(reinterpret_cast<const char*>(cpStart), cpBytes);
    }
  }

  // Trim trailing spaces and dots
  size_t end = result.find_last_not_of(" .");
  if (end != std::string::npos) {
    result.resize(end + 1);
  } else {
    result.clear();
  }

  return result.empty() ? "book" : result;
}

bool hasUnsupportedUiCodepoint(const std::string& text) {
  const auto* cursor = reinterpret_cast<const unsigned char*>(text.c_str());
  while (*cursor != 0) {
    const uint32_t cp = utf8NextCodepoint(&cursor);
    if (isUnsupportedUiCodepoint(cp)) {
      return true;
    }
  }
  return false;
}

std::string basenameWithoutExtension(const std::string& path) {
  const auto slash = path.find_last_of("/\\");
  const size_t start = (slash == std::string::npos) ? 0 : slash + 1;
  std::string name = path.substr(start);
  const auto dot = name.find_last_of('.');
  if (dot != std::string::npos && dot > 0) {
    name.resize(dot);
  }
  name = trimAsciiSpacesAndDots(name);
  return name.empty() ? "Book" : name;
}

std::string uiSafeBookTitle(const std::string& title, const std::string& path) {
  if (!title.empty() && !hasUnsupportedUiCodepoint(title)) {
    return title;
  }

  const std::string filename = basenameWithoutExtension(path);
  if (!filename.empty() && !hasUnsupportedUiCodepoint(filename)) {
    return filename;
  }

  const std::string ascii = asciiOnly(filename);
  return ascii.empty() ? "Book" : ascii;
}

std::string uiSafeAuthor(const std::string& author) {
  return hasUnsupportedUiCodepoint(author) ? std::string{} : author;
}

std::string uiSafeLabelOrFallback(const std::string& label, const std::string& fallback) {
  if (!label.empty() && !hasUnsupportedUiCodepoint(label)) {
    return label;
  }
  return fallback;
}

}  // namespace StringUtils
