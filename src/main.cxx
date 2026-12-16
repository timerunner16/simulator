#include <core/core.hxx>

#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"

#include "imgui.h"

#include "sokol_imgui.h"

#include <sol/sol.hpp>

#include <audio/audio.hxx>
#include <input/input.hxx>
#include <render/render.hxx>

#include "builtin/face.bmp.h"
#include "builtin/face_normal.bmp.h"

#include "shaders/dirlight.glsl.h"
#include "shaders/flatshaded.glsl.h"

using namespace core;

// Holder of graphics state objects
struct GfxState {
    render::Framebuffer framebuffer;
    render::Framebuffer dirlight_framebuffer;
    render::Mesh color_mesh;
    render::Mesh white_mesh;
    render::Mesh sphere_mesh;
    render::Mesh rect_mesh;
    render::Material flatshaded_material;
    render::Material dirlight_material;
    Shared<render::Image> test_diffuse;
    Shared<render::Image> test_normal;
    Shared<render::Image> face_diffuse;
    Shared<render::Image> face_normal;
    Shared<render::Sampler> sampler;
    Shared<render::Sampler> dirlight_sampler;
};

static Option<GfxState> gfx = {};

struct AudioState {
    Shared<audio::effects::Mixer> mixer;
    Shared<audio::effects::Compressor> compressor;
    Array<Shared<audio::effects::Pause>, 4> wave_pauses;
    Array<Shared<audio::effects::Volume>, 4> wave_gains;
    Array<Shared<audio::effects::Pan>, 4> wave_pans;
    audio::playback::PlaybackData playback_data;
} audio_state;

// Holder of Lua + console state
struct lua_state_t {
    std::array<char, 512> console_buf;
    std::vector<std::string> console_out;
    sol::state state;
} lua;

struct GuiState {
    bool demo = false;
    bool console = false;
    bool audio_control = false;
    bool input = false;
    bool viewport = false;
} gui_state;

struct FrameParams {
    f32 time;
    Vec3 sun_dir;
    int light_count;
    Vec4 lights[16];
};

static f32 game_time;
static Vec3 camera_position;
static Vec2 camera_rotation;

static void lua_print(sol::variadic_args va);
static void reset_lua_state();
static void show_menu();
static void show_console();
static void show_audio_control();
static void show_input();
static Option<Vec2> show_viewport();
static void init(void);
static void frame(void);
static void event(const sapp_event *event);
static void cleanup(void);

// Custom Lua print function to print to the UI console rather than stdout
static void lua_print(sol::variadic_args va) {
    std::string str;
    for (auto v : va) {
        // use Lua's tostring to get a string, then convert to std::string
        auto vstr = lua.state["tostring"](v.as<sol::object>()).get<std::string>();
        str += vstr + "\t";
    }
    lua.console_out.push_back(str);
}

// (Re)start Lua state and prepare environment
static void reset_lua_state() {
    // Reset state
    lua.state = sol::state();
    // Open only core libraries (no I/O, OS, etc.)
    lua.state.open_libraries(sol::lib::base, sol::lib::math, sol::lib::string);
    // Override print with custom one for console output
    lua.state["print"] = lua_print;
}

// Display the Lua console with multi-line input, output, and controls
static void show_console() {
    if (ImGui::Begin("Lua Test Console", &gui_state.console)) {
        // World's worst code editor
        ImGui::InputTextMultiline("Script Input", lua.console_buf.data(), lua.console_buf.size(),
                                  ImVec2(0, 0), ImGuiInputTextFlags_AllowTabInput);

        // Character counter
        std::string_view str(lua.console_buf.data());
        ImGui::Text("%zu/%zu", str.size(), lua.console_buf.size());

        // Safely execute script and output errors to the console
        if (ImGui::Button("Execute")) {
            auto res = lua.state.safe_script(str, sol::script_pass_on_error);
            if (!res.valid()) {
                sol::error err = res;
                lua.console_out.push_back(std::string("[error] ") + err.what());
            }
        }

        ImGui::SameLine();

        // Globals persist between script executions, resetting clears them
        if (ImGui::Button("Reset Lua"))
            reset_lua_state();

        ImGui::SameLine();

        if (ImGui::Button("Clear Output"))
            lua.console_out.clear();

        ImGui::Separator();

        // Formatted output, each message is a separate widget
        if (ImGui::BeginChild("Output", ImVec2(0, ImGui::GetContentRegionAvail().y),
                              ImGuiChildFlags_NavFlattened, ImGuiWindowFlags_HorizontalScrollbar)) {
            for (auto i : lua.console_out) {
                if (i.starts_with("[error]"))
                    ImGui::TextColored({1.0f, 0.4f, 0.2f, 1.0f}, "%s", i.c_str());
                else
                    ImGui::Text("%s", i.c_str());
            }

            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
                ImGui::SetScrollHereY(1.0f);
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

static void init(void) {
    render::init().expect("[RENDER] Init Error");

    audio::init().expect("[AUDIO] Init Error");

    {
        using namespace audio;
        using namespace audio::effects;
        using namespace audio::generators;
        audio_state.mixer = Shared<Mixer>::create();
        audio_state.wave_pauses = {
            Pause::of(Shared<SineWave>::create(440.0f, 0.f, 0.25f), true),
            Pause::of(Shared<SawtoothWave>::create(440.0f, 0.f, 0.25f), true),
            Pause::of(Shared<SquareWave>::create(440.0f, 0.f, 0.25f), true),
            Pause::of(Shared<TriangleWave>::create(440.0f, 0.f, 0.25f), true),
        };
        audio_state.wave_gains = {
            Volume::of(audio_state.wave_pauses[0], 0.0f),
            Volume::of(audio_state.wave_pauses[1], 0.0f),
            Volume::of(audio_state.wave_pauses[2], 0.0f),
            Volume::of(audio_state.wave_pauses[3], 0.0f),
        };
        audio_state.wave_pans = {
            Pan::of(audio_state.wave_gains[0], 0.5f),
            Pan::of(audio_state.wave_gains[1], 0.5f),
            Pan::of(audio_state.wave_gains[2], 0.5f),
            Pan::of(audio_state.wave_gains[3], 0.5f),
        };
        audio_state.mixer->add(audio_state.wave_pans[0]);
        audio_state.mixer->add(audio_state.wave_pans[1]);
        audio_state.mixer->add(audio_state.wave_pans[2]);
        audio_state.mixer->add(audio_state.wave_pans[3]);
        audio_state.compressor = audio::effects::Compressor::of(audio_state.mixer, 0.f, 1.f, 0.f);
    }

    audio::set_output(Shared<audio::Channel>::create(audio_state.compressor));

    audio_state.playback_data.in_channels = 1;
    audio_state.playback_data.samples.resize(audio::SAMPLE_RATE);
    {
        usize t = 1;
        bool p = false;
        usize n = 0;
        for (usize i = 0; i < audio::SAMPLE_RATE; i++) {
            if (n == t) {
                n = 0;
                if (p)
                    ++t;
                p = !p;
            }
            ++n;
            audio_state.playback_data.samples[i] =
                (1.f - (f32)i / (f32)audio::SAMPLE_RATE) * (p ? 1.f : -1.f);
        }
    }

    auto flatshaded_pipeline = Shared<render::Pipeline>::create(
        render::Pipeline::create(PIPELINE_CREATE_ARGS(flatshaded, flatshaded, sg_query_backend()))
            .unwrap());
    auto dirlight_pipeline = Shared<render::Pipeline>::create(
        render::Pipeline::create(PIPELINE_CREATE_ARGS(dirlight, dirlight, sg_query_backend()))
            .unwrap());
    GfxState state = GfxState{
        .framebuffer = render::Framebuffer::create({512, 512}).unwrap(),
        .dirlight_framebuffer = render::Framebuffer::create({1024, 1024}).unwrap(),
        .color_mesh = render::Mesh::create_quad(Vec3(-0.5f, -0.5f, 0), Vec2(1.f), true).unwrap(),
        .white_mesh = render::Mesh::create_plane(Vec3(-4.f, -1.f, -4.f), Vec2(8.f), false).unwrap(),
        .sphere_mesh = render::Mesh::create_sphere(Vec3(0.f, 1.f, 0.f), 0.5f).unwrap(),
        .rect_mesh = render::Mesh::create_rect_prism(Vec3(-0.5f, -0.5f, -0.5f), Vec3(1.f)).unwrap(),
        .flatshaded_material = render::Material::create(flatshaded_pipeline).unwrap(),
        .dirlight_material = render::Material::create(dirlight_pipeline).unwrap(),
        .test_diffuse = Shared<render::Image>::create(render::Image::create_xor(5).unwrap()),
        .test_normal = Shared<render::Image>::create(
            render::Image::create_fill(Vec2(32, 32), 128, 128, 255, 255).unwrap()),
        .face_diffuse = Shared<render::Image>::create(
            render::Image::create_bmp(Span<u8>(src_builtin_face_bmp)).unwrap()),
        .face_normal = Shared<render::Image>::create(
            render::Image::create_bmp(Span<u8>(src_builtin_face_normal_bmp)).unwrap()),
        .sampler = std::make_shared<render::Sampler>(
            render::Sampler::create(render::Sampler::Filter::NEAREST,
                                    render::Sampler::Border::BLACK, render::Sampler::Wrap::REPEAT)
                .unwrap()),
        .dirlight_sampler = std::make_shared<render::Sampler>(
            render::Sampler::create(render::Sampler::Filter::NEAREST,
                                    render::Sampler::Border::BLACK, render::Sampler::Wrap::CLAMP)
                .unwrap())};
    gfx.emplace(std::move(state));

    simgui_desc_t imgui_desc{};
    imgui_desc.logger.func = slog_func;
    simgui_setup(&imgui_desc);

    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImGui::GetIO().Fonts->AddFontDefaultVector();

    reset_lua_state();

    camera_position = {0.f, 0.f, 0.f};
    camera_rotation = 0.f;
    game_time = 0.f;
}

void show_menu() {
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Windows")) {
            ImGui::MenuItem("Demo", nullptr, &gui_state.demo);
            ImGui::MenuItem("Console", nullptr, &gui_state.console);
            ImGui::MenuItem("Audio Control", nullptr, &gui_state.audio_control);
            ImGui::MenuItem("Input", nullptr, &gui_state.input);
            ImGui::MenuItem("Viewport", nullptr, &gui_state.viewport);
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
}

void show_audio_control() {
    if (ImGui::Begin("Audio Control", &gui_state.audio_control)) {
        static f32 wave_gains[4] = {0.f, 0.f, 0.f, 0.f};
        static f32 wave_pans[4] = {0.5f, 0.5f, 0.5f, 0.5f};
        ImGui::SliderFloat4("Wave Gains", wave_gains, -60.f, 20.f, "%.2fdB",
                            ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_NoRoundToFormat);
        ImGui::SliderFloat4("Wave Pans", wave_pans, 0.f, 1.f);
        static f32 compressor_threshold = 0.5f;
        static f32 compressor_ratio = 1.f;
        static f32 compressor_knee = 0.1f;
        ImGui::SliderFloat("Compressor Threshold", &compressor_threshold, -60.f, 20.f, "%.2fdB",
                           ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_NoRoundToFormat);
        ImGui::SliderFloat("Compressor Ratio", &compressor_ratio, 1.f, 20.f);
        ImGui::SliderFloat("Compressor Knee", &compressor_knee, -60.f, 20.f, "%.2fdB",
                           ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_NoRoundToFormat);
        static bool play = false;
        ImGui::Checkbox("Play", &play);
        audio_state.wave_pauses[0]->set_paused(!play);
        audio_state.wave_pauses[1]->set_paused(!play);
        audio_state.wave_pauses[2]->set_paused(!play);
        audio_state.wave_pauses[3]->set_paused(!play);
        audio_state.wave_gains[0]->set_gain(wave_gains[0]);
        audio_state.wave_gains[1]->set_gain(wave_gains[1]);
        audio_state.wave_gains[2]->set_gain(wave_gains[2]);
        audio_state.wave_gains[3]->set_gain(wave_gains[3]);
        audio_state.wave_pans[0]->set_pan(wave_pans[0]);
        audio_state.wave_pans[1]->set_pan(wave_pans[1]);
        audio_state.wave_pans[2]->set_pan(wave_pans[2]);
        audio_state.wave_pans[3]->set_pan(wave_pans[3]);
        audio_state.compressor->set_threshold(compressor_threshold);
        audio_state.compressor->set_ratio(compressor_ratio);
        audio_state.compressor->set_knee(compressor_knee);

        static f32 test_pan = 0.5f;
        static f32 test_gain = 0.3f;
        ImGui::SliderFloat("Test Sample Pan", &test_pan, 0.f, 1.f);
        ImGui::SliderFloat("Test Sample Gain", &test_gain, 0.f, 1.f);
        if (ImGui::Button("Play Test Sample")) {
            play = false;
            audio_state.mixer->add(audio::effects::Pan::of(
                audio::effects::Volume::of(
                    audio::playback::Playback::from(audio_state.playback_data), test_gain),
                test_pan));
        }

        ImGui::Separator();

        static bool edge_max = true;
        static f32 edge = 0.f;
        static bool positive_slope = true;
        static f32 edge_sensitivity = 1e-2f;
        static f32 collection_frequency = 440.f;
        ImGui::Checkbox("Edge Trigger on max", &edge_max);
        if (!edge_max) {
            ImGui::SliderFloat("Edge Trigger", &edge, -1.f, 1.f);
            ImGui::Checkbox("Trigger on positive slope", &positive_slope);
        }
        ImGui::SliderFloat("Edge Sensitivity", &edge_sensitivity, 1e-3f, 1e-1f);
        ImGui::SliderFloat("Collection Frequency", &collection_frequency, 1.f, 880.f, "%.0fhz");

        usize sample_count = audio::SAMPLE_RATE / collection_frequency;

        Vector<f32> output = audio::get_output();
        if constexpr (audio::NUM_CHANNELS == 2) {
            static bool channel_select = false;
            ImGui::Checkbox("Channel Select", &channel_select);
            bool erase_next = channel_select;
            std::erase_if(output, [&erase_next](const f32) {
                erase_next = !erase_next;
                return erase_next;
            });
        }
        f32 max = *std::max_element(output.begin(), output.end());
        f32 min = *std::min_element(output.begin(), output.end());
        usize start = 0;
        for (usize i = 0; i < output.size() - 1; i++) {
            if (near(output[i], edge_max ? max : edge, edge_sensitivity) &&
                (edge_max || !positive_slope || output[i] < output[i + 1])) {
                start = i;
                break;
            }
        }
        String s =
            std::format("Max: {:.3f} ({:.3f}dB) | Min: {:.3f} ({:.3f}dB)", max,
                        audio::lin_to_db(std::abs(max)), min, audio::lin_to_db(std::abs(min)));
        f32 height = std::max(ImGui::GetContentRegionAvail().y, 80.f);
        usize count = output.size() - start < sample_count ? output.size() - start : sample_count;
        ImGui::PlotLines("Output", output.data() + start, count, 0, s.c_str(), -1.0f, 1.0f,
                         ImVec2(0, height));
    }
    ImGui::End();
}

Option<Vec2> show_viewport() {
    Option<Vec2> size;
    if (ImGui::Begin("Viewport", &gui_state.viewport)) {
        ImGui::Text("Size: {%.0f, %.0f}", gfx->framebuffer.get_size().x,
                    gfx->framebuffer.get_size().y);
        ImGui::Text("Aspect: %.3f", gfx->framebuffer.get_aspect());
        Vec2 region = ImGui::GetContentRegionAvail();
        Vec2 uv0 = sg_query_features().origin_top_left ? Vec2(0, 0) : Vec2(0, 1);
        Vec2 uv1 = sg_query_features().origin_top_left ? Vec2(1, 1) : Vec2(1, 0);
        ImGui::Image(simgui_imtextureid(gfx->framebuffer._get_color()->_get_tex_view()), region,
                     uv0, uv1);
        size = region;
    }
    ImGui::End();
    return size;
}

void show_input() {
    if (ImGui::Begin("Input", &gui_state.input)) {
        ImGui::Text("Connected: %d", input::Gamepad::get(0).connected());
        if (input::Keyboard::get().down(input::Key::Space)) {
            ImGui::Text("Space pressed");
        }
        if (input::Gamepad::get(0).down(input::ButtonName::LeftBottom)) {
            ImGui::Text("LeftBottom pressed");
        }
        if (ImGui::BeginChild("Axes (0, 1)")) {
            f32 x = input::Gamepad::get(0).axis(input::AxisName::LeftHorizontal);
            f32 y = input::Gamepad::get(0).axis(input::AxisName::LeftVertical);
            ImGui::Text("Axis 0: %.3f", x);
            ImGui::Text("Axis 1: %.3f", y);
            ImDrawList *draw_list = ImGui::GetWindowDrawList();
            ImU32 col_a = ImGui::GetColorU32(IM_COL32(0, 0, 0, 255));
            ImU32 col_b = ImGui::GetColorU32(IM_COL32(255, 255, 255, 255));
            const Vec2 p = ImGui::GetCursorScreenPos();
            draw_list->AddRectFilled(p + Vec2(0, 0), p + Vec2(80, 80), col_a);
            draw_list->AddCircleFilled(p + Vec2(40.f + x * 40.f, 40.f + y * 40.f), 8.f, col_b);
            ImGui::Dummy(Vec2(80, 80));
            ImGui::Text("Camera: {%.3f, %.3f, %.3f}", camera_position.x, camera_position.y,
                        camera_position.z);
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

static void frame(void) {
    input::Keyboard::get().refresh();
    input::Gamepad::get(0).refresh();

    simgui_frame_desc_t imgui_fdesc{
        .width = sapp_width(),
        .height = sapp_height(),
        .delta_time = sapp_frame_duration(),
        .dpi_scale = sapp_dpi_scale(),
    };
    simgui_new_frame(&imgui_fdesc);

    ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);

    game_time += sapp_frame_duration_unfiltered();
    f32 deltatime = sapp_frame_duration_unfiltered();
    input::Gamepad &gp = input::Gamepad::get(0);
    input::Keyboard &kb = input::Keyboard::get();
    Vec3 pos_input = Vec3(deadband(gp.axis(input::AxisName::LeftHorizontal), 0.1f),
                          deadband(-gp.axis(input::AxisName::RightVertical), 0.1f),
                          deadband(gp.axis(input::AxisName::LeftVertical), 0.1f));
    pos_input += Vec3(kb.axis(input::Key::D, input::Key::A), kb.axis(input::Key::E, input::Key::Q),
                      kb.axis(input::Key::S, input::Key::W));
    Vec2 rot_input = Vec2(deadband(-gp.axis(input::AxisName::RightHorizontal), 0.1f),
                          deadband(-gp.axis(input::AxisName::RightVertical), 0.1f));
    rot_input += Vec2(kb.axis(input::Key::Up, input::Key::Down),
                      kb.axis(input::Key::Left, input::Key::Right));

    camera_position +=
        deltatime * Vec3((rotate(Vec3(0.f, 1.f, 0.f), camera_rotation.y) * Vec4(pos_input, 1.f)));
    camera_rotation += deltatime * rot_input;

    f32 aspect = gfx->framebuffer.get_aspect();
    Mat4 quad_model = rotate(translate(Vec3(0.f, 0.f, 3.f)), Vec3(0.f, 1.f, 0.f), game_time);
    Mat4 quad_normal = quad_model.inverse_transpose();
    Mat4 floor_model = Mat4();
    Mat4 floor_normal = floor_model.inverse_transpose();
    Mat4 sphere_model = rotate(translate(Vec3(2.f, 0.f, 3.f)), Vec3(0.f, 1.f, 0.f), game_time);
    Mat4 sphere_normal = sphere_model.inverse_transpose();
    Mat4 rect_model = translate(Vec3(-2.f, 0.f, 3.f));
    Mat4 rect_normal = rect_model.inverse_transpose();
    Mat4 view = translate(rotate(rotate(Vec3(1.f, 0.f, 0.f), -camera_rotation.x),
                                 Vec3(0.f, 1.f, 0.f), -camera_rotation.y),
                          -camera_position);
    Mat4 projection = perspective(1.047f, aspect, 0.05f, 20.f);

    Vec3 sun_dir(std::cos(game_time), 1.f, std::sin(game_time));
    Mat4 light_view = look_at(Vec3(), -sun_dir, Vec3(0.f, 1.f, 0.f));
    Mat4 light_projection = ortho(-10.f, 10.f, -10.f, 10.f, -10.f, 10.f);

    show_menu();
    if (gui_state.demo)
        ImGui::ShowDemoWindow();
    if (gui_state.console)
        show_console();
    if (gui_state.audio_control)
        show_audio_control();
    if (gui_state.viewport)
        if (auto size = show_viewport(); size)
            gfx->framebuffer.resize(*size);
    if (gui_state.input)
        show_input();

    render::PassOpt dirlight_opt{.framebuffer = gfx->dirlight_framebuffer};
    render::pass(
        [&]() {
            gfx->dirlight_material.set_uniform(light_view, "vs_params", "view");
            gfx->dirlight_material.set_uniform(light_projection, "vs_params", "projection");

            gfx->dirlight_material.set_uniform(quad_model, "vs_params", "model");
            render::draw(gfx->dirlight_material, gfx->color_mesh).unwrap();

            gfx->dirlight_material.set_uniform(floor_model, "vs_params", "model");
            render::draw(gfx->dirlight_material, gfx->white_mesh).unwrap();

            gfx->dirlight_material.set_uniform(sphere_model, "vs_params", "model");
            render::draw(gfx->dirlight_material, gfx->sphere_mesh).unwrap();

            gfx->dirlight_material.set_uniform(rect_model, "vs_params", "model");
            render::draw(gfx->dirlight_material, gfx->rect_mesh).unwrap();
        },
        dirlight_opt)
        .expect("[RENDER] Dirlight Pass Error");

    render::PassOpt frame_opt{.clear_color = Vec4(0.5f, 0.5f, 0.5f, 1.0f),
                              .framebuffer = gfx->framebuffer};
    Array<Vec4, 2> light_poslens = {
        Vec4(2.f * std::sin(game_time), 1.f, 2.f * std::cos(game_time), 8.f),
        Vec4(-3.f * std::cos(game_time), 2.f, -3.f * std::sin(game_time), 10.f),
    };
    render::pass(
        [&]() {
            gfx->flatshaded_material.set_uniform(game_time, "fs_params", "time");
            gfx->flatshaded_material.set_uniform(sun_dir, "fs_params", "sun_dir");
            gfx->flatshaded_material.set_uniform(Vec4(0.5f, 0.6f, 0.7f, 0.7f), "fs_params",
                                                 "sun_color");
            gfx->flatshaded_material.set_uniform(light_view, "fs_params", "sun_view");
            gfx->flatshaded_material.set_uniform(light_projection, "fs_params", "sun_proj");
            gfx->flatshaded_material.set_uniform(Vec4(0.05f, 0.1f, 0.15f, 1.f), "fs_params",
                                                 "ambient_color");
            gfx->flatshaded_material.set_uniform((i32)light_poslens.size(), "fs_params",
                                                 "light_count");
            for (usize i = 0; i < light_poslens.size(); i++) {
                gfx->flatshaded_material.set_array_uniform(light_poslens[i], i, "fs_params",
                                                           "light_poslen");
                gfx->flatshaded_material.set_array_uniform(Vec4(0.8f, 0.5f, 0.2f, 1.f), i,
                                                           "fs_params", "light_color");
            }
            gfx->flatshaded_material.set_uniform(sg_query_features().origin_top_left ? 0 : 1,
                                                 "fs_params", "flip_uv");

            gfx->flatshaded_material.set_texture(gfx->test_diffuse, "tex_diffuse");
            gfx->flatshaded_material.set_texture(gfx->test_normal, "tex_normal");
            gfx->flatshaded_material.set_sampler(gfx->sampler, "smp");
            gfx->flatshaded_material.set_texture(gfx->dirlight_framebuffer._get_depth(),
                                                 "sun_depth");
            gfx->flatshaded_material.set_sampler(gfx->dirlight_sampler, "sun_smp");

            gfx->flatshaded_material.set_uniform(view, "vs_params", "view");
            gfx->flatshaded_material.set_uniform(projection, "vs_params", "projection");

            gfx->flatshaded_material.set_uniform(quad_model, "vs_params", "model");
            gfx->flatshaded_material.set_uniform(quad_normal, "vs_params", "normal_matrix");
            render::draw(gfx->flatshaded_material, gfx->color_mesh).unwrap();

            gfx->flatshaded_material.set_uniform(floor_model, "vs_params", "model");
            gfx->flatshaded_material.set_uniform(floor_normal, "vs_params", "normal_matrix");
            render::draw(gfx->flatshaded_material, gfx->white_mesh).unwrap();

            gfx->flatshaded_material.set_texture(gfx->face_diffuse, "tex_diffuse");
            gfx->flatshaded_material.set_texture(gfx->face_normal, "tex_normal");

            gfx->flatshaded_material.set_uniform(sphere_model, "vs_params", "model");
            gfx->flatshaded_material.set_uniform(sphere_normal, "vs_params", "normal_matrix");
            render::draw(gfx->flatshaded_material, gfx->sphere_mesh).unwrap();

            gfx->flatshaded_material.set_uniform(rect_model, "vs_params", "model");
            gfx->flatshaded_material.set_uniform(rect_normal, "vs_params", "normal_matrix");
            render::draw(gfx->flatshaded_material, gfx->rect_mesh).unwrap();
        },
        frame_opt)
        .expect("[RENDER] Pass Error");

    render::pass([]() { simgui_render(); }).expect("[RENDER] Pass Error");

    render::present().expect("[RENDER] Present Error");
}

static void cleanup(void) {
    simgui_shutdown();

    gfx.reset();

    render::cleanup().expect("[RENDER] Cleanup Error");
    audio::cleanup().expect("[AUDIO] Cleanup Error");
}

static void event(const sapp_event *event) {
    simgui_handle_event(event);
    input::Keyboard::get().process_event(*event);
    if (event->type == SAPP_EVENTTYPE_KEY_DOWN) {
        if (event->modifiers & SAPP_MODIFIER_ALT && event->key_code == SAPP_KEYCODE_ENTER)
            sapp_toggle_fullscreen();
        if (event->modifiers & SAPP_MODIFIER_ALT && event->key_code == SAPP_KEYCODE_Q)
            sapp_request_quit();
    }
}

sapp_desc sokol_main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    return sapp_desc{
        .init_cb = init,
        .frame_cb = frame,
        .cleanup_cb = cleanup,
        .event_cb = event,
        .width = 1920,
        .height = 1080,
        .sample_count = 1,
        .high_dpi = true,
        .window_title = "Simulator",
        .icon = {.sokol_default = true},
        .logger = {.func = slog_func},
        .html5 = {.ask_leave_site = true},
    };
}
