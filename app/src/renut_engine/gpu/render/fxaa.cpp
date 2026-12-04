#include "renut_engine/gpu/render/fxaa.h"

#include <memory>

#include <plume_render_interface.h>
#include <plume_render_interface_builders.h>

#include "renut_engine/gpu/banjo_renut_tuning.h"
#include "renut_engine/gpu/backend/backend.h"
#include "renut_engine/gpu/backend/video.h"
#include "renut_engine/gpu/log.h"
#include "renut_engine/gpu/render/surfaces.h"
#include "renut_engine/gpu/render/textures.h"

#include "host_shaders/smaa_vs.spirv.h"
#include "host_shaders/ui_upscale_ps.spirv.h"
#include "host_shaders/fxaa_ps.spirv.h"
#if defined(PLUME_DEKO3D)
#include "host_shaders/smaa_vs.deko3d.h"
#include "host_shaders/ui_upscale_ps.deko3d.h"
#include "host_shaders/fxaa_ps.deko3d.h"
#endif
#if defined(_WIN32)
#include "host_shaders/smaa_vs.dxil.h"
#include "host_shaders/ui_upscale_ps.dxil.h"
#include "host_shaders/fxaa_ps.dxil.h"
#endif

namespace renut::gpu {

namespace {

struct FxaaState {
  bool shaders_tried = false;
  std::unique_ptr<plume::RenderShader> vs;
  std::unique_ptr<plume::RenderShader> copy_ps;
  std::unique_ptr<plume::RenderShader> fxaa_ps;

  plume::RenderFormat pipeline_format = plume::RenderFormat::UNKNOWN;
  std::unique_ptr<plume::RenderPipeline> copy_pipeline;
  std::unique_ptr<plume::RenderPipeline> fxaa_pipeline;

  uint32_t width = 0, height = 0;
  plume::RenderFormat format = plume::RenderFormat::UNKNOWN;
  std::unique_ptr<plume::RenderTexture> src_tex;
  plume::RenderTextureDesc src_desc;
  plume::RenderTextureLayout src_layout = plume::RenderTextureLayout::UNKNOWN;
  std::unique_ptr<plume::RenderTextureView> src_view;
  uint32_t src_slot = UINT32_MAX;
  std::unique_ptr<plume::RenderFramebuffer> src_fb;

  uint64_t last_frame = UINT64_MAX;
} g_fxaa;

bool EnsureFxaaResourcesLocked(VideoState &s, uint32_t w, uint32_t h, plume::RenderFormat fmt) {
  auto &f = g_fxaa;
  if (!f.shaders_tried) {
    f.shaders_tried = true;
    f.vs = CreateHostShader(s.device.get(), RENUT_HOST_SHADER(smaa_vs), "smaa_vs");
    f.copy_ps = CreateHostShader(s.device.get(), RENUT_HOST_SHADER(ui_upscale_ps), "ui_upscale_ps");
    f.fxaa_ps = CreateHostShader(s.device.get(), RENUT_HOST_SHADER(fxaa_ps), "fxaa_ps");
  }
  if (!f.vs || !f.copy_ps || !f.fxaa_ps)
    return false;

  if (!f.copy_pipeline || !f.fxaa_pipeline || f.pipeline_format != fmt) {
    if (f.copy_pipeline)
      f.copy_pipeline.reset();
    if (f.fxaa_pipeline)
      f.fxaa_pipeline.reset();
    plume::RenderGraphicsPipelineDesc desc;
    desc.pipelineLayout = s.utility_layout.get();
    desc.vertexShader = f.vs.get();
    desc.pixelShader = f.copy_ps.get();
    desc.primitiveTopology = plume::RenderPrimitiveTopology::TRIANGLE_LIST;
    desc.cullMode = plume::RenderCullMode::NONE;
    desc.renderTargetCount = 1;
    desc.renderTargetFormat[0] = fmt;
    desc.renderTargetBlend[0] = plume::RenderBlendDesc::Copy();
    f.copy_pipeline = s.device->createGraphicsPipeline(desc);
    desc.pixelShader = f.fxaa_ps.get();
    f.fxaa_pipeline = s.device->createGraphicsPipeline(desc);
    if (!f.copy_pipeline || !f.fxaa_pipeline) {
      f.copy_pipeline.reset();
      f.fxaa_pipeline.reset();
      f.pipeline_format = plume::RenderFormat::UNKNOWN;
      return false;
    }
    f.copy_pipeline->setName("fxaa copy");
    f.fxaa_pipeline->setName("fxaa resolve");
    f.pipeline_format = fmt;
  }

  if (f.src_tex && f.width == w && f.height == h && f.format == fmt)
    return true;

  if (f.src_fb)
    Video::RetireLocked(std::move(f.src_fb));
  if (f.src_view)
    Video::RetireLocked(std::move(f.src_view));
  if (f.src_slot != UINT32_MAX) {
    Video::FreeTextureSlotLocked(f.src_slot);
    f.src_slot = UINT32_MAX;
  }
  if (f.src_tex)
    Video::RetirePooledLocked(std::move(f.src_tex), f.src_desc);

  f.src_desc = plume::RenderTextureDesc::ColorTarget(w, h, fmt, plume::RenderMultisampling());
  f.src_tex = Video::TakePooledLocked(f.src_desc);
  if (!f.src_tex)
    f.src_tex = s.device->createTexture(f.src_desc);
  if (!f.src_tex)
    return false;
  f.src_tex->setName("fxaa src");
  f.src_layout = plume::RenderTextureLayout::UNKNOWN;

  f.src_view = f.src_tex->createTextureView(plume::RenderTextureViewDesc::Texture2D(fmt));
  f.src_slot = Video::AllocateTextureSlotLocked();
  const plume::RenderTexture *targets[] = {f.src_tex.get()};
  f.src_fb = s.device->createFramebuffer(plume::RenderFramebufferDesc(targets, 1));
  if (!f.src_view || f.src_slot == UINT32_MAX || !f.src_fb) {
    if (f.src_fb)
      Video::RetireLocked(std::move(f.src_fb));
    if (f.src_view)
      Video::RetireLocked(std::move(f.src_view));
    if (f.src_slot != UINT32_MAX) {
      Video::FreeTextureSlotLocked(f.src_slot);
      f.src_slot = UINT32_MAX;
    }
    Video::RetirePooledLocked(std::move(f.src_tex), f.src_desc);
    return false;
  }
  Video::SetTextureSlotLocked(f.src_slot, f.src_tex.get(), f.src_view.get());
  f.width = w;
  f.height = h;
  f.format = fmt;
  RGPU_INFO("[fxaa] temp target {}x{} (format {}, 1x, 1 surface)", w, h, int(fmt));
  return true;
}

void DrawFullscreenPass(plume::RenderCommandList *cmd, VideoState &s, plume::RenderFramebuffer *fb,
                        plume::RenderPipeline *pipeline, const UtilityPush &push, uint32_t w, uint32_t h) {
  cmd->setFramebuffer(fb);
  cmd->setViewports(plume::RenderViewport(0.0f, 0.0f, float(w), float(h)));
  cmd->setScissors(plume::RenderRect(0, 0, int32_t(w), int32_t(h)));
  cmd->setGraphicsPipelineLayout(s.utility_layout.get());
  cmd->setPipeline(pipeline);
  cmd->setGraphicsDescriptorSet(s.texture_set.get(), 0);
  cmd->setGraphicsDescriptorSet(s.sampler_set.get(), 1);
  cmd->setGraphicsPushConstants(0, &push, 0, sizeof(push));
  cmd->drawInstanced(3, 1, 0, 0);
}

}  // namespace

bool FxaaTargetMatches(uint64_t ps_hash, uint32_t blend0, const HostSurface *color0) {
  if (!color0 || ps_hash != 0x5EFC669E5554DD09ull)
    return false;
  if ((blend0 & 0x1FFF1FFFu) != 0x00010001u)
    return false;
  if (color0->samples != plume::RenderSampleCount::COUNT_1 || color0->width < 1280)
    return false;
  return color0->format == plume::RenderFormat::R8G8B8A8_UNORM ||
         color0->format == plume::RenderFormat::B8G8R8A8_UNORM;
}

bool FxaaAfterOpaquePs(uint64_t ps_hash, uint32_t blend0, const HostSurface *color0) {
  return banjo::renut_gpu::FxaaOn() && FxaaTargetMatches(ps_hash, blend0, color0);
}

bool FxaaRunLocked(HostSurface *surface) {
  if (!surface || !surface->texture || !banjo::renut_gpu::FxaaOn())
    return false;
  if (surface->samples != plume::RenderSampleCount::COUNT_1)
    return false;
  if (surface->format != plume::RenderFormat::R8G8B8A8_UNORM &&
      surface->format != plume::RenderFormat::B8G8R8A8_UNORM)
    return false;

  const uint64_t frame = TextureFrameLocked();
  if (g_fxaa.last_frame == frame)
    return false;

  VideoState &s = State();
  plume::RenderCommandList *cmd = s.command_list;
  if (!cmd || !s.utility_layout)
    return false;

  const uint32_t w = surface->scale.Size(surface->width);
  const uint32_t h = surface->scale.Size(surface->height);
  if (!w || !h)
    return false;

  const uint32_t surface_slot = SurfaceSampleSlotLocked(surface);
  if (surface_slot == UINT32_MAX)
    return false;

  HostSurface *const colors[] = {surface};
  plume::RenderFramebuffer *target_fb = GetFramebufferLocked(colors, 1, nullptr);
  if (!target_fb)
    return false;

  if (!EnsureFxaaResourcesLocked(s, w, h, surface->format))
    return false;

  // Pass 1: copy surface -> fxaa src on the 3D queue (no copy-engine idle stall on deko3d).
  TransitionSurfaceLocked(surface, plume::RenderTextureLayout::SHADER_READ);
  if (g_fxaa.src_layout != plume::RenderTextureLayout::COLOR_WRITE) {
    cmd->barriers(plume::RenderBarrierStage::GRAPHICS,
                  plume::RenderTextureBarrier(g_fxaa.src_tex.get(), plume::RenderTextureLayout::COLOR_WRITE));
    g_fxaa.src_layout = plume::RenderTextureLayout::COLOR_WRITE;
  }
  UtilityPush copy_push{};
  copy_push.texture_index = surface_slot;
  copy_push.sampler_index = kPointClampSamplerSlot;
  DrawFullscreenPass(cmd, s, g_fxaa.src_fb.get(), g_fxaa.copy_pipeline.get(), copy_push, w, h);

  // Pass 2: FXAA 3.11 back into surface (alpha preserved).
  cmd->barriers(plume::RenderBarrierStage::GRAPHICS,
                plume::RenderTextureBarrier(g_fxaa.src_tex.get(), plume::RenderTextureLayout::SHADER_READ));
  g_fxaa.src_layout = plume::RenderTextureLayout::SHADER_READ;
  TransitionSurfaceLocked(surface, plume::RenderTextureLayout::COLOR_WRITE);

  UtilityPush fxaa_push{};
  fxaa_push.texture_index = g_fxaa.src_slot;
  fxaa_push.sampler_index = kLinearClampSamplerSlot;
  fxaa_push.param0 = 1.0f / float(w);
  fxaa_push.param1 = 1.0f / float(h);
  DrawFullscreenPass(cmd, s, target_fb, g_fxaa.fxaa_pipeline.get(), fxaa_push, w, h);

  g_fxaa.last_frame = frame;
  banjo::renut_gpu::CountFxaa();
  return true;
}

}  // namespace renut::gpu
