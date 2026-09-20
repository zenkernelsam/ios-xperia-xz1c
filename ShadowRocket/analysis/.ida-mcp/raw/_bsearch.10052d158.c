// _bsearch @ 0x10052d158
// attributes: thunk
void *__cdecl bsearch(
        const void *__key,
        const void *__base,
        size_t __nel,
        size_t __width,
        int (__cdecl *__compar)(const void *, const void *))
{
  return _bsearch(__key, __base, __nel, __width, __compar);
}
