// Copyright 2015 The Chromium Authors
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "third_party/blink/renderer/core/css/parser/css_at_rule_id.h"

#include <algorithm>
#include <iterator>
#include <optional>
#include <string_view>

#include "base/containers/span.h"
#include "third_party/blink/renderer/core/css/parser/css_parser_context.h"
#include "third_party/blink/renderer/core/frame/web_feature.h"
#include "third_party/blink/renderer/platform/instrumentation/use_counter.h"
#include "third_party/blink/renderer/platform/runtime_enabled_features.h"

namespace blink {

namespace {

// Metadata for at-rules. Sorted by name for binary search.
struct AtRuleEntry {
  const char* name;
  CSSAtRuleID id;
  WebFeature feature;
};

// clang-format off
constexpr AtRuleEntry kAtRuleEntries[] = {
    {"-webkit-keyframes", CSSAtRuleID::kCSSAtRuleWebkitKeyframes, WebFeature::kCSSAtRuleWebkitKeyframes},
    {"annotation", CSSAtRuleID::kCSSAtRuleAnnotation, WebFeature::kCSSAtRuleAnnotation},
    {"bottom-center", CSSAtRuleID::kCSSAtRuleBottomCenter, WebFeature::kCSSAtRulePageMargin},
    {"bottom-left", CSSAtRuleID::kCSSAtRuleBottomLeft, WebFeature::kCSSAtRulePageMargin},
    {"bottom-left-corner", CSSAtRuleID::kCSSAtRuleBottomLeftCorner, WebFeature::kCSSAtRulePageMargin},
    {"bottom-right", CSSAtRuleID::kCSSAtRuleBottomRight, WebFeature::kCSSAtRulePageMargin},
    {"bottom-right-corner", CSSAtRuleID::kCSSAtRuleBottomRightCorner, WebFeature::kCSSAtRulePageMargin},
    {"character-variant", CSSAtRuleID::kCSSAtRuleCharacterVariant, WebFeature::kCSSAtRuleCharacterVariant},
    {"charset", CSSAtRuleID::kCSSAtRuleCharset, WebFeature::kCSSAtRuleCharset},
    {"container", CSSAtRuleID::kCSSAtRuleContainer, WebFeature::kCSSAtRuleContainer},
    {"counter-style", CSSAtRuleID::kCSSAtRuleCounterStyle, WebFeature::kCSSAtRuleCounterStyle},
    {"font-face", CSSAtRuleID::kCSSAtRuleFontFace, WebFeature::kCSSAtRuleFontFace},
    {"font-feature-values", CSSAtRuleID::kCSSAtRuleFontFeatureValues, WebFeature::kCSSAtRuleFontFeatureValues},
    {"font-palette-values", CSSAtRuleID::kCSSAtRuleFontPaletteValues, WebFeature::kCSSAtRuleFontPaletteValues},
    {"import", CSSAtRuleID::kCSSAtRuleImport, WebFeature::kCSSAtRuleImport},
    {"keyframes", CSSAtRuleID::kCSSAtRuleKeyframes, WebFeature::kCSSAtRuleKeyframes},
    {"layer", CSSAtRuleID::kCSSAtRuleLayer, WebFeature::kCSSCascadeLayers},
    {"left-bottom", CSSAtRuleID::kCSSAtRuleLeftBottom, WebFeature::kCSSAtRulePageMargin},
    {"left-middle", CSSAtRuleID::kCSSAtRuleLeftMiddle, WebFeature::kCSSAtRulePageMargin},
    {"left-top", CSSAtRuleID::kCSSAtRuleLeftTop, WebFeature::kCSSAtRulePageMargin},
    {"media", CSSAtRuleID::kCSSAtRuleMedia, WebFeature::kCSSAtRuleMedia},
    {"namespace", CSSAtRuleID::kCSSAtRuleNamespace, WebFeature::kCSSAtRuleNamespace},
    {"ornaments", CSSAtRuleID::kCSSAtRuleOrnaments, WebFeature::kCSSAtRuleOrnaments},
    {"page", CSSAtRuleID::kCSSAtRulePage, WebFeature::kCSSAtRulePage},
    {"position-try", CSSAtRuleID::kCSSAtRulePositionTry, WebFeature::kCSSAnchorPositioning},
    {"property", CSSAtRuleID::kCSSAtRuleProperty, WebFeature::kCSSAtRuleProperty},
    {"right-bottom", CSSAtRuleID::kCSSAtRuleRightBottom, WebFeature::kCSSAtRulePageMargin},
    {"right-middle", CSSAtRuleID::kCSSAtRuleRightMiddle, WebFeature::kCSSAtRulePageMargin},
    {"right-top", CSSAtRuleID::kCSSAtRuleRightTop, WebFeature::kCSSAtRulePageMargin},
    {"scope", CSSAtRuleID::kCSSAtRuleScope, WebFeature::kCSSAtRuleScope},
    {"starting-style", CSSAtRuleID::kCSSAtRuleStartingStyle, WebFeature::kCSSAtRuleStartingStyle},
    {"styleset", CSSAtRuleID::kCSSAtRuleStyleset, WebFeature::kCSSAtRuleStylistic},
    {"stylistic", CSSAtRuleID::kCSSAtRuleStylistic, WebFeature::kCSSAtRuleStylistic},
    {"supports", CSSAtRuleID::kCSSAtRuleSupports, WebFeature::kCSSAtRuleSupports},
    {"swash", CSSAtRuleID::kCSSAtRuleSwash, WebFeature::kCSSAtRuleSwash},
    {"top-center", CSSAtRuleID::kCSSAtRuleTopCenter, WebFeature::kCSSAtRulePageMargin},
    {"top-left", CSSAtRuleID::kCSSAtRuleTopLeft, WebFeature::kCSSAtRulePageMargin},
    {"top-left-corner", CSSAtRuleID::kCSSAtRuleTopLeftCorner, WebFeature::kCSSAtRulePageMargin},
    {"top-right", CSSAtRuleID::kCSSAtRuleTopRight, WebFeature::kCSSAtRulePageMargin},
    {"top-right-corner", CSSAtRuleID::kCSSAtRuleTopRightCorner, WebFeature::kCSSAtRulePageMargin},
    {"view-transition", CSSAtRuleID::kCSSAtRuleViewTransition, WebFeature::kCSSAtRuleViewTransition},
};
// clang-format on

// At-rules gated behind runtime flags.
// Sorted by name for consistency with kAtRuleEntries.
struct FlaggedAtRuleEntry {
  const char* name;
  CSSAtRuleID id;
  WebFeature feature;
  bool (*is_enabled)();
};

// clang-format off
constexpr FlaggedAtRuleEntry kFlaggedAtRuleEntries[] = {
    {"apply", CSSAtRuleID::kCSSAtRuleApplyMixin, WebFeature::kCSSMixins,
     &RuntimeEnabledFeatures::CSSMixinsEnabled},
    {"contents", CSSAtRuleID::kCSSAtRuleContents, WebFeature::kCSSMixins,
     &RuntimeEnabledFeatures::CSSMixinsEnabled},
    {"custom-media", CSSAtRuleID::kCSSAtRuleCustomMedia, WebFeature::kCSSCustomMedia,
     &RuntimeEnabledFeatures::CSSCustomMediaEnabled},
    {"function", CSSAtRuleID::kCSSAtRuleFunction, WebFeature::kCSSFunctions,
     &RuntimeEnabledFeatures::CSSFunctionsEnabled},
    {"location", CSSAtRuleID::kCSSAtRuleLocation, WebFeature::kCSSAtRuleRoute,
     &RuntimeEnabledFeatures::RouteMatchingEnabled},
    {"mixin", CSSAtRuleID::kCSSAtRuleMixin, WebFeature::kCSSMixins,
     &RuntimeEnabledFeatures::CSSMixinsEnabled},
    {"navigation", CSSAtRuleID::kCSSAtRuleNavigation, WebFeature::kCSSAtRuleRoute,
     &RuntimeEnabledFeatures::RouteMatchingEnabled},
    {"private", CSSAtRuleID::kCSSAtRulePrivate, WebFeature::kCSSAtPrivate,
     &RuntimeEnabledFeatures::CSSPrivateEnabled},
    {"result", CSSAtRuleID::kCSSAtRuleResult, WebFeature::kCSSMixins,
     &RuntimeEnabledFeatures::CSSMixinsEnabled},
};
// clang-format on

// Compile-time validation that tables are sorted for binary search.
constexpr auto AtRuleNameProjection = [](const auto& entry) {
  return std::string_view(entry.name);
};

static_assert(std::ranges::is_sorted(kAtRuleEntries, {}, AtRuleNameProjection),
              "kAtRuleEntries must be sorted by name for binary search");
static_assert(std::ranges::is_sorted(kFlaggedAtRuleEntries,
                                     {},
                                     AtRuleNameProjection),
              "kFlaggedAtRuleEntries must be sorted by name");

}  // namespace

namespace {

// 中文 at-rule 名称比较：按 UTF-16 码元逐字匹配字面量。
template <size_t N>
bool ZhAtRuleNameEquals(StringView name, const char16_t (&literal)[N]) {
  if (name.length() != N - 1 || name.Is8Bit()) {
    return false;
  }
  base::span<const UChar> chars = name.Span16();
  base::span<const char16_t> expected = base::span(literal).first(N - 1);
  for (size_t i = 0; i < expected.size(); ++i) {
    if (chars[i] != expected[i]) {
      return false;
    }
  }
  return true;
}

// 中文 at-rule 名称支持（移植自 qt-everywhere Chromium134）。
CSSAtRuleID ChineseCssAtRuleID(StringView name) {
  if (ZhAtRuleNameEquals(name, u"视图过渡")) {  // 视图过渡
    return CSSAtRuleID::kCSSAtRuleViewTransition;
  }
  if (ZhAtRuleNameEquals(name, u"字符集")) {  // 字符集
    return CSSAtRuleID::kCSSAtRuleCharset;
  }
  if (ZhAtRuleNameEquals(name, u"字体面")) {  // 字体面
    return CSSAtRuleID::kCSSAtRuleFontFace;
  }
  if (ZhAtRuleNameEquals(name, u"字体调色板")) {  // 字体调色板
    return CSSAtRuleID::kCSSAtRuleFontPaletteValues;
  }
  if (ZhAtRuleNameEquals(name, u"字体特性值")) {  // 字体特性值
    return CSSAtRuleID::kCSSAtRuleFontFeatureValues;
  }
  if (ZhAtRuleNameEquals(name, u"风格化")) {  // 风格化
    return CSSAtRuleID::kCSSAtRuleStylistic;
  }
  if (ZhAtRuleNameEquals(name, u"样式集")) {  // 样式集
    return CSSAtRuleID::kCSSAtRuleStyleset;
  }
  if (ZhAtRuleNameEquals(name, u"字符变体")) {  // 字符变体
    return CSSAtRuleID::kCSSAtRuleCharacterVariant;
  }
  if (ZhAtRuleNameEquals(name, u"花饰")) {  // 花饰
    return CSSAtRuleID::kCSSAtRuleSwash;
  }
  if (ZhAtRuleNameEquals(name, u"装饰")) {  // 装饰
    return CSSAtRuleID::kCSSAtRuleOrnaments;
  }
  if (ZhAtRuleNameEquals(name, u"注释")) {  // 注释
    return CSSAtRuleID::kCSSAtRuleAnnotation;
  }
  if (ZhAtRuleNameEquals(name, u"导入")) {  // 导入
    return CSSAtRuleID::kCSSAtRuleImport;
  }
  if (ZhAtRuleNameEquals(name, u"关键帧")) {  // 关键帧
    return CSSAtRuleID::kCSSAtRuleKeyframes;
  }
  if (ZhAtRuleNameEquals(name, u"层")) {  // 层
    return CSSAtRuleID::kCSSAtRuleLayer;
  }
  if (ZhAtRuleNameEquals(name, u"媒体")) {  // 媒体
    return CSSAtRuleID::kCSSAtRuleMedia;
  }
  if (ZhAtRuleNameEquals(name, u"命名空间")) {  // 命名空间
    return CSSAtRuleID::kCSSAtRuleNamespace;
  }
  if (ZhAtRuleNameEquals(name, u"页面")) {  // 页面
    return CSSAtRuleID::kCSSAtRulePage;
  }
  if (ZhAtRuleNameEquals(name, u"定位尝试")) {  // 定位尝试
    return CSSAtRuleID::kCSSAtRulePositionTry;
  }
  if (ZhAtRuleNameEquals(name, u"属性")) {  // 属性
    return CSSAtRuleID::kCSSAtRuleProperty;
  }
  if (ZhAtRuleNameEquals(name, u"容器")) {  // 容器
    return CSSAtRuleID::kCSSAtRuleContainer;
  }
  if (ZhAtRuleNameEquals(name, u"计数器样式")) {  // 计数器样式
    return CSSAtRuleID::kCSSAtRuleCounterStyle;
  }
  if (ZhAtRuleNameEquals(name, u"作用域")) {  // 作用域
    return CSSAtRuleID::kCSSAtRuleScope;
  }
  if (ZhAtRuleNameEquals(name, u"支持")) {  // 支持
    return CSSAtRuleID::kCSSAtRuleSupports;
  }
  if (ZhAtRuleNameEquals(name, u"起始样式")) {  // 起始样式
    return CSSAtRuleID::kCSSAtRuleStartingStyle;
  }
  if (ZhAtRuleNameEquals(name, u"Webkit关键帧")) {  // Webkit关键帧
    return CSSAtRuleID::kCSSAtRuleWebkitKeyframes;
  }
  return CSSAtRuleID::kCSSAtRuleInvalid;
}

}  // namespace

CSSAtRuleID CssAtRuleID(StringView name) {
  if (CSSAtRuleID id = ChineseCssAtRuleID(name);
      id != CSSAtRuleID::kCSSAtRuleInvalid) {
    return id;
  }
  // Binary search the main table.
  const auto* it = std::lower_bound(
      std::begin(kAtRuleEntries), std::end(kAtRuleEntries), name,
      [](const AtRuleEntry& entry, const StringView& target) {
        return CodeUnitCompareIgnoringAsciiCase(StringView(entry.name),
                                                target) < 0;
      });
  if (it != std::end(kAtRuleEntries) &&
      EqualIgnoringAsciiCase(name, it->name)) {
    return it->id;
  }
  // Linear search the smaller flagged entries table.
  for (const auto& entry : kFlaggedAtRuleEntries) {
    if (entry.is_enabled() && EqualIgnoringAsciiCase(name, entry.name)) {
      return entry.id;
    }
  }
  return CSSAtRuleID::kCSSAtRuleInvalid;
}

StringView CssAtRuleIDToString(CSSAtRuleID id) {
  for (const auto& entry : kAtRuleEntries) {
    if (entry.id == id) {
      return entry.name;
    }
  }
  for (const auto& entry : kFlaggedAtRuleEntries) {
    if (entry.id == id) {
      return entry.name;
    }
  }
  NOTREACHED();
}

namespace {

std::optional<WebFeature> AtRuleFeature(CSSAtRuleID rule_id) {
  for (const auto& entry : kAtRuleEntries) {
    if (entry.id == rule_id) {
      return entry.feature;
    }
  }
  for (const auto& entry : kFlaggedAtRuleEntries) {
    if (entry.id == rule_id) {
      return entry.feature;
    }
  }
  NOTREACHED();
}

}  // namespace

void CountAtRule(const CSSParserContext* context, CSSAtRuleID rule_id) {
  if (std::optional<WebFeature> feature = AtRuleFeature(rule_id)) {
    context->Count(*feature);
  }
}

}  // namespace blink
