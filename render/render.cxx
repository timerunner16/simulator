/*
 *  render/render.cxx
 *
 *  primary render lib source
 */

#include "render/render.hxx"

#include <cmath>
#include <numbers>
#include <sokol_gfx.h>
#include <sokol_glue.h>
#include <sokol_log.h>

#include <algorithm>
#include <bit>
#include <iterator>

struct _RenderState {
    bool initialized = false;
    bool in_pass = false;
    sg_environment env = {};
};

static _RenderState _render_state;

using namespace core;

namespace render {
Result<void> init() {
    if (_render_state.initialized)
        return Err(InitError::already_initialized);
    _render_state.initialized = true;
    _render_state.in_pass = false;
    _render_state.env = sglue_environment();

    sg_desc gfx_desc{};
    gfx_desc.environment = _render_state.env;
    gfx_desc.logger.func = slog_func;
    sg_setup(&gfx_desc);

    if (!sg_isvalid())
        return Err(InitError::gfx_failed);

    return {};
}

Result<void> cleanup() {
    if (!_render_state.initialized)
        return Err(CleanupError::not_initialized);
    if (_render_state.in_pass)
        return Err(CleanupError::in_pass);

    sg_shutdown();
    _render_state.initialized = false;

    return {};
}

bool is_active() {
    return _render_state.initialized;
}

Result<void> present() {
    if (!_render_state.initialized)
        return Err(PresentError::not_initialized);
    if (_render_state.in_pass)
        return Err(PresentError::in_pass);

    sg_commit();

    return {};
}

Result<void> pass(Fn<void> cmd, PassOpt pass_opt) {
    if (!_render_state.initialized)
        return Err(PassError::not_initialized);
    if (_render_state.in_pass)
        return Err(PassError::nesting_pass);

    sg_pass pass = {};
    if (pass_opt.framebuffer.has_value()) {
        Framebuffer &framebuffer = pass_opt.framebuffer.value();
        pass.attachments.colors[0] = framebuffer._get_color()->_get_att_view();
        pass.attachments.depth_stencil = framebuffer._get_depth()->_get_att_view();
        sg_apply_viewportf(0, 0, framebuffer.get_size().x, framebuffer.get_size().y, false);
    } else {
        pass.swapchain = sglue_swapchain();
    }
    pass.action.colors[0].load_action =
        pass_opt.loadopt == LoadOpt::CLEAR ? SG_LOADACTION_CLEAR : SG_LOADACTION_LOAD;
    pass.action.colors[0].store_action = SG_STOREACTION_STORE;
    pass.action.colors[0].clear_value = {pass_opt.clear_color.r, pass_opt.clear_color.g,
                                         pass_opt.clear_color.b, pass_opt.clear_color.a};

    pass.action.depth.load_action =
        pass_opt.loadopt == LoadOpt::CLEAR ? SG_LOADACTION_CLEAR : SG_LOADACTION_LOAD;
    pass.action.depth.clear_value = 1.0;
    pass.action.depth.store_action = SG_STOREACTION_STORE;

    _render_state.in_pass = true;
    sg_begin_pass(pass);
    cmd();
    sg_end_pass();
    _render_state.in_pass = false;

    return {};
}

Result<void> draw(Material &material, Mesh &mesh) {
    if (!_render_state.initialized)
        return Err(DrawError::not_initialized);
    if (!_render_state.in_pass)
        return Err(DrawError::not_in_pass);
    if (!mesh._get_vertex_buffer().id)
        return Err(DrawError::no_vertex_buffer);
    if (!mesh._get_index_buffer().id)
        return Err(DrawError::no_index_buffer);
    if (!mesh._get_index_count())
        return Err(DrawError::no_index_count);
    material._get_pipeline()._apply_pipeline();
    material._apply_uniforms();
    sg_bindings bindings = material._get_bindings();
    bindings.vertex_buffers[0] = mesh._get_vertex_buffer();
    bindings.index_buffer = mesh._get_index_buffer();
    sg_apply_bindings(bindings);

    sg_draw(0, mesh._get_index_count(), 1);

    return {};
}

_Uniforms _Uniforms::create(const _ProgramLayout &program_layout) {
    Vector<Shared<Image>> tex_refs;
    Vector<Shared<Sampler>> smp_refs;

    for (auto &[tex_name, tex_desc] : program_layout.get_tex_map())
        tex_refs.push_back(nullptr);
    for (auto &[smp_name, smp_desc] : program_layout.get_smp_map())
        smp_refs.push_back(nullptr);

    Vector<u8> ub_data;
    auto ub_map = program_layout.get_ub_map();
    Vector<_ubDesc> ub_vec;
    std::transform(ub_map.begin(), ub_map.end(), std::back_inserter(ub_vec),
                   [](auto p) { return p.second; });
    std::sort(ub_vec.begin(), ub_vec.end(), [](_ubDesc a, _ubDesc b) { return a.slot < b.slot; });
    Vector<usize> ub_offsets(ub_vec.size());
    Vector<usize> ub_sizes(ub_vec.size());

    usize offset = 0;
    for (auto ub_desc : ub_vec) {
        ub_data.resize(ub_data.size() + ub_desc.size, 0);
        ub_offsets[ub_desc.slot] = offset;
        ub_sizes[ub_desc.slot] = ub_desc.size;
        offset += ub_desc.size;
    }

    return _Uniforms(tex_refs, smp_refs, ub_data, ub_offsets, ub_sizes, program_layout);
}

Result<Material> Material::create(Shared<Pipeline> pipeline) {
    if (!pipeline)
        return Err(MaterialError::bad_pipeline);
    const _ProgramLayout &layout = pipeline->_get_layout();

    _Uniforms uniforms = _Uniforms::create(layout);

    return Material(pipeline, uniforms);
}

Result<Image> Image::create_fill(const Vec2 &dims, u8 r, u8 g, u8 b, u8 a) {
    if (dims.x <= 0 || dims.y <= 0)
        return Err(ImageError::invalid_dimensions);

    std::vector<u32> data(dims.x * dims.y, std::bit_cast<u32, u8[4]>({r, g, b, a}));

    sg_image_desc image_desc = {};
    image_desc.width = dims.x;
    image_desc.height = dims.y;
    image_desc.pixel_format = SG_PIXELFORMAT_RGBA8;
    image_desc.sample_count = 1;
    image_desc.data = {
        sg_range{.ptr = data.data(), .size = 4 * data.size()}
    };
    const sg_image image = sg_make_image(image_desc);
    if (sg_query_image_state(image) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        return Err(ImageError::image_failed);
    }

    sg_view_desc tex_view_desc = {};
    tex_view_desc.texture.image = image;
    const sg_view tex_view = sg_make_view(tex_view_desc);
    if (sg_query_view_state(tex_view) != SG_RESOURCESTATE_VALID) {
        sg_destroy_view(tex_view);
        sg_destroy_image(image);
        return Err(ImageError::view_failed);
    }

    return Image(Unique<const sg_image>::create(image), nullptr,
                 Unique<const sg_view>::create(tex_view), dims);
}

Result<Image> Image::create_xor(const usize power) {
    const usize w = pow(2, power);
    std::vector<u8> data(4 * w * w);
    for (i32 y = 0; y < w; y++) {
        for (i32 x = 0; x < w; x++) {
            usize id = (y * w + x) * 4;
            u8 c = (x ^ y) * (256 / w);

            data[id] = c;
            data[id + 1] = c;
            data[id + 2] = c;
            data[id + 3] = 255;
        }
    }

    sg_image_desc image_desc = {};
    image_desc.width = w;
    image_desc.height = w;
    image_desc.pixel_format = SG_PIXELFORMAT_RGBA8;
    image_desc.data = {
        sg_range{.ptr = data.data(), .size = data.size()}
    };
    const sg_image image = sg_make_image(image_desc);
    if (sg_query_image_state(image) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        return Err(ImageError::image_failed);
    }

    sg_view_desc tex_view_desc = {};
    tex_view_desc.texture.image = image;
    const sg_view tex_view = sg_make_view(tex_view_desc);
    if (sg_query_view_state(tex_view) != SG_RESOURCESTATE_VALID) {
        sg_destroy_view(tex_view);
        sg_destroy_image(image);
        return Err(ImageError::view_failed);
    }

    return Image(Unique<const sg_image>::create(image), nullptr,
                 Unique<const sg_view>::create(tex_view), Vec2(w, w));
}

#define bu16(arr, ptr, off) (arr[(ptr) + (off) + 1] << 8 | arr[(ptr) + (off)])

#define bu32(arr, ptr, off)                                                                        \
    (arr[(ptr) + (off) + 3] << 24 | arr[(ptr) + (off) + 2] << 16 | arr[(ptr) + (off) + 1] << 8 |   \
     arr[(ptr) + (off)])

Result<Image> Image::create_bmp(const Span<u8> bmp) {
    usize hptr = 0;
    u16 type = bu16(bmp, hptr, 0);
    if (type != 0x4D42)
        return Err(ImageError::image_failed);
    u16 size = bu16(bmp, hptr, 2);
    u32 offset = bu32(bmp, hptr, 10);

    usize iptr = 14;
    u32 isize = bu32(bmp, iptr, 0);
    if (isize != 40)
        return Err(ImageError::image_failed);
    u32 width = bu32(bmp, iptr, 4);
    u32 height = bu32(bmp, iptr, 8);
    u16 bpp = bu16(bmp, iptr, 14);
    u32 cmp = bu32(bmp, iptr, 16);
    u32 imgsize = bu32(bmp, iptr, 20);
    if (cmp != 0)
        return Err(ImageError::image_failed);
    if (bpp != 24)
        return Err(ImageError::image_failed);

    if (height <= 0)
        return Err(ImageError::image_failed);

    u32 row_size = 4 * ((bpp * width + 31) / 32);

    Vector<u8> data(4 * width * height);
    for (usize y = 0; y < height; y++) {
        for (usize x = 0; x < width; x++) {
            usize cptr = offset + y * row_size + x * 3;
            usize dptr = 4 * (y * width + x);
            u8 r = bmp[cptr];
            u8 g = bmp[cptr + 1];
            u8 b = bmp[cptr + 2];
            data[dptr] = b;
            data[dptr + 1] = g;
            data[dptr + 2] = r;
            data[dptr + 3] = 255;
        }
    }

    sg_image_desc image_desc = {};
    image_desc.width = width;
    image_desc.height = height;
    image_desc.pixel_format = SG_PIXELFORMAT_RGBA8;
    image_desc.data = {
        sg_range{.ptr = data.data(), .size = data.size()}
    };
    const sg_image image = sg_make_image(image_desc);
    if (sg_query_image_state(image) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        return Err(ImageError::image_failed);
    }

    sg_view_desc tex_view_desc = {};
    tex_view_desc.texture.image = image;
    const sg_view tex_view = sg_make_view(tex_view_desc);
    if (sg_query_view_state(tex_view) != SG_RESOURCESTATE_VALID) {
        sg_destroy_view(tex_view);
        sg_destroy_image(image);
        return Err(ImageError::view_failed);
    }

    return Image(Unique<const sg_image>::create(image), nullptr,
                 Unique<const sg_view>::create(tex_view), Vec2(width, height));
}

Result<Image> Image::create_empty_color(const Vec2 &dims) {
    if (dims.x <= 0 || dims.y <= 0)
        return Err(ImageError::invalid_dimensions);

    sg_image_desc image_desc = {};
    image_desc.usage.color_attachment = true;
    image_desc.width = dims.x;
    image_desc.height = dims.y;
    image_desc.pixel_format = sglue_environment().defaults.color_format;
    image_desc.sample_count = 1;
    image_desc.label = 0;
    const sg_image image = sg_make_image(image_desc);
    if (sg_query_image_state(image) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        return Err(ImageError::image_failed);
    }

    sg_view_desc att_view_desc = {};
    att_view_desc.color_attachment.image = image;
    const sg_view att_view = sg_make_view(att_view_desc);
    if (sg_query_view_state(att_view) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        sg_destroy_view(att_view);
        return Err(ImageError::view_failed);
    }

    sg_view_desc tex_view_desc = {};
    tex_view_desc.texture.image = image;
    const sg_view tex_view = sg_make_view(tex_view_desc);
    if (sg_query_view_state(tex_view) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        sg_destroy_view(att_view);
        sg_destroy_view(tex_view);
        return Err(ImageError::view_failed);
    }

    return Image(Unique<const sg_image>::create(image), Unique<const sg_view>::create(att_view),
                 Unique<const sg_view>::create(tex_view), dims);
}

Result<Image> Image::create_empty_depth(const Vec2 &dims) {
    if (dims.x <= 0 || dims.y <= 0)
        return Err(ImageError::invalid_dimensions);

    sg_image_desc image_desc = {};
    image_desc.usage.depth_stencil_attachment = true;
    image_desc.width = dims.x;
    image_desc.height = dims.y;
    image_desc.pixel_format = sglue_environment().defaults.depth_format;
    image_desc.sample_count = 1;
    image_desc.label = 0;
    const sg_image image = sg_make_image(image_desc);
    if (sg_query_image_state(image) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        return Err(ImageError::image_failed);
    }

    sg_view_desc att_view_desc = {};
    att_view_desc.depth_stencil_attachment.image = image;
    const sg_view att_view = sg_make_view(att_view_desc);
    if (sg_query_view_state(att_view) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        sg_destroy_view(att_view);
        return Err(ImageError::view_failed);
    }

    sg_view_desc tex_view_desc = {};
    tex_view_desc.texture.image = image;
    const sg_view tex_view = sg_make_view(tex_view_desc);
    if (sg_query_view_state(tex_view) != SG_RESOURCESTATE_VALID) {
        sg_destroy_image(image);
        sg_destroy_view(att_view);
        sg_destroy_view(tex_view);
        return Err(ImageError::view_failed);
    }

    return Image(Unique<const sg_image>::create(image), Unique<const sg_view>::create(att_view),
                 Unique<const sg_view>::create(tex_view), dims);
}

Result<void> Image::resize(const Vec2 &dims) {
    if (dims.x <= 0 || dims.y <= 0)
        return Err(ImageError::invalid_dimensions);
    if (m_dims.x == dims.x && m_dims.y == dims.y)
        return {};

    sg_image_desc image_desc = sg_query_image_desc(*m_image);

    if (!image_desc.usage.color_attachment && !image_desc.usage.depth_stencil_attachment)
        return Err(ImageError::image_failed);

    image_desc.width = dims.x;
    image_desc.height = dims.y;

    sg_uninit_image(*m_image);
    sg_init_image(*m_image, image_desc);

    sg_view_desc att_view_desc = sg_query_view_desc(*m_att_view);
    sg_uninit_view(*m_att_view);
    sg_init_view(*m_att_view, att_view_desc);

    sg_view_desc tex_view_desc = sg_query_view_desc(*m_tex_view);
    sg_uninit_view(*m_tex_view);
    sg_init_view(*m_tex_view, tex_view_desc);

    return {};
}

Result<_ProgramLayout>
_ProgramLayout::create(_attrSlotEnumFn attr_slot_enum_fn, _texSlotEnumFn tex_slot_enum_fn,
                       _smpSlotEnumFn smp_slot_enum_fn, _ubSlotEnumFn ub_slot_enum_fn,
                       _ubSizeEnumFn ub_size_enum_fn, _uOffsetEnumFn u_offset_enum_fn,
                       _uDescEnumFn u_desc_enum_fn) {
    Map<String, _attrDesc> attr_map;
    for (auto &[key, val] : attr_slot_enum_fn()) {
        attr_map[key] = _attrDesc{
            .slot = val,
        };
    }
    Map<String, _texDesc> tex_map;
    for (auto &[key, val] : tex_slot_enum_fn()) {
        tex_map[key] = _texDesc{
            .slot = val,
        };
    }
    Map<String, _smpDesc> smp_map;
    for (auto &[key, val] : smp_slot_enum_fn()) {
        smp_map[key] = _smpDesc{
            .slot = val,
        };
    }
    Map<String, _ubDesc> ub_map;
    for (auto &[key, val] : ub_slot_enum_fn()) {
        ub_map[key] = _ubDesc{
            .slot = val,
            .size = SIZE_MAX,
            .members = {},
        };
    }
    for (auto &[key, val] : ub_size_enum_fn()) {
        if (!ub_map.contains(key))
            return Err(PipelineError::bad_layout_definition);
        ub_map[key].size = val;
    }
    for (auto &[key, val] : ub_map) {
        for (auto &[_key, _val] : u_offset_enum_fn(key.c_str())) {
            val.members[_key] = _uDesc{
                .offset = _val,
            };
        }
        for (auto &[_key, _val] : u_desc_enum_fn(key.c_str())) {
            if (!val.members.contains(_key))
                return Err(PipelineError::bad_layout_definition);
            val.members[_key].type = _val.type;
            val.members[_key].count = _val.array_count;
        }
        if (val.members.size() == 0)
            return Err(PipelineError::bad_layout_definition);
    }

    return _ProgramLayout(attr_map, tex_map, smp_map, ub_map);
}

Result<Pipeline> Pipeline::create(_attrSlotEnumFn attr_slot_enum_fn,
                                  _texSlotEnumFn tex_slot_enum_fn, _smpSlotEnumFn smp_slot_enum_fn,
                                  _ubSlotEnumFn ub_slot_enum_fn, _ubSizeEnumFn ub_size_enum_fn,
                                  _uOffsetEnumFn u_offset_enum_fn, _uDescEnumFn u_desc_enum_fn,
                                  const sg_shader_desc *shader_desc) {
    if (!shader_desc)
        return Err(PipelineError::bad_shader_desc);

    const sg_shader shader = sg_make_shader(shader_desc);
    if (sg_query_shader_state(shader) != SG_RESOURCESTATE_VALID)
        return Err(PipelineError::shader_failed);

    sg_pipeline_desc pipeline_desc = {};
    pipeline_desc.shader = shader;
    pipeline_desc.colors[0] = {};
    pipeline_desc.index_type = SG_INDEXTYPE_UINT32;
    pipeline_desc.depth.write_enabled = true;
    pipeline_desc.depth.compare = SG_COMPAREFUNC_LESS;
    pipeline_desc.depth.pixel_format = SG_PIXELFORMAT_DEPTH;
    pipeline_desc.cull_mode = SG_CULLMODE_BACK;
    pipeline_desc.face_winding = SG_FACEWINDING_CCW;
    Vertex::fill_layout_attrs(pipeline_desc.layout);
    const sg_pipeline pipeline = sg_make_pipeline(pipeline_desc);
    if (sg_query_pipeline_state(pipeline) != SG_RESOURCESTATE_VALID) {
        sg_destroy_pipeline(pipeline);
        return Err(PipelineError::pipeline_failed);
    }

    TRY_VAR(program_layout,
            _ProgramLayout::create(attr_slot_enum_fn, tex_slot_enum_fn, smp_slot_enum_fn,
                                   ub_slot_enum_fn, ub_size_enum_fn, u_offset_enum_fn,
                                   u_desc_enum_fn));

    return Pipeline(Unique<const sg_pipeline>::create(pipeline), program_layout);
}

Result<Sampler> Sampler::create(Filter filter, Border border, Wrap wrap) {
    sg_sampler_desc sampler_desc = {};
    sampler_desc.mag_filter = filter == Filter::LINEAR ? SG_FILTER_LINEAR : SG_FILTER_NEAREST;
    sampler_desc.min_filter = sampler_desc.mag_filter;
    sampler_desc.mipmap_filter = sampler_desc.mag_filter;
    if (border == Border::BLACK)
        sampler_desc.border_color = SG_BORDERCOLOR_OPAQUE_BLACK;
    else if (border == Border::WHITE)
        sampler_desc.border_color = SG_BORDERCOLOR_OPAQUE_WHITE;
    else
        sampler_desc.border_color = SG_BORDERCOLOR_TRANSPARENT_BLACK;
    sampler_desc.wrap_u = wrap == Wrap::CLAMP ? SG_WRAP_CLAMP_TO_BORDER : SG_WRAP_REPEAT;
    sampler_desc.wrap_v = wrap == Wrap::CLAMP ? SG_WRAP_CLAMP_TO_BORDER : SG_WRAP_REPEAT;
    const sg_sampler sampler = sg_make_sampler(sampler_desc);
    if (sg_query_sampler_state(sampler) != SG_RESOURCESTATE_VALID) {
        sg_destroy_sampler(sampler);
        return Err(SamplerError::sampler_failed);
    }

    return Sampler(Unique<const sg_sampler>::create(sampler));
}

static Vec3 calculate_tangent(const Vec3 &a_pos, const Vec3 &b_pos, const Vec3 &c_pos,
                              const Vec2 &a_uv, const Vec2 &b_uv, const Vec2 &c_uv) {
    Vec3 e0 = b_pos - a_pos;
    Vec3 e1 = c_pos - a_pos;
    Vec2 u0 = b_uv - a_uv;
    Vec2 u1 = c_uv - a_uv;
    float f = 1.0f / (u0.x * u1.y - u1.x * u0.y);
    Vec3 tangent;
    tangent.x = f * (u1.y * e0.x - u0.y * e1.x);
    tangent.y = f * (u1.y * e0.y - u0.y * e1.y);
    tangent.z = f * (u1.y * e0.z - u0.y * e1.z);
    return tangent.normalize();
}

static Vec3 calculate_bitangent(const Vec3 &a_pos, const Vec3 &b_pos, const Vec3 &c_pos,
                                const Vec2 &a_uv, const Vec2 &b_uv, const Vec2 &c_uv) {
    Vec3 e0 = b_pos - a_pos;
    Vec3 e1 = c_pos - a_pos;
    Vec2 u0 = b_uv - a_uv;
    Vec2 u1 = c_uv - a_uv;
    float f = 1.0f / (u0.x * u1.y - u1.x * u0.y);
    Vec3 bitangent;
    bitangent.x = f * (-u1.x * e0.x + u0.x * e1.x);
    bitangent.y = f * (-u1.x * e0.y + u0.x * e1.y);
    bitangent.z = f * (-u1.x * e0.z + u0.x * e1.z);
    return bitangent.normalize();
}

struct _Face {
    u32 i0;
    u32 i1;
    u32 i2;
};

static void fill_tangents(Span<Vertex> vertices, const Span<_Face> indices) {
    Vector<Vector<Vec3>> tangents(vertices.size());
    Vector<Vector<Vec3>> bitangents(vertices.size());
    for (auto &face : indices) {
        Vertex &v0 = vertices[face.i0];
        Vertex &v1 = vertices[face.i1];
        Vertex &v2 = vertices[face.i2];
        Vec3 tangent =
            calculate_tangent(v0.position, v1.position, v2.position, v0.uv, v1.uv, v2.uv);
        Vec3 bitangent =
            calculate_bitangent(v0.position, v1.position, v2.position, v0.uv, v1.uv, v2.uv);
        tangents[face.i0].push_back(tangent);
        tangents[face.i1].push_back(tangent);
        tangents[face.i2].push_back(tangent);
        bitangents[face.i0].push_back(bitangent);
        bitangents[face.i1].push_back(bitangent);
        bitangents[face.i2].push_back(bitangent);
    }
    for (usize vi = 0; vi < tangents.size(); vi++) {
        Vec3 vertex_tangent;
        Vec3 vertex_bitangent;
        for (const auto &tangent : tangents[vi])
            vertex_tangent += tangent;
        for (const auto &bitangent : bitangents[vi])
            vertex_bitangent += bitangent;
        vertex_tangent /= tangents[vi].size();
        Vertex &vertex = vertices[vi];
        vertex.tangent = vertex_tangent;
        vertex.bitangent = vertex_bitangent;
    }
}

Result<Mesh> Mesh::create_quad(const Vec3 &p, const Vec2 &s, bool colored) {
    f32 nc = colored ? 0.0f : 1.0f;
    Vec3 n = {0, 0, -1};
    Array<Vertex, 4> vertices = {
        Vertex(p, n, Vec3(), Vec3(), {1.f, nc, nc, 1.f}, {0.f, 0.f}),
        Vertex(p + Vec3{0, s.y, 0}, n, Vec3(), Vec3(), {nc, 1.f, nc, 1.f}, {0.f, 1.f}),
        Vertex(p + Vec3{s.x, 0, 0}, n, Vec3(), Vec3(), {nc, nc, 1.f, 1.f}, {1.f, 0.f}),
        Vertex(p + Vec3{s.x, s.y, 0}, n, Vec3(), Vec3(), {1.f, 1.f, nc, 1.f}, {1.f, 1.f}),
    };

    std::array<_Face, 2> indices({
        {0, 1, 2},
        {1, 3, 2},
    });

    fill_tangents(vertices, indices);

    sg_buffer_desc vertex_buffer_desc = {};
    vertex_buffer_desc.data = sg_range{vertices.data(), sizeof(Vertex) * vertices.size()};
    vertex_buffer_desc.usage.vertex_buffer = true;

    const sg_buffer vertex_buffer = sg_make_buffer(vertex_buffer_desc);
    if (sg_query_buffer_state(vertex_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        return Err(MeshError::vertex_buffer_failed);
    }

    sg_buffer_desc index_buffer_desc = {};
    index_buffer_desc.data = sg_range{indices.data(), sizeof(_Face) * indices.size()};
    index_buffer_desc.usage.index_buffer = true;

    const sg_buffer index_buffer = sg_make_buffer(index_buffer_desc);
    if (sg_query_buffer_state(index_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        sg_destroy_buffer(index_buffer);
        return Err(MeshError::index_buffer_failed);
    }

    return Mesh(Unique<const sg_buffer>::create(vertex_buffer),
                Unique<const sg_buffer>::create(index_buffer), 3 * indices.size());
}

Result<Mesh> Mesh::create_plane(const Vec3 &p, const Vec2 &s, bool colored) {
    f32 nc = colored ? 0.0f : 1.0f;
    Vec3 n = {0, 1, 0};
    Array<Vertex, 4> vertices = {
        Vertex(p, n, Vec3(), Vec3(), Vec4(1.f, nc, nc, 1.f), Vec2(p.x + s.x, p.z)),
        Vertex(p + Vec3(0, 0, s.y), n, Vec3(), Vec3(), Vec4(nc, 1.f, nc, 1.f),
               Vec2(p.x + s.x, p.z + s.y)),
        Vertex(p + Vec3(s.x, 0, 0), n, Vec3(), Vec3(), Vec4(nc, nc, 1.f, 1.f), Vec2(p.x, p.z)),
        Vertex(p + Vec3(s.x, 0, s.y), n, Vec3(), Vec3(), Vec4(1.f, 1.f, nc, 1.f),
               Vec2(p.x, p.z + s.y)),
    };

    Array<_Face, 2> indices({
        {0, 1, 2},
        {1, 3, 2},
    });

    fill_tangents(vertices, indices);

    sg_buffer_desc vertex_buffer_desc = {};
    vertex_buffer_desc.data = sg_range{vertices.data(), sizeof(Vertex) * vertices.size()};
    vertex_buffer_desc.usage.vertex_buffer = true;

    const sg_buffer vertex_buffer = sg_make_buffer(vertex_buffer_desc);
    if (sg_query_buffer_state(vertex_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        return Err(MeshError::vertex_buffer_failed);
    }

    sg_buffer_desc index_buffer_desc = {};
    index_buffer_desc.data = sg_range{indices.data(), sizeof(_Face) * indices.size()};
    index_buffer_desc.usage.index_buffer = true;

    const sg_buffer index_buffer = sg_make_buffer(index_buffer_desc);
    if (sg_query_buffer_state(index_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        sg_destroy_buffer(index_buffer);
        return Err(MeshError::index_buffer_failed);
    }

    return Mesh(Unique<const sg_buffer>::create(vertex_buffer),
                Unique<const sg_buffer>::create(index_buffer), 3 * indices.size());
}

Result<Mesh> Mesh::create_sphere(const Vec3 &p, const f32 r) {
    constexpr usize n_stacks = 16;
    constexpr usize n_slices = 16;

    Array<f32, n_stacks> sines;
    Array<f32, n_stacks> cosines;
    for (usize i = 0; i < n_stacks; i++) {
        const f32 t = 2.f * std::numbers::pi_v<f32> * ((f32)(i + 1) / (f32)n_slices);
        sines[i] = std::sin(t);
        cosines[i] = std::cos(t);
    }
    Vector<Vertex> vertices;
    Vector<_Face> indices;

    for (usize i = 0; i < n_stacks - 1; i++) {
        const f32 t_i = (f32)(i + 1) / (f32)n_stacks;
        const f32 phi = std::numbers::pi_v<f32> * t_i;
        const f32 v = 1.f - t_i;
        const f32 sp = std::sin(phi);
        const f32 cp = std::cos(phi);

        for (usize j = 0; j < n_slices + 1; j++) {
            const f32 u = 1.f - (f32)j / (f32)n_slices;

            const f32 x = sp * cosines[j % n_slices];
            const f32 y = cp;
            const f32 z = sp * sines[j % n_slices];
            const Vec3 pos(x, y, z);

            vertices.push_back(Vertex(p + pos * r, pos, Vec3(), Vec3(), Vec4(1.f), Vec2(u, v)));
        }
    }

    for (usize i = 0; i < n_slices; i++) {
        const f32 u = 1.f - (f32)i / (f32)n_slices;

        u32 i0 = i;
        u32 i1 = i + 1;
        Vec3 v0_pos = p + Vec3(0, r, 0);
        Vec2 v0_uv = Vec2(u, 1.f);
        u32 i2 = vertices.size();
        vertices.push_back(Vertex(v0_pos, Vec3(0, 1, 0), Vec3(), Vec3(), Vec4(1.f), v0_uv));
        indices.push_back({i2, i1, i0});

        u32 base = (n_stacks - 1) * n_slices - 2;
        u32 i3 = base + i + 1;
        u32 i4 = base + i;
        Vec3 v1_pos = p + Vec3(0, -r, 0);
        Vec2 v1_uv = Vec2(u, 0.f);
        u32 i5 = vertices.size();
        vertices.push_back(Vertex(v1_pos, Vec3(0, -1, 0), Vec3(), Vec3(), Vec4(1.f), v1_uv));
        indices.push_back({i5, i4, i3});
    }

    for (usize j = 0; j < n_stacks - 2; j++) {
        u32 j0 = j * (n_slices + 1);
        u32 j1 = (j + 1) * (n_slices + 1);
        for (usize i = 0; i < n_slices; i++) {
            u32 i0 = j0 + i;
            u32 i1 = j0 + i + 1;
            u32 i2 = j1 + i + 1;
            u32 i3 = j1 + i;
            indices.push_back({i0, i1, i2});
            indices.push_back({i0, i2, i3});
        }
    }

    fill_tangents(vertices, indices);

    sg_buffer_desc vertex_buffer_desc = {};
    vertex_buffer_desc.data = sg_range(vertices.data(), sizeof(Vertex) * vertices.size());
    vertex_buffer_desc.usage.vertex_buffer = true;

    const sg_buffer vertex_buffer = sg_make_buffer(vertex_buffer_desc);
    if (sg_query_buffer_state(vertex_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        return Err(MeshError::vertex_buffer_failed);
    }

    sg_buffer_desc index_buffer_desc = {};
    index_buffer_desc.data = sg_range(indices.data(), sizeof(_Face) * indices.size());
    index_buffer_desc.usage.index_buffer = true;

    const sg_buffer index_buffer = sg_make_buffer(index_buffer_desc);
    if (sg_query_buffer_state(index_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        sg_destroy_buffer(index_buffer);
        return Err(MeshError::index_buffer_failed);
    }

    return Mesh(Unique<const sg_buffer>::create(vertex_buffer),
                Unique<const sg_buffer>::create(index_buffer), 3 * indices.size());
}

Result<Mesh> Mesh::create_rect_prism(const Vec3 &p, const Vec3 &s) {
    Vec4 c(1.f);
    const Vec3 m = p + s;
    Vec3 n0 = Vec3(0.f, 0.f, 1.f);
    Vec3 n1 = Vec3(0.f, 0.f, -1.f);
    Vec3 n2 = Vec3(1.f, 0.f, 0.f);
    Vec3 n3 = Vec3(-1.f, 0.f, 0.f);
    Vec3 n4 = Vec3(0.f, 1.f, 0.f);
    Vec3 n5 = Vec3(0.f, -1.f, 0.f);

    Vec3 z = Vec3();

    Array<Vertex, 24> vertices = {
        // north
        Vertex(p + Vec3(p.x, p.y, m.z), n0, z, z, c, Vec2(0.f, 0.f)),
        Vertex(p + Vec3(p.x, m.y, m.z), n0, z, z, c, Vec2(0.f, 1.f)),
        Vertex(p + Vec3(m.x, p.y, m.z), n0, z, z, c, Vec2(1.f, 0.f)),
        Vertex(p + Vec3(m.x, m.y, m.z), n0, z, z, c, Vec2(1.f, 1.f)),

        // south
        Vertex(p + Vec3(p.x, p.y, p.z), n1, z, z, c, Vec2(1.f, 0.f)),
        Vertex(p + Vec3(p.x, m.y, p.z), n1, z, z, c, Vec2(1.f, 1.f)),
        Vertex(p + Vec3(m.x, p.y, p.z), n1, z, z, c, Vec2(0.f, 0.f)),
        Vertex(p + Vec3(m.x, m.y, p.z), n1, z, z, c, Vec2(0.f, 1.f)),

        // east
        Vertex(p + Vec3(m.x, p.y, p.z), n2, z, z, c, Vec2(1.f, 0.f)),
        Vertex(p + Vec3(m.x, p.y, m.z), n2, z, z, c, Vec2(0.f, 0.f)),
        Vertex(p + Vec3(m.x, m.y, p.z), n2, z, z, c, Vec2(1.f, 1.f)),
        Vertex(p + Vec3(m.x, m.y, m.z), n2, z, z, c, Vec2(0.f, 1.f)),

        // west
        Vertex(p + Vec3(p.x, p.y, p.z), n3, z, z, c, Vec2(0.f, 0.f)),
        Vertex(p + Vec3(p.x, p.y, m.z), n3, z, z, c, Vec2(1.f, 0.f)),
        Vertex(p + Vec3(p.x, m.y, p.z), n3, z, z, c, Vec2(0.f, 1.f)),
        Vertex(p + Vec3(p.x, m.y, m.z), n3, z, z, c, Vec2(1.f, 1.f)),

        // up
        Vertex(p + Vec3(p.x, m.y, p.z), n4, z, z, c, Vec2(1.f, 0.f)),
        Vertex(p + Vec3(p.x, m.y, m.z), n4, z, z, c, Vec2(1.f, 1.f)),
        Vertex(p + Vec3(m.x, m.y, p.z), n4, z, z, c, Vec2(0.f, 0.f)),
        Vertex(p + Vec3(m.x, m.y, m.z), n4, z, z, c, Vec2(0.f, 1.f)),

        // down
        Vertex(p + Vec3(p.x, p.y, p.z), n5, z, z, c, Vec2(0.f, 0.f)),
        Vertex(p + Vec3(p.x, p.y, m.z), n5, z, z, c, Vec2(0.f, 1.f)),
        Vertex(p + Vec3(m.x, p.y, p.z), n5, z, z, c, Vec2(1.f, 0.f)),
        Vertex(p + Vec3(m.x, p.y, m.z), n5, z, z, c, Vec2(1.f, 1.f)),
    };

    Array<_Face, 12> indices({
        { 0,  2,  1}, // north
        { 1,  2,  3},
        { 4,  5,  6}, // south
        { 5,  7,  6},
        { 8, 10,  9}, // east
        { 9, 10, 11},
        {12, 13, 14}, // west
        {13, 15, 14},
        {16, 17, 18}, // up
        {17, 19, 18},
        {20, 22, 21}, // down
        {21, 22, 23},
    });

    fill_tangents(vertices, indices);

    sg_buffer_desc vertex_buffer_desc = {};
    vertex_buffer_desc.data = sg_range(vertices.data(), sizeof(Vertex) * vertices.size());
    vertex_buffer_desc.usage.vertex_buffer = true;

    const sg_buffer vertex_buffer = sg_make_buffer(vertex_buffer_desc);
    if (sg_query_buffer_state(vertex_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        return Err(MeshError::vertex_buffer_failed);
    }

    sg_buffer_desc index_buffer_desc = {};
    index_buffer_desc.data = sg_range(indices.data(), sizeof(_Face) * indices.size());
    index_buffer_desc.usage.index_buffer = true;

    const sg_buffer index_buffer = sg_make_buffer(index_buffer_desc);
    if (sg_query_buffer_state(index_buffer) != SG_RESOURCESTATE_VALID) {
        sg_destroy_buffer(vertex_buffer);
        sg_destroy_buffer(index_buffer);
        return Err(MeshError::index_buffer_failed);
    }

    return Mesh(Unique<const sg_buffer>::create(vertex_buffer),
                Unique<const sg_buffer>::create(index_buffer), 3 * indices.size());
}

Result<Framebuffer> Framebuffer::create(const Vec2 &dims) {
    if (dims.x < 0 || dims.y < 0)
        return Err(FramebufferError::invalid_dimensions);

    TRY_VAR(color, Image::create_empty_color(dims));

    TRY_VAR(depth, Image::create_empty_depth(dims));

    return Framebuffer(Unique<Image>::create(std::move(color)),
                       Unique<Image>::create(std::move(depth)), dims);
}

Result<void> Framebuffer::resize(const Vec2 &dims) {
    if (dims.x == m_dims.x && dims.y == m_dims.y)
        return {};
    if (dims.x < 0 || dims.y < 0)
        return Err(FramebufferError::invalid_dimensions);

    TRY_VOID(m_color->resize(dims));
    TRY_VOID(m_depth->resize(dims));
    m_dims = dims;

    return {};
}
} // namespace render
