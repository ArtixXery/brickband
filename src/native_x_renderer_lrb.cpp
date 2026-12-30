// lrb - NativeXRenderer: the game's D3D entry points and its D3D device and object layouts
// (docs/native-x-renderer.md). From TBRBRecomp's src/native_x_renderer_tbrb.cpp.
//
// The XDK Direct3D library (2.0.8276) is linked into default.xex at about 0x82495000-0x824B8000. It is the one of The
// Beatles: Rock Band, whose map was carried over: inside each of the library's objects every function keeps its distance
// to the others, and each was checked by the device fields it stores (scripts/map_d3d.py). The hooks only run the
// original function unless a NativeXRenderer feature is on.

#include "native_x_renderer_lrb.h"

#include "ark.h"

#include <native_x_renderer/hooks.h>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <vector>

// Draws. EndVertices (sub_824A0B58) is `[dev+48] = [dev+13444]`: inline_draw_end commits it and DrawVerticesUP's own.
NATIVE_X_RENDERER_HOOK(824A1950, DrawIndexedVertices)
NATIVE_X_RENDERER_HOOK(824A1560, DrawVertices)
NATIVE_X_RENDERER_HOOK(824A1000, DrawVerticesUP)
NATIVE_X_RENDERER_HOOK(824A0B68, BeginVertices)
NATIVE_X_RENDERER_HOOK(824A1048, BeginIndexedVertices)

// Targets, clears, the resolve, tiling.
NATIVE_X_RENDERER_HOOK(8249F190, SetRenderTarget)
NATIVE_X_RENDERER_HOOK(8249F4E0, SetDepthStencilSurface)
NATIVE_X_RENDERER_HOOK(824A0A98, Clear)
NATIVE_X_RENDERER_HOOK(824A0970, ClearF)
NATIVE_X_RENDERER_HOOK(824A9D28, Resolve)
NATIVE_X_RENDERER_HOOK(824A8D30, BeginTiling)
NATIVE_X_RENDERER_HOOK(824A90A0, EndTiling)
NATIVE_X_RENDERER_HOOK(824A8BC0, SetPredication)
NATIVE_X_RENDERER_HOOK(8249F060, SetViewport)
NATIVE_X_RENDERER_HOOK(8249E830, SetScissorRect)

// Shaders, vertex input, textures, constants.
NATIVE_X_RENDERER_HOOK(824A3C28, SetVertexShader)
NATIVE_X_RENDERER_HOOK(824A3A68, SetPixelShader)
NATIVE_X_RENDERER_HOOK(824A3DF8, SetVertexDeclaration)
NATIVE_X_RENDERER_HOOK(8249E928, SetStreamSource)
NATIVE_X_RENDERER_HOOK(8249EA48, SetIndices)
NATIVE_X_RENDERER_HOOK(82498E90, SetTexture)
NATIVE_X_RENDERER_HOOK(824A36D0, SetVertexShaderConstantF)
NATIVE_X_RENDERER_HOOK(824A37A8, SetPixelShaderConstantF)

// Resources the CPU writes or reads.
NATIVE_X_RENDERER_HOOK(82496D50, VertexBufferLock)
NATIVE_X_RENDERER_HOOK(82495D60, VertexBufferUnlock)
NATIVE_X_RENDERER_HOOK(82496DA0, IndexBufferLock)
NATIVE_X_RENDERER_HOOK(82495E20, IndexBufferUnlock)
NATIVE_X_RENDERER_HOOK(82496F20, TextureUnlock)
NATIVE_X_RENDERER_HOOK(824AE548, FlushCpuRange)
NATIVE_X_RENDERER_HOOK(82498110, TextureLock)

// Segments, GPR allocation, queries, the frame.
NATIVE_X_RENDERER_HOOK(824ADD98, KickSegment)
NATIVE_X_RENDERER_HOOK(824AD2D0, NewSegment)
NATIVE_X_RENDERER_HOOK(824A3F80, SetShaderGPRAllocation)
NATIVE_X_RENDERER_HOOK(82499C18, QueryIssue)
NATIVE_X_RENDERER_HOOK(82499EA0, QueryGetData)
NATIVE_X_RENDERER_HOOK(824AB010, Swap)
NATIVE_X_RENDERER_HOOK(824AB440, Present)

namespace lrb {

const native_x_renderer::Profile& NativeXRendererProfile() {
  static const native_x_renderer::Profile profile = [] {
    native_x_renderer::Profile p;
    p.game = "LRB (575207F0)";
    p.xdk_version = "2.0.8276";
    p.output_width = 1280;
    p.output_height = 720;
    native_x_renderer::DeviceLayout& d = p.device;
    // Six dirty masks from +0, as Guitar Hero 5's: VS constants, PS constants, register groups and the program, fetch
    // slots (slot 0 in bit 31 of +24) and the 0x2280 group, the 0x2300/0x2380 groups with the clip planes and
    // bool/loop constants, the tile-dependent state.
    d.vs_constants_dirty = 0;
    d.ps_constants_dirty = 8;
    d.fetch_constants_dirty = 24;
    d.fetch_dirty_slot0_bit = 31;
    d.command_buffer_write = 48;
    d.fetch_constants = 1152;
    d.vs_float_constants = 1920;
    d.ps_float_constants = 6016;
    d.bool_loop_constants = 10112;
    d.register_groups = {{
        {10368, 0x2000, 16},
        {10444, 0x2100, 21},
        {10528, 0x2180, 5},
        {10548, 0x2200, 12},
        {10596, 0x2280, 21},
        {10680, 0x2300, 38},
        {10832, 0x2380, 8},
    }};
    d.fence_counter = 10908;
    d.write_back_block = 10896;
    d.flags = 10940;
    // The current objects, each read in this executable: SetVertexDeclaration stores +11824, SetIndices +12444,
    // SetRenderTarget and SetDepthStencilSurface +12448 / +12464, SetPixelShader / SetVertexShader +12700 / +12704,
    // the viewport's floats +12656, SetPredication +12716, BeginTiling +12756 (scripts/map_d3d.py).
    d.vertex_declaration = 11824;
    d.index_buffer = 12444;
    d.render_targets = 12448;
    d.depth_stencil = 12464;
    d.vertex_buffers = 12468;  // one pointer per stream
    d.textures = 12552;
    d.viewport = 12656;  // x, y, width, height, min z, max z (floats)
    d.pixel_shader = 12700;
    d.vertex_shader = 12704;
    d.predication_mask = 12716;
    d.tile_count = 12756;
    d.tile_rects = 12760;
    // DrawVerticesUP and EndVertices commit BeginVertices' / BeginIndexedVertices' packets with [dev+48] = [dev+13444].
    d.inline_draw_end = 13444;
    native_x_renderer::ObjectLayout& o = p.objects;
    o.texture_fetch = 28;
    o.surface_info = 24;
    o.surface_color_depth_info = 28;
    o.surface_size = 36;
    o.surface_width_minus_one = {18, 14};
    o.surface_height_minus_one = {3, 15};
    o.buffer_address = 24;
    o.buffer_size = 28;
    // Antialiasing (FXAA, SMAA) and ambient occlusion: the scene renderer resolves the 3D scene's depth (0x823AB1F4, flags
    // 0x14) and then its color (0x823AB224, flags 0x300), before the post-processing; the highway, the HUD and the menus are
    // drawn after it. Read in a frame's trace (docs/native-x-renderer.md).
    p.scene_resolve_caller = 0x823AB224;
    p.upscale_resolve_caller = 0x823AB224;
    p.ao_radius = 18.0f;  // inches, the engine's unit: Rock Band 2's
    // The engine's flares read last frame's occlusion queries, a new one per test, as in The Beatles: Rock Band.
    p.queries_answered_per_use = true;
    // The game's cameras are widened by AspectFactor() (src/widescreen.cpp): a screen of another shape is filled.
    p.widens_cameras = true;
    p.title_id = 0x575207F0;
    p.read_shader_archives = [](const std::filesystem::path& game_data_root,
                                const std::function<void(const uint8_t* data, size_t size)>& add) {
      std::vector<uint8_t> shaders;
      if (lrb::ReadArkFile(game_data_root, "./xbox_shaders", shaders)) add(shaders.data(), shaders.size());
    };
    return p;
  }();
  return profile;
}

}  // namespace lrb
