// _fwrite @ 0x1003c1dec
size_t __cdecl fwrite(const void *__ptr, size_t __size, size_t __nitems, FILE *__stream)
{
  void *v8; // x8
  size_t result; // x0

  v8 = off_100802F90;
  if ( !off_100802F90 )
  {
    v8 = dlsym((void *)0xFFFFFFFFFFFFFFFFLL, "fwrite");
    off_100802F90 = v8;
    if ( !v8 )
      sub_100523508();
  }
  result = ((__int64 (__fastcall *)(const void *, size_t, size_t, FILE *))v8)(__ptr, __size, __nitems, __stream);
  if ( (FILE *)qword_100802F58 == __stream )
    return 0;
  return result;
}
