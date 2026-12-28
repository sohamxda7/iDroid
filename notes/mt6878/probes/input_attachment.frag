// SPDX-License-Identifier: GPL-3.0-or-later
#version 450
layout(input_attachment_index = 0, set = 0, binding = 0) uniform subpassInput dst;
layout(location = 0) out vec4 o;
void main() { o = subpassLoad(dst) * 2.0 + vec4(0.05, 0.1, 0.2, 0.05); }
