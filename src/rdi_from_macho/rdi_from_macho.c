// Copyright (c) Epic Games Tools
// Licensed under the MIT license (https://opensource.org/license/mit/)

internal RDIM_BinarySectionList
m2r_rdi_binary_section_from_macho_sections(Arena *arena, MACHO_Bin *bin)
{
  RDIM_BinarySectionList result = {0};
  for EachIndex(idx, bin->section_count) {
    MACHO_Section      *src = &bin->sections[idx];
    RDIM_BinarySection *dst = rdim_binary_section_list_push(arena, &result);
    dst->name = str8f(arena, "%S,%S", src->segment_name, src->name);

    if(src->init_prot & 1) { dst->flags |= RDI_BinarySectionFlag_Read;    }
    if(src->init_prot & 2) { dst->flags |= RDI_BinarySectionFlag_Write;   }
    // Mach-O __TEXT contains both code and read-only data. dSYM files can
    // omit the segment protections, so consult the section attributes.
    if(str8_match(src->segment_name, s("__TEXT"), 0)) {
      dst->flags |= RDI_BinarySectionFlag_Read;
      if(src->flags & (0x80000000u|0x400u)) { dst->flags |= RDI_BinarySectionFlag_Execute; }
    } else if(src->init_prot & 4) { dst->flags |= RDI_BinarySectionFlag_Execute; }

    // dSYM image sections often have no file bytes but retain their VM ranges;
    // __DWARF is not part of the loaded image, even when it has VM addresses
    if ( ! src->is_debug && src->vrange.min >= bin->base_vaddr && src->vrange.min < src->vrange.max) {
      dst->voff_first = src->vrange.min - bin->base_vaddr;
      dst->voff_opl   = src->vrange.max - bin->base_vaddr;
    }
    dst->foff_first = src->frange.min;
    dst->foff_opl = src->frange.max;
  }
  return result;
}
