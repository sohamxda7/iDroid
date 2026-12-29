// SPDX-License-Identifier: GPL-3.0-or-later
#version 450
#extension GL_EXT_shader_16bit_storage : enable
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : enable
#if FORM == 1
#extension GL_EXT_shader_explicit_arithmetic_types : enable
#endif
layout(location = 0) in vec4 color;
layout(location = 0) out vec4 out0;
#if FORM == 2 || FORM == 3
layout(constant_id = 0) const float one = 1.0;
#endif
void main() {
#if FORM == 0
    out0 = color;                        // the colour as it comes
#elif FORM == 1
    out0 = vec4(f16vec4(color));         // through half floats, as iOS's fixed_frag_lph_cph
#elif FORM == 2
    out0 = vec4(0.5, 0.5, 0.5, 0.5);     // a colour the shader holds itself
#else
    out0 = color * vec4(vec3(one), 1.0);
#endif
}
