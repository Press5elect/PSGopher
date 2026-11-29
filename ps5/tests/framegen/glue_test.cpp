// PSGopher - frame generation's wiring (ps5/framegen/psgopher_framegen.hpp) through parallel-rdp's
// Granite on the PC's Vulkan (lavapipe), as render_frame drives it on the console: a "scanout"
// picture each VI, a new VI origin every other one (a game at 30 a second), the picture given to
// the presentation read back. A white square moves 64 pixels a game picture: the made pictures
// must have it halfway.
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
#include "context.hpp"
#include "device.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static uint32_t psgopher_vi_origin;
static int s_failed = 0;
static void psgopher_say(const char *format, ...) {
  va_list args;
  va_start(args, format);
  std::vprintf(format, args);
  va_end(args);
  std::printf("\n");
}
static Vulkan::Device *g_device;
static void psgopher_framegen_wait_idle() {
  g_device->wait_idle();
}
#include "psgopher_framegen.hpp"

#define CHECK(c, ...)                                                                                                  \
  do {                                                                                                                 \
    if (!(c)) {                                                                                                        \
      std::printf("FAIL: " __VA_ARGS__);                                                                               \
      std::printf("\n");                                                                                               \
      s_failed++;                                                                                                      \
    }                                                                                                                  \
  } while (0)

static const unsigned SQUARE = 128, STEP = 64;

// a picture: grey, a white square at x with a black cross in it, to be matched by (as parallel-rdp's
// scanout leaves it: sampled, read-only)
static Vulkan::ImageHandle picture(Vulkan::Device &device, unsigned w, unsigned h, unsigned x) {
  std::vector<uint32_t> pixels(size_t(w) * h, 0xff404040u);
  for (unsigned y = h / 2 - SQUARE / 2; y < h / 2 + SQUARE / 2; y++)
    for (unsigned i = x; i < x + SQUARE && i < w; i++)
      pixels[size_t(y) * w + i] = ((i - x) % 32 < 4 || (y % 32) < 4) ? 0xff000000u : 0xffffffffu;
  auto info = Vulkan::ImageCreateInfo::immutable_2d_image(w, h, VK_FORMAT_R8G8B8A8_UNORM);
  info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  info.misc = Vulkan::IMAGE_MISC_MUTABLE_SRGB_BIT; // (as the scanout's)
  Vulkan::ImageInitialData data = {pixels.data(), 0, 0};
  return device.create_image(info, &data);
}

// where the square is in a picture on the middle row: its first and last white column
static void square_at(Vulkan::Device &device, Vulkan::Image &image, bool general, unsigned *first, unsigned *last) {
  const unsigned w = image.get_width(), h = image.get_height();
  Vulkan::BufferCreateInfo b = {};
  b.domain = Vulkan::BufferDomain::CachedHost;
  b.size = VkDeviceSize(w) * 4;
  b.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
  auto buffer = device.create_buffer(b);
  auto cmd = device.request_command_buffer();
  const VkImageLayout layout = general ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  cmd->image_barrier(image, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                     VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
  cmd->copy_image_to_buffer(*buffer, image, 0, {0, int(h / 2 + 10), 0}, {w, 1, 1}, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1});
  cmd->image_barrier(image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout, VK_PIPELINE_STAGE_2_COPY_BIT, 0,
                     VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
  cmd->barrier(VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT,
               VK_ACCESS_2_HOST_READ_BIT);
  Vulkan::Fence fence;
  device.submit(cmd, &fence);
  fence->wait();
  auto *row = static_cast<const uint32_t *>(device.map_host_buffer(*buffer, Vulkan::MEMORY_ACCESS_READ_BIT));
  *first = ~0u, *last = 0;
  // (the square: what is not the grey background, its black lines too)
  for (unsigned x = 0; x < w; x++) {
    const uint32_t p = row[x];
    const int g = int(p & 0xff);
    if (g > 0x60 || g < 0x20) {
      *first = std::min(*first, x);
      *last = x;
    }
  }
  device.unmap_host_buffer(*buffer, Vulkan::MEMORY_ACCESS_READ_BIT);
}

int main(int argc, char **argv) {
  const unsigned w = argc > 1 ? unsigned(atoi(argv[1])) : 5120, h = argc > 2 ? unsigned(atoi(argv[2])) : 1920;
  if (!Vulkan::Context::init_loader(nullptr)) {
    std::printf("framegen glue: NOT RUN (no Vulkan loader)\n");
    return 0;
  }
  Vulkan::Context context;
  if (!context.init_instance_and_device(nullptr, 0, nullptr, 0)) {
    std::printf("framegen glue: NOT RUN (no Vulkan device)\n");
    return 0;
  }
  Vulkan::Device device;
  device.set_context(context);
  g_device = &device;
  psgopher_framegen_settings([](const char *name, const char *fallback) -> const char * {
    if (!std::strcmp(name, "PSGOPHER_FRAMEGEN_MODE"))
      return "on";
    const char *v = std::getenv(name);
    return v ? v : fallback;
  });

  // a game at 30 a second: a new picture (and origin) every other VI, the square STEP on each
  const unsigned vis = 12;
  std::vector<Vulkan::ImageHandle> pictures;
  for (unsigned f = 0; f <= vis / 2; f++)
    pictures.push_back(picture(device, w, h, 256 + f * STEP));
  unsigned made = 0, checked = 0;
  for (unsigned vi = 0; vi < vis; vi++) {
    const unsigned f = vi / 2;
    psgopher_vi_origin = 0x100000 + (f & 1) * 0x80000;
    Vulkan::ImageHandle shown = psgopher_framegen(device, pictures[f]);
    CHECK(shown, "VI %u: no picture", vi);
    if (!shown)
      break;
    const bool is_made = shown.get() == psg_fg.out.get();
    unsigned first, last;
    square_at(device, *shown, is_made, &first, &last);
    // made at the newest picture's VI, halfway from the one before: (f - 1) + 1/2 steps
    if (is_made) {
      made++;
      // (where the two pictures had it: its centre in between, at neither; how sharp the edges come out
      // is the flow's matter, Crux2's computefx_test's)
      const double before = 256 + (f - 1) * double(STEP) + (SQUARE - 1) / 2.0, after = before + STEP;
      const double centre = (double(first) + double(last)) / 2.0;
      std::printf("VI %u: made, the square at %u..%u (centre %.1f, between %.1f and %.1f)\n", vi, first, last, centre, before,
                  after);
      CHECK(first != ~0u && centre > before + 4 && centre < after - 4, "VI %u: the made picture's square is at %u..%u", vi,
            first, last);
      checked++;
    } else {
      std::printf("VI %u: %s, the square at %u..%u\n", vi, shown.get() == pictures[f].get() ? "the game's own" : "kept",
                  first, last);
    }
    device.next_frame_context();
  }
  CHECK(!psg_fg.failed, "frame generation failed: %s", psg_fg.flow.LastError());
  CHECK(made >= vis / 2 - 2, "only %u pictures made in %u VIs", made, vis);
  psgopher_framegen_release();
  std::printf("framegen glue: %u pictures made and checked at %ux%u, %d failed\n", checked, w, h, s_failed);
  return s_failed ? 1 : 0;
}
