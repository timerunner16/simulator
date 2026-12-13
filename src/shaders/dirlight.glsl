@module dirlight

@vs vs
@glsl_options fixup_clipspace

layout(binding=0) uniform vs_params {
	mat4 model;
	mat4 view;
	mat4 projection;
};

layout(location=0) in vec3 position0;

void main() {
	gl_Position = projection * view * model * vec4(position0, 1);
}
@end

@fs fs
void main() {}
@end

@program dirlight vs fs
