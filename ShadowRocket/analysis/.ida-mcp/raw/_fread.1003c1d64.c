// _fread @ 0x1003c1d64
size_t __cdecl fread(void *__ptr, size_t __size, size_t __nitems, FILE *__stream)
{
  void *v8; // x8
  size_t result; // x0

  v8 = off_100802F88;
  if ( !off_100802F88 )
  {
    v8 = dlsym((void *)0xFFFFFFFFFFFFFFFFLL, "fread");
    off_100802F88 = v8;
    if ( !v8 )
      sub_1005234E0();
  }
  result = ((__int64 (__fastcall *)(void *, size_t, size_t, FILE *))v8)(__ptr, __size, __nitems, __stream);
  if ( (FILE *)qword_100802F60 == __stream )
    return 0;
  return result;
}
