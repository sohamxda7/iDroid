# SPDX-License-Identifier: GPL-3.0-or-later
# tint-host.py GPU-HOST.cpp: a diagnostic, never for upstream: --trace-draws also logs, for each draw of fixed_frag_* without a
# texture, the pipeline's blend, the bytes its vertex buffers hold for the first vertices, and the draw's own numbers.
import sys
p = sys.argv[1]; s = open(p, encoding='utf-8').read()
def sub(a, b):
    global s
    assert s.count(a) == 1, (s.count(a), a[:80]); s = s.replace(a, b)
sub('''      names_[obj_id] = std::string(reinterpret_cast<const char*>(message) + m.fragment_name_offset, m.fragment_name_len);
''', '''      names_[obj_id] = std::string(reinterpret_cast<const char*>(message) + m.fragment_name_offset, m.fragment_name_len);
      {
        std::string blend = std::string(reinterpret_cast<const char*>(message) + m.vertex_name_offset, m.vertex_name_len);
        char one[120];
        for (uint32_t i = 0; i < m.color_attachment_count && i < 8; ++i) {
          const auto& a = m.colors[i];
          snprintf(one, sizeof one, " c%u=f%u:%s(%u,%u,%u|%u,%u,%u)w%x", i, a.pixel_format, a.blending_enabled ? "blend" : "copy",
                   a.source_rgb_blend_factor, a.destination_rgb_blend_factor, a.rgb_blend_operation, a.source_alpha_blend_factor,
                   a.destination_alpha_blend_factor, a.alpha_blend_operation, a.write_mask);
          blend += one;
        }
        blends_[obj_id] = blend;
      }
''')
sub('''        uint32_t pipeline_draws = 0;  // the pass's draws when its last pipeline was set
''', '''        uint32_t pipeline_draws = 0;  // the pass's draws when its last pipeline was set
        std::map<uint64_t, std::pair<uint64_t, uint64_t>> vertex_buffers;
        uint64_t pipeline = 0;
        bool textured = false;
        auto bytes_at = [&](uint64_t id, uint64_t offset, size_t count) {
          std::string out;
          std::lock_guard<std::mutex> tracing(trace_lock_);
          auto at = where_.find(id);
          if (at == where_.end() || at->second + offset + count > size_) return std::string("elsewhere");
          for (size_t i = 0; i < count; ++i) {
            char one[4];
            snprintf(one, sizeof one, "%02x", const_cast<uint8_t*>(region_)[at->second + offset + i]);
            out += one;
          }
          return out;
        };
        auto tint_draw = [&](const RgfxOpHeader& h, uint64_t o) {
          std::string name, blend;
          {
            std::lock_guard<std::mutex> tracing(trace_lock_);
            auto it = names_.find(pipeline);
            if (it != names_.end()) name = it->second;
            auto b = blends_.find(pipeline);
            if (b != blends_.end()) blend = b->second;
          }
          if (textured || name.compare(0, 10, "fixed_frag") != 0 || tints_ >= 4000) return;
          ++tints_;
          uint64_t d[8] = {};
          memcpy(d, record.data() + o + sizeof h, std::min<size_t>(sizeof d, h.len - sizeof h));
          std::string line;
          for (uint64_t v : d) line += " " + std::to_string(v);
          say("tint: cb %llu draw %u op %u%s | %s %s", (unsigned long long)seqno, pass_draws, (unsigned)h.tag, line.c_str(), name.c_str(), blend.c_str());
          for (auto& [index, b] : vertex_buffers)
            say("tint:   b%llu %s", (unsigned long long)index, bytes_at(b.first, b.second, 256).c_str());
          if (h.tag == RGFX_OP_RENDER_DRAW_INDEXED_PRIMITIVES || h.tag == RGFX_OP_RENDER_DRAW_INDEXED_PRIMITIVES_INSTANCES ||
              h.tag == RGFX_OP_RENDER_DRAW_INDEXED_PRIMITIVES_BASE) {
            say("tint:   indices %s", bytes_at(d[3], d[4], 48).c_str());
            uint16_t first = 0;
            {
              std::lock_guard<std::mutex> tracing(trace_lock_);
              auto at = where_.find(d[3]);
              if (at != where_.end() && at->second + d[4] + 2 <= size_) memcpy(&first, const_cast<uint8_t*>(region_) + at->second + d[4], 2);
            }
            for (auto& [index, b] : vertex_buffers)
              for (uint64_t stride : {48ull, 64ull})
                if (first) say("tint:   b%llu from vertex %u at %llu each: %s", (unsigned long long)index, first, (unsigned long long)stride,
                               bytes_at(b.first, b.second + first * stride, 128).c_str());
          }
        };
''')
sub('''          } else if (trace_draws && h.tag == RGFX_OP_RENDER_SET_RENDER_PIPELINE_STATE && h.len >= sizeof h + 8) {
''', '''          } else if (trace_draws && (h.tag == RGFX_OP_RENDER_SET_VERTEX_BUFFER) && h.len >= sizeof h + 24) {
            uint64_t d[3];
            memcpy(d, record.data() + o + sizeof h, sizeof d);
            vertex_buffers[d[2]] = {d[0], d[1]};
          } else if (trace_draws && h.tag == RGFX_OP_RENDER_SET_VERTEX_BUFFER_OFFSET && h.len >= sizeof h + 16) {
            uint64_t d[2];
            memcpy(d, record.data() + o + sizeof h, sizeof d);
            vertex_buffers[d[1]].second = d[0];
          } else if (trace_draws && h.tag == RGFX_OP_RENDER_SET_VERTEX_BUFFERS && h.len >= sizeof h + 16) {
            uint64_t d[2];
            memcpy(d, record.data() + o + sizeof h, sizeof d);
            for (uint64_t k = 0; k < d[1] && sizeof h + 16 + (k + 1) * 16 <= h.len; ++k) {
              uint64_t b[2];
              memcpy(b, record.data() + o + sizeof h + 16 + k * 16, sizeof b);
              vertex_buffers[d[0] + k] = {b[0], b[1]};
            }
          } else if (trace_draws && h.tag == RGFX_OP_RENDER_SET_RENDER_PIPELINE_STATE && h.len >= sizeof h + 8) {
            memcpy(&pipeline, record.data() + o + sizeof h, sizeof pipeline);
            textured = false;
''')
sub('''            uint64_t d[2];  // the texture, the index
''', '''            textured = true;
            uint64_t d[2];  // the texture, the index
''')
sub('''          } else if (h.tag >= 4102 && h.tag <= 4113) {
            ++c.draws, ++pass_draws;
''', '''          } else if (h.tag >= 4102 && h.tag <= 4113) {
            if constexpr (trace) if (trace_draws) tint_draw(h, o);
            ++c.draws, ++pass_draws;
''')
i = s.index('std::string> names_;'); j = s.rindex('\n', 0, i) + 1
s = s[:j] + '  std::map<uint64_t, std::string> blends_;  // (diagnostic)\n  uint32_t tints_ = 0;\n' + s[j:]
if '#include <map>' not in s: s = s.replace('#include <', '#include <map>\n#include <', 1)
open(p, 'w', encoding='utf-8', newline='\n').write(s)
