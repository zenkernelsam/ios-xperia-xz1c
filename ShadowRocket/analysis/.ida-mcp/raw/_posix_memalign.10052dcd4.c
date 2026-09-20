// _posix_memalign @ 0x10052dcd4
// attributes: thunk
int __cdecl posix_memalign(void **__memptr, size_t __alignment, size_t __size)
{
  return _posix_memalign(__memptr, __alignment, __size);
}
