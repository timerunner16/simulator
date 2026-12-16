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
layout(location=2) in vec3 tangent0;
layout(location=3) in vec3 bitangent0;
layout(location=4) in vec4 color0;
layout(location=5) in vec2 texcoord0;

out vec3 position;
out mat3 tbn;
out vec4 color;
out vec2 uv;

void main() {
	gl_Position = projection * view * model * vec4(position0, 1.0);

	position = (model * vec4(position0, 1.0)).xyz;
	vec3 tangent = normalize((normal_matrix * vec4(tangent0, 0.0)).xyz);
	vec3 bitangent = normalize((normal_matrix * vec4(bitangent0, 0.0)).xyz);
	vec3 normal = normalize((normal_matrix * vec4(normal0, 0.0)).xyz);
	tbn = mat3(tangent, bitangent, normal);

	color = color0;
	uv = texcoord0;
}
@end

@fs fs
in vec3 position;
in mat3 tbn;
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

layout(binding=0) uniform texture2D tex_diffuse;
layout(binding=1) uniform texture2D tex_normal;
layout(binding=0) uniform sampler smp;

@image_sample_type sun_depth unfilterable_float
layout(binding=2) uniform texture2D sun_depth;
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

float get_shadow(vec3 p, vec3 n, vec3 p_dx, vec3 p_dy, vec3 n_dx, vec3 n_dy, vec2 d_tl, vec2 d_tr, vec2 d_bl, vec2 d_br) {
	const int count = 3;
	const float l = count - 1;

	float shadow = 0;
	for (int i = 0; i < count; i++) {
		for (int j = 0; j < count; j++) {
			vec2 d_t = mix(d_tl, d_tr, i/l);
			vec2 d_b = mix(d_bl, d_br, i/l);
			vec2 delta = mix(d_t, d_b, j/l);

			vec3 qnormal = n + n_dx * delta.x + n_dy * delta.y;
			vec3 qposition = p + p_dx * delta.x + p_dy * delta.y;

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

vec3 calculate_light() {
	vec3 p_dx = dFdx(position);
	vec3 p_dy = dFdy(position);
	vec2 uv_dx = dFdx(uv);
	vec2 uv_dy = dFdy(uv);
	vec3 n_dx = dFdx(tbn[2]);
	vec3 n_dy = dFdy(tbn[2]);
	vec3 t_dx = dFdx(tbn[0]);
	vec3 t_dy = dFdy(tbn[0]);
	vec3 b_dx = dFdx(tbn[1]);
	vec3 b_dy = dFdy(tbn[1]);

	vec2 tex_size = textureSize(sampler2D(tex_diffuse, smp), 0);
	mat2 m = inverse(mat2(uv_dx, uv_dy));

	vec2 d_c = m * ((floor(uv * tex_size) + 0.5)/tex_size - uv);
	vec2 d_tl = m * ((floor(uv * tex_size) + vec2(0, 0))/tex_size - uv);
	vec2 d_tr = m * ((floor(uv * tex_size) + vec2(1, 0))/tex_size - uv);
	vec2 d_bl = m * ((floor(uv * tex_size) + vec2(0, 1))/tex_size - uv);
	vec2 d_br = m * ((floor(uv * tex_size) + vec2(1, 1))/tex_size - uv);

	vec3 light = ambient_color.rgb * ambient_color.a;

	float shadow = get_shadow(position, tbn[2], p_dx, p_dy, n_dx, n_dy, d_tl, d_tr, d_bl, d_br);

	vec3 qposition = position + p_dx * d_c.x + p_dy * d_c.y;
	vec3 qt = tbn[0] + t_dx * d_c.x + t_dy * d_c.y;
	vec3 qb = tbn[1] + b_dx * d_c.x + b_dy * d_c.y;
	vec3 qn = tbn[2] + n_dx * d_c.x + n_dy * d_c.y;
	mat3 qtbn = mat3(qt, qb, qn);
	vec3 normalp = texture(sampler2D(tex_normal, smp), uv).rgb;
	vec3 normal = normalize(qtbn * (normalp * 2.0 - 1.0));
	vec3 sunlight = clamp(dot(normal, normalize(sun_dir)), 0, 1) * sun_color.rgb * sun_color.a;
	light += sunlight * (1 - shadow);

	for (int i = 0; i < light_count; i++) {
		vec4 clight_poslen = light_poslen[i];
		vec3 clight_pos = clight_poslen.xyz;
		float clight_len = clight_poslen.w;

		vec3 diff = clight_pos - qposition;
		vec3 dir = normalize(diff);
		float lightp = clamp(dot(normal, dir), 0, 1);
		float distp = 1-clamp(length(diff)/clight_len, 0, 1);
		light += light_color[i].rgb * light_color[i].a * lightp * distp;
	}

	return light;
	// return normal;
}

void main() {
	vec3 light = calculate_light();
	// frag_color = vec4(light, 1);
    frag_color = texture(sampler2D(tex_diffuse, smp), uv) * color * vec4(light, 1);
}
@end

@program flatshaded vs fs
