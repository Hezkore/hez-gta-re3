sampler2D frame : register(s0);
sampler2D trail : register(s1);
// keep, second keep, share, white and shift, as CTrail::DrawTrail fills them
float4 constants[5] : register(c10);

// the shift moves the second copy of the trail down and to the right
float4 main(in float2 texcoord : TEXCOORD0) : COLOR0
{
	float4 color = tex2D(trail, texcoord)*constants[0] + tex2D(trail, texcoord - constants[4].xy)*constants[1] +
		tex2D(frame, texcoord)*constants[2] + constants[3];
	color.a = 1.0;
	return color;
}
