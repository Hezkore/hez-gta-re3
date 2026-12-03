uniform sampler2D tex0;
uniform sampler2D tex1;
// keep, second keep, pass, white and shift, as CTrail::DrawTrail fills them
uniform vec4 u_trail[5];

FSIN vec4 v_color;
FSIN vec2 v_tex0;
FSIN float v_fog;

// tex0 is the new frame, tex1 the trail so far, and the shift moves its second copy
// down and to the right
void
main(void)
{
	vec2 uv = vec2(v_tex0.x, 1.0-v_tex0.y);
	vec2 shifted = uv + vec2(-u_trail[4].x, u_trail[4].y);
	vec4 color = texture(tex1, uv)*u_trail[0] + texture(tex1, shifted)*u_trail[1] +
		texture(tex0, uv)*u_trail[2] + u_trail[3];
	color.a = 1.0;

	FRAGCOLOR(color);
}
