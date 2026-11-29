// PSGopher - MihawkGen's trained network, assembled into the title (as Crux2's ps5_mihawkgen_model.cpp).
// SPDX-License-Identifier: GPL-3.0-or-later
// Additional term (GPL-3.0 section 7(b)): keep the attribution "PSGopher by Press5elect"; see NOTICE.
//
// third_party/mihawkgen/model/network.fgw is Mihawk's network (432,308 parameters,
// GPL-3.0-or-later, https://github.com/mihawk-99/PS5_MihawkGen, by way of Crux2), read by
// MihawkGen's own loader (fg_context_load_network) from this blob.
#include <cstddef>

#ifndef MIHAWKGEN_MODEL_PATH
#error "MIHAWKGEN_MODEL_PATH is the network's file (vendor/gopher64's build.rs, ps5.patch)"
#endif

__asm__(".section .rodata\n"
		".balign 16\n"
		".global psgopher_mihawkgen_model\n"
		"psgopher_mihawkgen_model:\n"
		".incbin \"" MIHAWKGEN_MODEL_PATH "\"\n"
		".global psgopher_mihawkgen_model_end\n"
		"psgopher_mihawkgen_model_end:\n"
		".byte 0\n"
		".previous\n");

extern "C" const unsigned char psgopher_mihawkgen_model[];
extern "C" const unsigned char psgopher_mihawkgen_model_end[];

const void *psgopher_mihawkgen_network(size_t *size) {
  *size = static_cast<size_t>(psgopher_mihawkgen_model_end - psgopher_mihawkgen_model);
  return psgopher_mihawkgen_model;
}
