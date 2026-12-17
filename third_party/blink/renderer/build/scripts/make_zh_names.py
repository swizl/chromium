#!/usr/bin/env python
# Copyright 2026 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Generates the Chinese alias tables from the English name json5 files.

Every Chinese alias lives in the same json5 file as its English counterpart:
  - tag names / attribute names: root-level "zh" map (English name -> Chinese).
  - attribute values: root-level "zhValues" map (attribute -> {English
    value -> Chinese}), only consulted for the listed attributes.
  - CSS properties / value keywords: root-level "zh" map (enum ID -> Chinese).
SVG/MathML tag files already carry the localized name in "name" and the
English name in "enName", so those entries are used directly.

Outputs:
  zh_names.h          - tag / attribute-name / attribute-value aliases.
  css/css_zh_names.h  - CSS property and CSS value keyword aliases.
"""

import os

import json5
import json5_generator
import template_expander


class MakeZhNamesWriter(json5_generator.Writer):

    def __init__(self, json5_file_paths, output_dir):
        super().__init__(None, output_dir)
        self._input_files = json5_file_paths

        tags = []
        tag_by_zh = {}

        def add_tag(zh, en):
            # HTML 优先：不同命名空间的同名词（如 下标/sub 与 下标/msub）
            # 只保留先出现的映射，保证中文别名全局唯一。
            if zh in tag_by_zh:
                return
            tag_by_zh[zh] = en
            tags.append({'zh': zh, 'en': en})

        attrs = []
        attr_values = []
        css_props = []
        css_values = []

        for path in json5_file_paths:
            name = os.path.basename(path)
            with open(path, encoding='utf-8') as f:
                doc = json5.loads(f.read())
            data = doc.get('data', [])
            zh_map = doc.get('zh', {})
            if name.endswith('_tag_names.json5'):
                names = set()
                for entry in data:
                    if isinstance(entry, str):
                        names.add(entry)
                    elif isinstance(entry, dict):
                        names.add(entry.get('name', ''))
                for en, zh in zh_map.items():
                    assert en in names, (
                        '%s: zh entry %r has no English tag.' % (name, en))
                    add_tag(zh, en)
                if name != 'html_tag_names.json5':
                    # SVG/MathML: localized name lives in "name"; "enName" is
                    # the English tag.
                    for entry in data:
                        if not isinstance(entry, dict):
                            continue
                        zh = entry.get('name', '')
                        en = entry.get('enName')
                        if en and not zh.isascii():
                            add_tag(zh, en)
            elif name.endswith('_attribute_names.json5'):
                names = set()
                for entry in data:
                    if isinstance(entry, str):
                        names.add(entry)
                    elif isinstance(entry, dict):
                        names.add(entry.get('name', ''))
                for en, zh in zh_map.items():
                    assert en in names, (
                        '%s: zh entry %r has no English attribute.' % (name, en))
                    attrs.append({'zh': zh, 'en': en})
                for attr, values in doc.get('zhValues', {}).items():
                    for en, zh in values.items():
                        attr_values.append(
                            {'zh': zh, 'attr': attr, 'en': en})
            elif name == 'css_properties.json5':
                for enum_id, zh in zh_map.items():
                    css_props.append({'zh': zh, 'id': enum_id})
            elif name == 'css_value_keywords.json5':
                for enum_id, zh in zh_map.items():
                    css_values.append({'zh': zh, 'id': enum_id})
            else:
                raise Exception('Unexpected input file: %s' % path)

        # 一一对应：同一中文别名只能出现一次，且英文目标唯一。
        tags = self._unique(tags, ('zh',), ('en',), 'tag')
        attrs = self._unique(attrs, ('zh',), ('en',), 'attribute name')
        attr_values = self._unique(attr_values, ('zh',), ('attr', 'en'),
                                   'attribute value')
        css_props = self._unique(css_props, ('zh',), ('id',), 'CSS property')
        css_values = self._unique(css_values, ('zh',), ('id',),
                                  'CSS value keyword')

        # Attribute names whose values have Chinese aliases. The value table is
        # only consulted for these attributes, so user data such as
        # id="复选框" is never rewritten.
        value_attrs = sorted({e['attr'] for e in attr_values})

        self._outputs = {
            'zh_names.h': self.generate_zh_header,
            'css/css_zh_names.h': self.generate_css_header,
        }
        self._zh_context = {
            'input_files': self._input_files,
            'header_guard': self.make_header_guard(
                self._relative_output_dir + 'zh_names.h'),
            'tags': self._with_length(tags),
            'attrs': self._with_length(attrs),
            'attr_values': self._with_length(attr_values),
            'value_attrs': value_attrs,
        }
        self._css_context = {
            'input_files': self._input_files,
            'header_guard': self.make_header_guard(
                self._relative_output_dir + 'css/css_zh_names.h'),
            'css_properties': self._with_utf8_length(css_props),
            'css_values': self._with_utf8_length(css_values),
        }

    def _unique(self, entries, zh_keys, target_keys, what):
        # 同一别名可能在多个文件中重复声明（例如 MathML 的 <a> 与 HTML 的
        # <a> 共用“锚点”），完全相同的条目直接去重。
        deduped = {}
        for entry in entries:
            deduped[tuple(sorted(entry.items()))] = entry
        entries = list(deduped.values())
        for key_group in (zh_keys, target_keys):
            seen = {}
            for entry in entries:
                value = tuple(entry[k] for k in key_group)
                assert value not in seen, (
                    'Duplicate %r in %s entries: %r and %r.' %
                    (value, what, seen[value], entry))
                seen[value] = entry
        return sorted(entries, key=lambda e: e['zh'])

    def _with_length(self, entries):
        result = []
        for entry in entries:
            # Length in UTF-16 code units, matching UChar strings in Blink.
            result.append(dict(entry, zh_len=len(entry['zh'])))
        return result

    def _with_utf8_length(self, entries):
        result = []
        for entry in entries:
            # Length in UTF-8 bytes, matching the char8_t tables.
            result.append(dict(entry, zh_len=len(entry['zh'].encode('utf-8'))))
        return result

    @template_expander.use_jinja('templates/zh_names.h.tmpl')
    def generate_zh_header(self):
        return self._zh_context

    @template_expander.use_jinja('templates/css_zh_names.h.tmpl')
    def generate_css_header(self):
        return self._css_context


if __name__ == "__main__":
    json5_generator.Maker(MakeZhNamesWriter).main()
