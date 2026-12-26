// Match only executable text. '?' stands for one relocation byte.
static I unique(I start, I end, const char *pattern, I len) {
  I found = 0;
  if (end - start < len)
    return 0;
  for (I i = start; i <= end - len; i++) {
    if (base[i] != (U)pattern[0])
      continue;
    I j = 1;
    while (j < len && (pattern[j] == '?' || base[i+j] == (U)pattern[j]))
      j++;
    if (j == len) {
      if (found)
        return 0;
      found = i;
    }
  }
  return found;
}

static struct {
  I setter, sites[3], callers[2], settings, manager;
} layout;

static const char *resolve(void) {
  IMAGE_NT_HEADERS64 *nt = (void *)(base + rd(base + 60));
  IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
  I start = 0, end = 0, size = nt->OptionalHeader.SizeOfImage;
  for (I i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
    if (!memcmp(sec->Name, ".text\0", 6) &&
        (sec->Characteristics & IMAGE_SCN_MEM_EXECUTE)) {
      start = sec->VirtualAddress;
      if (start >= size || sec->Misc.VirtualSize > size - start)
        return "Invalid text bounds";
      end = start + sec->Misc.VirtualSize;
      break;
    }
  }
  if (!start)
    return "Missing executable text";
#define FIND(out, offset, pattern, error) do { \
    I hit = unique(start, end, pattern, sizeof(pattern)-1); \
    if (!hit) return error; \
    out = hit + offset; \
  } while (0)
  FIND(layout.sites[0], 6, "\x48\x8b\xd0\x48\x8b\xcb\xe8????"
       "\x48\x8b\x86\x00\x01\x00\x00\x4c\x8b\x80\x70\x03\x00\x00", "Dialogue A");
  FIND(layout.sites[1], 10, "\x48\x8b\x8b\xe0\x00\x00\x00\x48\x8b\xd6\xe8????"
       "\x48\x8b\x8b\xe0\x00\x00\x00\x48\x81\xc1\x84\x01\x00\x00", "Dialogue B");
  FIND(layout.sites[2], 9, "\x48\x8b\x55\x17\x49\x8b\x4c\x24\x10\xe8????"
       "\x49\x8b\x44\x24\x10\x8b\x88\x68\x06\x00\x00", "History");
  FIND(layout.callers[0], 8, "\x48\x8b\xcf\xe8????\x80\x7d\x90\x00\x75?\x4d\x85\xed\x74?", "Caller A");
  FIND(layout.callers[1], 11, "\x48\x8b\xd6\x48\x8b\xcf\xe8????\x80\x7d\xd0\x00\x75?\x48\x85\xf6\x74?", "Caller B");
  I settings, manager;
  FIND(settings, 7, "\x48\x8b\x05????\x48\x8d\x0d????\xbf\x02\x00\x00\x00"
       "\x0f\xb6\x90\x32\x3a\x62\x00\x41\x8b\xc4", "Voice language");
  FIND(manager, 7, "\x48\x8b\x05????\x48\x8b\x88\xd0\x06\x00\x00"
       "\x48\x85\xc9\x75?\x0f\x57\xc0\x0f\x11\x83\xd8\x02\x00\x00", "Icon manager");
#undef FIND
  layout.settings = settings + rd(base + settings - 4);
  layout.manager = manager + rd(base + manager - 4);
  if (layout.settings < end || layout.manager < end ||
      layout.settings > size-8 || layout.manager > size-8 ||
      layout.manager - layout.settings != 0x38 || (layout.settings & 7))
    return "Global layout mismatch";
  layout.setter = layout.sites[0] + 5 + rd(base + layout.sites[0] + 1);
  if (layout.setter < start || layout.setter >= end)
    return "Invalid name setter";
  // Validate the frame sizes used by the voice ID and return address loads.
  static const char *frames[] = {
    "\x48\x89\x5c\x24\x10\x48\x89\x6c\x24\x18\x48\x89\x74\x24\x20\x57\x41\x56\x41\x57\x48\x83\xec\x70",
    "\x48\x89\x5c\x24\x18\x48\x89\x6c\x24\x20\x56\x57\x41\x56\x48\x83\xec\x60"};
  for (I i = 0; i < 2; i++) {
    I fn = layout.callers[i] + rd(base + layout.callers[i] - 4);
    if (fn < start || fn >= layout.sites[i] || layout.sites[i]-fn > 0x2000 ||
        fn > end-24 || memcmp(base + fn, frames[i], i ? 18 : 24))
      return "Dialogue frame mismatch";
  }
  return 0;
}
