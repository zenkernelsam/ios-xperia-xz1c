// _getsectiondata @ 0x10052d59c
// attributes: thunk
uint8_t *__cdecl getsectiondata(
        const mach_header_64 *mhp,
        const char *segname,
        const char *sectname,
        unsigned __int64 *size)
{
  return _getsectiondata(mhp, segname, sectname, size);
}
