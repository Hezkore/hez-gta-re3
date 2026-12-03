const char *trail_frag_src =
"uniform sampler2D tex0;\n"
"uniform sampler2D tex1;\n"
"// keep, second keep, pass, white and shift, as CTrail::DrawTrail fills them\n"
"uniform vec4 u_trail[5];\n"

"FSIN vec4 v_color;\n"
"FSIN vec2 v_tex0;\n"
"FSIN float v_fog;\n"

"// tex0 is the new frame, tex1 the trail so far, and the shift moves its second copy\n"
"// down and to the right\n"
"void\n"
"main(void)\n"
"{\n"
"	vec2 uv = vec2(v_tex0.x, 1.0-v_tex0.y);\n"
"	vec2 shifted = uv + vec2(-u_trail[4].x, u_trail[4].y);\n"
"	vec4 color = texture(tex1, uv)*u_trail[0] + texture(tex1, shifted)*u_trail[1] +\n"
"		texture(tex0, uv)*u_trail[2] + u_trail[3];\n"
"	color.a = 1.0;\n"

"	FRAGCOLOR(color);\n"
"}\n"
;
