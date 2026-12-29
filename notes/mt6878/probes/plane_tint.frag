// SPDX-License-Identifier: GPL-3.0-or-later
#version 450
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : enable
#extension GL_EXT_spirv_intrinsics : enable
#if MODES
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4467], 4462, 16); // RoundingModeRTE
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4464], 4459, 16); // DenormPreserve
spirv_execution_mode(extensions = ["SPV_KHR_float_controls"], capabilities = [4466], 4461, 16); // SignedZeroInfNanPreserve
#endif
layout(push_constant) uniform P { layout(offset = 16) vec4 tint; } p;
#if FORM == 0
layout(location = 1) out vec4 o1;
void main() { o1 = vec4(f16vec4(p.tint)); }     // the tint, into the pass's second target
#else
layout(input_attachment_index = 1, set = 0, binding = 0) uniform subpassInput plane;
layout(location = 0) out vec4 o0;
layout(location = 1) out vec4 o1;
void main() {
    const f16vec4 c = f16vec4(subpassLoad(plane));
    o1 = vec4(0.0);
#if FORM == 1
    o0 = vec4(c);                               // as it was read
#else
    const float16_t a = max(c.a, float16_t(0.0005));
#if FORM == 2
    precise f16vec4 u = f16vec4(vec4(c) / vec4(f16vec4(a)));    // off the alpha as floats, and on again as halves
#else
    precise f16vec4 u = c / f16vec4(a);         // all in halves
#endif
    o0 = vec4(f16vec4(u.rgb * c.aaa, c.a));
#endif
}
#endif
