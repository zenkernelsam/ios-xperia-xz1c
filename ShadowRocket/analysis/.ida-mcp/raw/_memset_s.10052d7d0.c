// _memset_s @ 0x10052d7d0
// attributes: thunk
errno_t __cdecl memset_s(void *__s, rsize_t __smax, int __c, rsize_t __n)
{
  return _memset_s(__s, __smax, __c, __n);
}
