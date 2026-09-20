// _CFStringTokenizerCreate @ 0x10052ca44
// attributes: thunk
CFStringTokenizerRef __cdecl CFStringTokenizerCreate(
        CFAllocatorRef alloc,
        CFStringRef string,
        CFRange range,
        CFOptionFlags options,
        CFLocaleRef locale)
{
  return _CFStringTokenizerCreate(alloc, string, range, options, locale);
}
