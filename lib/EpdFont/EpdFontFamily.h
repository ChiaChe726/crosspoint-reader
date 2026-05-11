#pragma once
#include <array>
#include <cstdint>

#include "EpdFont.h"

struct StyleSet {
  const EpdFont* regular = nullptr;
  const EpdFont* bold = nullptr;
  const EpdFont* italic = nullptr;
  const EpdFont* boldItalic = nullptr;
};

class EpdFontFamily {
 public:
  // Bitmask of text style flags carried per-word through layout and serialized in page cache.
  // Bits 0-1 select the font variant (BOLD/ITALIC); bits 2-5 are decoration/positioning overlays
  // applied at render time without changing the underlying font. getFont() ignores all bits
  // above bit 1 so decorations compose freely with bold/italic (e.g. BOLD | UNDERLINE | SUP).
  enum Style : uint8_t {
    REGULAR = 0,
    BOLD = 1,
    ITALIC = 2,
    BOLD_ITALIC = 3,
    UNDERLINE = 4,      // drawn as a line below baseline by TextBlock::render()
    STRIKETHROUGH = 8,  // drawn as a line through midline by TextBlock::render()
    SUP = 16,           // superscript: glyph scaled 50%, raised ~40% of ascender
    SUB = 32,           // subscript: glyph scaled 50%, lowered ~25% of ascender
  };

  static constexpr uint8_t MAX_TIERS = 4;

  struct ResolvedGlyph {
    const EpdGlyph* glyph;
    const EpdFontData* data;
    bool syntheticBold;
  };

  explicit EpdFontFamily(const EpdFont* regular, const EpdFont* bold = nullptr, const EpdFont* italic = nullptr,
                         const EpdFont* boldItalic = nullptr)
      : tierCount_(1) {
    tiers_[0] = StyleSet{regular, bold, italic, boldItalic};
  }
  ~EpdFontFamily() = default;

  EpdFontFamily& addFallback(const StyleSet& tier);
  void clearFallbacks();
  uint8_t tierCount() const { return tierCount_; }

  void getTextDimensions(const char* string, int* w, int* h, Style style = REGULAR) const;
  const EpdFontData* getData(Style style = REGULAR) const;
  const EpdGlyph* getGlyph(uint32_t cp, Style style = REGULAR) const;
  ResolvedGlyph resolveGlyph(uint32_t cp, Style style = REGULAR) const;
  int8_t getKerning(uint32_t leftCp, uint32_t rightCp, Style style = REGULAR) const;
  uint32_t applyLigatures(uint32_t cp, const char*& text, Style style = REGULAR) const;
  bool needsSyntheticBold(Style style) const;

 private:
  std::array<StyleSet, MAX_TIERS> tiers_{};
  uint8_t tierCount_ = 1;

  static const EpdFont* fontInTier(const StyleSet& tier, Style style);
  static bool tierLacksStyle(const StyleSet& tier, Style style);
};
