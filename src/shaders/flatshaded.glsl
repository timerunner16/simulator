@module flatshaded

@vs vs
@glsl_options fixup_clipspace

layout(binding=0) uniform vs_params {
	mat4 model;
	mat4 normal_matrix;
	mat4 view;
	mat4 projection;
};

layout(location=0) in vec3 position0;
layout(location=1) in vec3 normal0;
layout(location=2) in vec4 color0;
layout(location=3) in vec2 texcoord0;

out vec3 position;
out vec3 normal;
out vec4 color;
out vec2 uv;

void main() {
	gl_Position = projection * view * model * vec4(position0, 1.0);

	position = (model * vec4(position0, 1.0)).xyz;
	normal = normalize((normal_matrix * vec4(normal0, 0.0)).xyz);

	color = color0;
	uv = texcoord0;
}
@end

@fs fs
in vec3 position;
in vec3 normal;
in vec4 color;
in vec2 uv;

layout(binding=1) uniform fs_params {
	float time;
	vec3 sun_dir;
	vec4 sun_color;
	mat4 sun_view;
	mat4 sun_proj;
	vec4 ambient_color;
	int light_count;
	vec4 light_poslen[16];
	vec4 light_color[16];
	int flip_uv;
};

layout(binding=0) uniform texture2D tex0;
layout(binding=0) uniform sampler smp0;

@image_sample_type sun_depth unfilterable_float
layout(binding=1) uniform texture2D sun_depth;
@sampler_type sun_smp nonfiltering
layout(binding=1) uniform sampler sun_smp;

out vec4 frag_color;

vec3 light_coords(vec3 pos) {
	vec4 transformed = sun_proj * sun_view * vec4(pos, 1);
	vec3 coords = transformed.xyz / transformed.w;
	coords.xy = coords.xy * 0.5 + 0.5;
	coords.y = 1.0 - coords.y;
	return coords;
}

float get_shadow() {
	vec3 pos_dx = dFdx(position);
	vec3 pos_dy = dFdy(position);
	vec2 uv_dx = dFdx(uv);
	vec2 uv_dy = dFdy(uv);
	vec3 nor_dx = dFdx(normal);
	vec3 nor_dy = dFdy(normal);

	vec2 tex_size = textureSize(sampler2D(tex0, smp0), 0);
	mat2 m = inverse(mat2(uv_dx, uv_dy));

	vec2 delta_tl = m * ((floor(uv * tex_size) + vec2(0, 0))/tex_size - uv);
	vec2 delta_tr = m * ((floor(uv * tex_size) + vec2(1, 0))/tex_size - uv);
	vec2 delta_bl = m * ((floor(uv * tex_size) + vec2(0, 1))/tex_size - uv);
	vec2 delta_br = m * ((floor(uv * tex_size) + vec2(1, 1))/tex_size - uv);

	const int count = 3;
	const float l = count - 1;

	float shadow = 0;
	for (int i = 0; i < count; i++) {
		for (int j = 0; j < count; j++) {
			vec2 delta_t = mix(delta_tl, delta_tr, i/l);
			vec2 delta_b = mix(delta_bl, delta_br, i/l);
			vec2 delta = mix(delta_t, delta_b, j/l);

			vec3 qnormal = normal + nor_dx * delta.x + nor_dy * delta.y;
			vec3 qposition = position + pos_dx * delta.x + pos_dy * delta.y;

			float bias = max(0.01 * (1.0 - dot(qnormal, normalize(sun_dir))), 0.001);

			vec3 sun_coords = light_coords(qposition);
			float cd = sun_coords.z;
			if (flip_uv == 1)
				sun_coords.y = 1.0 - sun_coords.y;
			float sd = texture(sampler2D(sun_depth, sun_smp), sun_coords.xy).r;
			shadow += cd - bias > sd ? 1.0 : 0.0;
		}
	}
	shadow /= count * count;

	return shadow;
}

void main() {
	vec3 light = ambient_color.rgb * ambient_color.a;

	float shadow = get_shadow();
	light += clamp(dot(normal, normalize(sun_dir)), 0, 1) * (1 - shadow);

	for (int i = 0; i < light_count; i++) {
		vec4 clight_poslen = light_poslen[i];
		vec3 clight_pos = clight_poslen.xyz;
		float clight_len = clight_poslen.w;

		vec3 diff = clight_pos - position;
		vec3 dir = normalize(diff);
		float lightp = clamp(dot(normal, dir), 0, 1);
		float distp = 1-clamp(length(diff)/clight_len, 0, 1);
		light += light_color[i].rgb * light_color[i].a * lightp * distp;
	}
	
    frag_color = texture(sampler2D(tex0, smp0), uv) * color * vec4(light, 1);
}
@end

@program flatshaded vs fs
