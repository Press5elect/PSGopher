// PSGopher - the lockstep harness's renderer (`lockstep render`): parallel-rdp on the PC's Vulkan
// (lavapipe), fed the RDP commands and VI registers the candidate core makes (core/ui.rs's
// RENDER_* hooks), and frame generation (ps5/framegen/psgopher_framegen.hpp) on its pictures as
// render_frame drives it on the console. The pictures shown, the game's and the made ones, are
// written as PPM files; with the debug view, the composite's decisions are counted.
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
#include "context.hpp"
#include "device.hpp"
#include "rdp_device.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static uint32_t psgopher_vi_origin;
static void psgopher_say(const char *format, ...) {
  va_list args;
  va_start(args, format);
  std::fprintf(stderr, "render: ");
  std::vfprintf(stderr, format, args);
  va_end(args);
  std::fprintf(stderr, "\n");
}
static Vulkan::Device *g_device;
static void psgopher_framegen_wait_idle() {
  if (g_device)
    g_device->wait_idle();
}
#include "psgopher_framegen.hpp"

namespace {
Vulkan::Context *g_context;
RDP::CommandProcessor *g_rdp;
std::string g_out;
unsigned g_upscale = 1;
uint64_t g_vi = 0;
uint64_t g_first = 0, g_last = ~0ull; // the VIs written
bool g_framegen = false;
uint64_t g_kinds[6] = {};             // (debug view) mixed, both, newer, older, kept still, other
uint64_t g_made_pixels = 0;

void write_picture(Vulkan::Image &image, VkImageLayout layout, const char *kind) {
  auto &device = *g_device;
  const unsigned w = image.get_width(), h = image.get_height();
  Vulkan::BufferCreateInfo b = {};
  b.domain = Vulkan::BufferDomain::CachedHost;
  b.size = VkDeviceSize(w) * h * 4;
  b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  auto buffer = device.create_buffer(b);
  auto cmd = device.request_command_buffer();
  cmd->image_barrier(image, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                     VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
  cmd->copy_image_to_buffer(*buffer, image, 0, {0, 0, 0}, {w, h, 1}, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1});
  cmd->image_barrier(image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout, VK_PIPELINE_STAGE_2_COPY_BIT, 0,
                     VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
  cmd->barrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT,
               VK_ACCESS_2_HOST_READ_BIT);
  Vulkan::Fence fence;
  device.submit(cmd, &fence);
  fence->wait();
  auto *p = static_cast<const uint8_t *>(device.map_host_buffer(*buffer, Vulkan::MEMORY_ACCESS_READ_BIT));
  if (!std::strcmp(kind, "made") && psg_fg.flow.GetTuning().debugView) {
    for (size_t i = 0; i < size_t(w) * h; i++) {
      const uint8_t r = p[4 * i], g = p[4 * i + 1], bl = p[4 * i + 2];
      const int k = (r == g && g == bl) ? 0 : (r > 0 && g == 0 && bl == 0) ? 1 : (g > 0 && r == 0 && bl == 0) ? 2
                    : (bl > 0 && r == 0 && g == 0 && bl != 89) ? 3 : (bl == 89 && r == 0 && g == 0) ? 4 : 5;
      g_kinds[k]++;
    }
    g_made_pixels += size_t(w) * h;
  }
  if (!g_out.empty() && g_vi >= g_first && g_vi <= g_last) {
    char name[512];
    std::snprintf(name, sizeof(name), "%s/vi%04llu-%s.ppm", g_out.c_str(), (unsigned long long)g_vi, kind);
    if (FILE *f = std::fopen(name, "wb")) {
      std::fprintf(f, "P6\n%u %u\n255\n", w, h);
      std::vector<uint8_t> rgb(size_t(w) * h * 3);
      for (size_t i = 0; i < size_t(w) * h; i++)
        std::memcpy(&rgb[3 * i], &p[4 * i], 3);
      std::fwrite(rgb.data(), 1, rgb.size(), f);
      std::fclose(f);
    }
  }
  device.unmap_host_buffer(*buffer, Vulkan::MEMORY_ACCESS_READ_BIT);
}
} // namespace

extern "C" void lockstep_render_init(const uint8_t *rdram, size_t size) {
  if (g_rdp)
    return;
  if (!Vulkan::Context::init_loader(nullptr)) {
    std::fprintf(stderr, "render: no Vulkan loader\n");
    std::exit(2);
  }
  g_context = new Vulkan::Context;
  if (!g_context->init_instance_and_device(nullptr, 0, nullptr, 0)) {
    std::fprintf(stderr, "render: no Vulkan device\n");
    std::exit(2);
  }
  g_device = new Vulkan::Device;
  g_device->set_context(*g_context);
  if (const char *u = std::getenv("RENDER_UPSCALE"))
    g_upscale = unsigned(std::atoi(u));
  const uint32_t flags = g_upscale >= 8 ? RDP::COMMAND_PROCESSOR_FLAG_UPSCALING_8X_BIT
                         : g_upscale >= 4 ? RDP::COMMAND_PROCESSOR_FLAG_UPSCALING_4X_BIT
                         : g_upscale >= 2 ? RDP::COMMAND_PROCESSOR_FLAG_UPSCALING_2X_BIT
                                          : 0;
  g_rdp = new RDP::CommandProcessor(*g_device, const_cast<uint8_t *>(rdram), 0, size, size / 2, flags);
  if (!g_rdp->device_is_supported()) {
    std::fprintf(stderr, "render: parallel-rdp does not run on this device\n");
    std::exit(2);
  }
  if (const char *o = std::getenv("RENDER_OUT"))
    g_out = o;
  if (const char *r = std::getenv("RENDER_VIS")) // "first-last"
    std::sscanf(r, "%llu-%llu", (unsigned long long *)&g_first, (unsigned long long *)&g_last);
  g_framegen = std::getenv("RENDER_FRAMEGEN") != nullptr;
  psgopher_framegen_settings([](const char *name, const char *fallback) -> const char * {
    if (!std::strcmp(name, "PSGOPHER_FRAMEGEN_MODE"))
      return g_framegen ? "on" : "off";
    const char *v = std::getenv(name);
    return v ? v : fallback;
  });
  PS5ComputeFX::OpticalFlowFG::Tuning tuning;
  if (const char *s = std::getenv("RENDER_STILL"))
    tuning.stillLimit = float(std::atof(s)) / 255.0f;
  tuning.debugView = std::getenv("RENDER_DEBUG") != nullptr;
  psg_fg.flow.SetTuning(tuning);
  std::fprintf(stderr, "render: parallel-rdp at %ux, frame generation %s (still limit %.1f/255%s)\n", g_upscale,
               g_framegen ? "on" : "off", tuning.stillLimit * 255.0f, tuning.debugView ? ", the debug view" : "");
}

extern "C" void lockstep_render_command(const uint32_t *words, uint32_t count) {
  if (!g_rdp)
    return;
  const uint32_t command = (words[0] >> 24) & 63;
  if (command >= 8)
    g_rdp->enqueue_command(count, words);
  if (command == 0x29) // SyncFull: the RDP's writes in RDRAM before the CPU goes on
    g_rdp->wait_for_timeline(g_rdp->signal_timeline());
}

extern "C" void lockstep_render_vi(uint32_t reg, uint32_t value) {
  if (!g_rdp)
    return;
  if (RDP::VIRegister(reg) == RDP::VIRegister::Origin)
    psgopher_vi_origin = value;
  g_rdp->set_vi_register(RDP::VIRegister(reg), value);
}

extern "C" void lockstep_render_frame() {
  if (!g_rdp)
    return;
  RDP::ScanoutOptions options = {};
  options.persist_frame_on_invalid_input = true;
  options.blend_previous_frame = true;
  options.upscale_deinterlacing = false;
  Vulkan::ImageHandle image = g_rdp->scanout(options);
  static uint32_t last_origin = ~0u;
  const bool new_picture = psgopher_vi_origin != last_origin;
  last_origin = psgopher_vi_origin;
  if (image && !g_framegen) {
    // (frame generation off: the game's pictures, "game" when it handed over a new one, else "same")
    write_picture(*image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, new_picture ? "game" : "same");
  } else if (image) {
    Vulkan::ImageHandle shown = psgopher_framegen(*g_device, image);
    const bool made = shown.get() == psg_fg.out.get() && psg_fg.out;
    const bool kept = !made && shown.get() != image.get();
    write_picture(*shown, made ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                  made ? "made" : kept ? "kept" : "game");
  }
  g_device->next_frame_context();
  g_vi++;
}

extern "C" void lockstep_render_close() {
  if (g_framegen && g_made_pixels) {
    const char *names[6] = {"mixed in place (a double image where it moved)", "both pictures moved", "the newer alone",
                            "the older alone", "kept still (the still guard)", "other"};
    std::fprintf(stderr, "render: the composite's decisions over %llu made pixels:\n", (unsigned long long)g_made_pixels);
    for (int k = 0; k < 6; k++)
      std::fprintf(stderr, "render:   %-48s %6.2f%%\n", names[k], 100.0 * double(g_kinds[k]) / double(g_made_pixels));
  }
  if (g_rdp) {
    psgopher_framegen_release();
    delete g_rdp;
    g_rdp = nullptr;
  }
}
