#include "EpdFontFamily.h"

const EpdFont* EpdFontFamily::fontInTier(const StyleSet& tier, const Style style) {
  const bool hasBold = (style & BOLD) != 0;
  const bool hasItalic = (style & ITALIC) != 0;

  if (hasBold && hasItalic) {
    if (tier.boldItalic) return tier.boldItalic;
    if (tier.bold) return tier.bold;
    if (tier.italic) return tier.italic;
  } else if (hasBold && tier.bold) {
    return tier.bold;
  } else if (hasItalic && tier.italic) {
    return tier.italic;
  }

  return tier.regular;
}

bool EpdFontFamily::tierLacksStyle(const StyleSet& tier, const Style style) {
  const bool hasBold = (style & BOLD) != 0;
  const bool hasItalic = (style & ITALIC) != 0;
  if (hasBold && hasItalic) return tier.boldItalic == nullptr && tier.bold == nullptr;
  if (hasBold) return tier.bold == nullptr;
  if (hasItalic) return tier.italic == nullptr;
  return tier.regular == nullptr;
}

EpdFontFamily& EpdFontFamily::addFallback(const StyleSet& tier) {
  if (tierCount_ < MAX_TIERS) {
    tiers_[tierCount_++] = tier;
  }
  return *this;
}

void EpdFontFamily::clearFallbacks() { tierCount_ = 1; }

void EpdFontFamily::getTextDimensions(const char* string, int* w, int* h, const Style style) const {
  // Use primary tier for line metrics — fallback glyphs only contribute advance, not height.
  fontInTier(tiers_[0], style)->getTextDimensions(string, w, h);
}

const EpdFontData* EpdFontFamily::getData(const Style style) const { return fontInTier(tiers_[0], style)->data; }

const EpdGlyph* EpdFontFamily::getGlyph(const uint32_t cp, const Style style) const {
  return resolveGlyph(cp, style).glyph;
}

EpdFontFamily::ResolvedGlyph EpdFontFamily::resolveGlyph(const uint32_t cp, const Style style) const {
  // Walk tiers and use tryGetGlyph (strict miss = nullptr) so we actually fall through to
  // the next tier when the current tier lacks the codepoint. getGlyph would have returned
  // REPLACEMENT_GLYPH instead of nullptr, masking misses.
  for (uint8_t i = 0; i < tierCount_; i++) {
    const StyleSet& tier = tiers_[i];
    const EpdFont* font = fontInTier(tier, style);
    if (!font) continue;

    const EpdGlyph* glyph = font->tryGetGlyph(cp);
    if (glyph) {
      const bool synthetic = (style & BOLD) != 0 && tierLacksStyle(tier, style);
      return {glyph, font->data, synthetic};
    }
  }

  // All tiers miss — return primary's REPLACEMENT_GLYPH (tofu) so something visible renders.
  const EpdFont* primary = fontInTier(tiers_[0], style);
  if (primary) {
    return {primary->getGlyph(cp), primary->data, false};
  }
  return {nullptr, nullptr, false};
}

int8_t EpdFontFamily::getKerning(const uint32_t leftCp, const uint32_t rightCp, const Style style) const {
  // Only kern within the primary tier — cross-tier kerning is undefined.
  const EpdFont* font = fontInTier(tiers_[0], style);
  if (!font) return 0;
  if (!font->getGlyph(leftCp) || !font->getGlyph(rightCp)) return 0;
  return font->getKerning(leftCp, rightCp);
}

uint32_t EpdFontFamily::applyLigatures(const uint32_t cp, const char*& text, const Style style) const {
  // Ligatures only from the primary tier — fallback fonts shouldn't influence Latin ligatures.
  return fontInTier(tiers_[0], style)->applyLigatures(cp, text);
}

bool EpdFontFamily::needsSyntheticBold(const Style style) const {
  if ((style & BOLD) == 0) return false;
  return tierLacksStyle(tiers_[0], style);
}
