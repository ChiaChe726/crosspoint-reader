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
  enum Style : uint8_t { REGULAR = 0, BOLD = 1, ITALIC = 2, BOLD_ITALIC = 3, UNDERLINE = 4 };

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
