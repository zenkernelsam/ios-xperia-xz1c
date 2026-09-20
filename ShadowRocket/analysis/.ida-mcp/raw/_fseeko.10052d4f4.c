// _fseeko @ 0x10052d4f4
// attributes: thunk
int __cdecl fseeko(FILE *__stream, off_t a2, int __whence)
{
  return _fseeko(__stream, a2, __whence);
}
