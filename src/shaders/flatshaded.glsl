@module flatshaded

@vs vs
@glsl_options flip_vert_y

layout(binding=0) uniform vs_params {
	mat4 model;
	mat4 view;
	mat4 projection;
};

layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color0;
layout(location=3) in vec2 texcoord0;

out vec4 color;
out vec2 uv;

void main() {
	gl_Position = projection * view * model * vec4(position, 1.0);
	color = color0;
	uv = texcoord0;
}
@end

@fs fs
in vec4 color;
in vec2 uv;

layout(binding=0) uniform texture2D tex0;
layout(binding=0) uniform sampler smp0;

out vec4 frag_color;

void main() {
    frag_color = texture(sampler2D(tex0, smp0), uv) * color;
}
@end

@program flatshaded vs fs
