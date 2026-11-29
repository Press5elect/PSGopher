// PSGopher - frame generation in parallel-rdp's presentation: Crux2's PS5ComputeFX::OpticalFlowFG
// and PS5FrameGen::Pacer (this folder) driven from render_frame (vendor/gopher64's interface.cpp,
// in ps5/patches/gopher64/ps5.patch), and from ps5/tests/framegen/glue_test.cpp on the PC.
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
//
// The includer has Granite's Vulkan::Device, psgopher_say(const char *, ...),
// psgopher_framegen_wait_idle() and psgopher_vi_origin (the last VI origin register written), and
// includes this once.
#pragma once
#include "ps5_compute_fx.h"
#include "ps5_framegen_pacer.h"
#include "framegen.h" // MihawkGen (third_party/mihawkgen)

const void *psgopher_mihawkgen_network(size_t *size); // (psgopher_mihawkgen_model.cpp)
// Frame generation (BENCH > Video, Frame Generation; off by default: PSGOPHER_FRAMEGEN_MODE).
// Crux2's (Press5elect): a game that draws 30 (or 20) pictures a second shows each for two (or
// three) VIs, and the repeats are replaced by pictures made between the last two new ones by
// PS5ComputeFX::OpticalFlowFG (AMD's FSR 3 optical flow and Crux2's passes, ps5/framegen); which
// picture goes out at each VI, and when between the two, is Crux2's PS5FrameGen::Pacer. A new
// picture is a new VI origin (the game handed over another framebuffer). Everything is shown a VI
// later than without while pictures are made; a game at 60 is left as it is.
static struct {
  bool on = false;
  PS5ComputeFX::Quality quality = PS5ComputeFX::Quality::Balanced;
  PS5ComputeFX::OpticalFlowFG flow;
  // the method: 0 MihawkGen (Mihawk's trained network, the default), 1 AMD FSR 3's optical flow
  // and Crux2's passes. On a probe of a 30 a second game with much movement, each picture made
  // from the one before and the one after against the real one: MihawkGen 38.5 dB (22.9 where it
  // moved), the optical flow 37.4 (21.8), the two mixed 36.8 (19.3); the flow tore moving things
  // in front of others where MihawkGen did not (ps5/tests/framegen, `--eval`).
  int method = 0;
  fg_context *mihawk = nullptr;
  uint32_t mihawk_slots = 1;
  bool failed = false;
  PS5FrameGen::Pacer pacer;
  Vulkan::ImageHandle frames[2]; // copies of the last two new pictures
  unsigned newest = 0, count = 0;
  Vulkan::ImageHandle out;       // the picture made
  // the three images' views for the module, made here: Granite makes none for an image only sampled or
  // written as storage when the driver has VK_EXT_descriptor_heap (RADV on the console), its own
  // descriptors then going straight into the heap
  VkImageView frame_views[2] = {}, out_view = VK_NULL_HANDLE;
  Vulkan::Device *views_device = nullptr;
  bool out_written = false;      // (UNDEFINED until the first record)
  uint32_t last_origin = 0;
  uint64_t made = 0, own = 0;
  uint32_t said = ~0u, says = 0;
} psg_fg;

// the settings (rdp_init, with its word() reader)
template <typename Word> static void psgopher_framegen_settings(Word word) {
    psg_fg.on = !strcmp(word("PSGOPHER_FRAMEGEN_MODE", "off"), "on");
    psg_fg.method = !strcmp(word("PSGOPHER_FRAMEGEN_METHOD", "mihawkgen"), "flow") ? 1 : 0;
    const char *q = word("PSGOPHER_FRAMEGEN_QUALITY", "balanced");
    psg_fg.quality = !strcmp(q, "performance") ? PS5ComputeFX::Quality::Performance
                     : !strcmp(q, "best")      ? PS5ComputeFX::Quality::Best
                                               : PS5ComputeFX::Quality::Balanced;
    psg_fg.failed = false;
    psg_fg.said = ~0u;
    psg_fg.says = 0;
    if (!psg_fg.on)
      psgopher_say("video: frame generation off");
    else if (psg_fg.method == 0)
      psgopher_say("video: frame generation on (MihawkGen: Mihawk's trained network)");
    else
      psgopher_say("video: frame generation on (AMD FSR 3 optical flow and Crux2's passes, %s)",
                   q[0] == 'p' ? "performance" : q[0] == 'b' && q[1] == 'e' ? "best" : "balanced");
}

// a plain 2D view of a Granite image, for the module (VK_NULL_HANDLE when it cannot be made)
static VkImageView psgopher_framegen_view(Vulkan::Device &device, const Vulkan::Image &image, VkImageUsageFlags usage) {
  VkImageViewUsageCreateInfo usage_info = {VK_STRUCTURE_TYPE_IMAGE_VIEW_USAGE_CREATE_INFO};
  usage_info.usage = usage;
  VkImageViewCreateInfo info = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  info.pNext = &usage_info;
  info.image = image.get_image();
  info.viewType = VK_IMAGE_VIEW_TYPE_2D;
  info.format = image.get_format();
  info.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
  VkImageView view = VK_NULL_HANDLE;
  if (device.get_device_table().vkCreateImageView(device.get_device(), &info, nullptr, &view) != VK_SUCCESS)
    return VK_NULL_HANDLE;
  return view;
}

// the views and images given back (the GPU done with them)
static void psgopher_framegen_free_images() {
  if (psg_fg.views_device) {
    auto &table = psg_fg.views_device->get_device_table();
    const VkDevice d = psg_fg.views_device->get_device();
    for (VkImageView *v : {&psg_fg.frame_views[0], &psg_fg.frame_views[1], &psg_fg.out_view}) {
      if (*v)
        table.vkDestroyImageView(d, *v, nullptr);
      *v = VK_NULL_HANDLE;
    }
  }
  for (auto &f : psg_fg.frames)
    f.reset();
  psg_fg.out.reset();
}

static void psgopher_framegen_release() {
  if (psg_fg.flow.IsCreated() || psg_fg.mihawk) {
    psgopher_framegen_wait_idle();
    psg_fg.flow.Destroy();
    if (psg_fg.mihawk)
      fg_context_destroy(psg_fg.mihawk);
    psg_fg.mihawk = nullptr;
  }
  psgopher_framegen_free_images();
  psg_fg.count = 0;
  psg_fg.pacer.Reset();
  if (psg_fg.own)
    psgopher_say("video: frame generation made %llu pictures between the game's %llu",
                 (unsigned long long)psg_fg.made, (unsigned long long)psg_fg.own);
  psg_fg.made = psg_fg.own = 0;
}

// The picture to show at this VI: the game's own (image), the newest of its pictures kept, or one
// made between the last two
static Vulkan::ImageHandle psgopher_framegen(Vulkan::Device &device, Vulkan::ImageHandle image) {
  if (!psg_fg.on || psg_fg.failed || !image) {
    psg_fg.count = 0;
    psg_fg.pacer.Reset();
    return image;
  }
  const bool came = psgopher_vi_origin != psg_fg.last_origin;
  psg_fg.last_origin = psgopher_vi_origin;
  const bool fresh = psg_fg.pacer.Vsync(came);
  const unsigned w = image->get_width(), h = image->get_height();
  if (psg_fg.frames[0] && (psg_fg.frames[0]->get_width() != w || psg_fg.frames[0]->get_height() != h ||
                           psg_fg.frames[0]->get_format() != image->get_format())) {
    // another size (a new video mode): what was kept is of no use, the flow is made again
    device.wait_idle();
    psg_fg.flow.Destroy();
    if (psg_fg.mihawk)
      fg_context_destroy(psg_fg.mihawk);
    psg_fg.mihawk = nullptr;
    psgopher_framegen_free_images();
    psg_fg.count = 0;
    psg_fg.pacer.Reset();
  }
  if (!psg_fg.frames[0]) {
    auto info = Vulkan::ImageCreateInfo::immutable_2d_image(w, h, image->get_format());
    info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    info.initial_layout = VK_IMAGE_LAYOUT_UNDEFINED;
    for (auto &f : psg_fg.frames)
      f = device.create_image(info);
    auto out = Vulkan::ImageCreateInfo::immutable_2d_image(w, h, VK_FORMAT_R8G8B8A8_UNORM);
    out.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    out.initial_layout = VK_IMAGE_LAYOUT_UNDEFINED;
    out.layout = Vulkan::ImageLayout::General;
    psg_fg.out = device.create_image(out);
    psg_fg.out_written = false;
    psg_fg.views_device = &device;
    for (unsigned i = 0; i < 2; i++)
      psg_fg.frame_views[i] = psg_fg.frames[i] ? psgopher_framegen_view(device, *psg_fg.frames[i], VK_IMAGE_USAGE_SAMPLED_BIT) : VK_NULL_HANDLE;
    psg_fg.out_view = psg_fg.out ? psgopher_framegen_view(device, *psg_fg.out, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT)
                                 : VK_NULL_HANDLE;
    PS5ComputeFX::Device d;
    d.physicalDevice = device.get_physical_device();
    d.device = device.get_device();
    d.framesInFlight = std::max(3u, device.get_num_frame_contexts());
    if (!psg_fg.frames[0] || !psg_fg.frames[1] || !psg_fg.out || !psg_fg.frame_views[0] || !psg_fg.frame_views[1] ||
        !psg_fg.out_view) {
      psgopher_say("video: frame generation could not be made (its images): off");
      psg_fg.failed = true;
      return image;
    }
    if (psg_fg.method == 0) {
      fg_create_info ci = {};
      ci.device = device.get_device();
      ci.physical_device = device.get_physical_device();
      ci.width = w;
      ci.height = h;
      ci.slots = std::min(8u, d.framesInFlight);
      ci.output_format = VK_FORMAT_R8G8B8A8_UNORM;
      char error[256] = {};
      size_t bytes = 0;
      const void *network = psgopher_mihawkgen_network(&bytes);
      VkResult r = fg_context_create(&ci, &psg_fg.mihawk, error, sizeof(error));
      if (r == VK_SUCCESS)
        r = fg_context_load_network(psg_fg.mihawk, network, bytes, error, sizeof(error));
      if (r != VK_SUCCESS || !fg_method_available(psg_fg.mihawk, FG_METHOD_NEURAL)) {
        psgopher_say("video: frame generation: MihawkGen could not be made (%s, %d): the optical flow makes the pictures",
                     error, int(r));
        if (psg_fg.mihawk)
          fg_context_destroy(psg_fg.mihawk);
        psg_fg.mihawk = nullptr;
        psg_fg.method = 1;
      } else {
        psg_fg.mihawk_slots = ci.slots;
        psgopher_say("video: frame generation works on %ux%u (MihawkGen: its network, %zu bytes)", w, h, bytes);
      }
    }
    if (psg_fg.method == 1 && !psg_fg.flow.Create(d, w, h, VK_FORMAT_R8G8B8A8_UNORM, psg_fg.quality)) {
      psgopher_say("video: frame generation could not be made (%s): off", psg_fg.flow.LastError());
      psg_fg.failed = true;
      return image;
    }
    if (psg_fg.method == 1)
    psgopher_say("video: frame generation works on %ux%u (the flow at %ux%u, %u levels, %.1f MB)", w, h,
                 psg_fg.flow.FlowWidth(), psg_fg.flow.FlowHeight(), psg_fg.flow.Levels(),
                 double(psg_fg.flow.MemoryBytes()) / 1048576.0);
  }
  auto cmd = device.request_command_buffer();
  if (fresh) {
    // the new picture over the older kept one (the last record read it)
    psg_fg.own++;
    psg_fg.newest ^= 1;
    auto &dst = *psg_fg.frames[psg_fg.newest];
    cmd->image_barrier(dst, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                       VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 0, VK_PIPELINE_STAGE_2_COPY_BIT,
                       VK_ACCESS_2_TRANSFER_WRITE_BIT);
    cmd->image_barrier(*image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT,
                       VK_ACCESS_2_TRANSFER_READ_BIT);
    cmd->copy_image(dst, *image);
    cmd->image_barrier(*image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                       VK_PIPELINE_STAGE_2_COPY_BIT, 0, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                       VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    cmd->image_barrier(dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                       VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                       VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                       VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    psg_fg.count = std::min(psg_fg.count + 1, 2u);
  }
  const bool making = psg_fg.count == 2 && psg_fg.pacer.Makes(1);
  const uint32_t says = making ? psg_fg.pacer.period : 0;
  if (says != psg_fg.said && psg_fg.says < 24) {
    psg_fg.said = says;
    psg_fg.says++;
    if (making)
      psgopher_say("video: frame generation: the game shows a new picture every %u VI(s); %u made between each two",
                   psg_fg.pacer.period, psg_fg.pacer.period - 1);
    else
      psgopher_say("video: frame generation: nothing to make (a new picture every VI, or the game stands still)");
  }
  Vulkan::ImageHandle shown = image;
  if (making) {
    const float t = psg_fg.pacer.Time(0, 1);
    if (t < 1.0f) {
      // (the made picture was read by the last VI's blit: wait for that before it is written)
      cmd->image_barrier(*psg_fg.out, psg_fg.out_written ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_UNDEFINED,
                         VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, 0,
                         VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                         VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
      PS5ComputeFX::FrameGenInput in;
      in.previous = psg_fg.frame_views[psg_fg.newest ^ 1];
      in.current = psg_fg.frame_views[psg_fg.newest];
      in.output = psg_fg.out_view;
      in.t = t;
      in.showCurrentOnCut = true;
      bool recorded;
      if (psg_fg.mihawk) {
        // MihawkGen: its inputs read-only (they are), the output GENERAL with the writes before it
        // visible (the barrier above); its own passes' barriers are its own, the output's writes made
        // visible to the presentation's read here
        fg_frame_pair pair = {};
        pair.prev_color = in.previous;
        pair.next_color = in.current;
        pair.t = std::clamp(t, 0.01f, 0.99f);
        fg_record_generate(psg_fg.mihawk, cmd->get_command_buffer(), uint32_t(psg_fg.made % psg_fg.mihawk_slots),
                           FG_METHOD_NEURAL, &pair, in.output);
        cmd->image_barrier(*psg_fg.out, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL,
                           VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                           VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
                               VK_PIPELINE_STAGE_2_COPY_BIT,
                           VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT);
        recorded = true;
      } else {
        recorded = psg_fg.flow.Record(cmd->get_command_buffer(), in);
      }
      if (recorded) {
        psg_fg.out_written = true;
        psg_fg.made++;
        shown = psg_fg.out;
      } else {
        psgopher_say("video: frame generation failed (%s): off", psg_fg.flow.LastError());
        psg_fg.failed = true;
      }
    } else {
      shown = psg_fg.frames[psg_fg.newest];
    }
  }
  device.submit(cmd);
  return shown;
}
