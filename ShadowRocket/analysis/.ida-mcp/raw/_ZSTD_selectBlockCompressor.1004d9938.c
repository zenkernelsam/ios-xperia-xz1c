// _ZSTD_selectBlockCompressor @ 0x1004d9938
__int64 (__fastcall *__fastcall ZSTD_selectBlockCompressor(int a1, int a2, int a3))()
{
  unsigned int v3; // w8
  bool v4; // cc
  __int64 (__fastcall **v5)(); // x8

  v3 = a1 - 3;
  v4 = a2 != 1 || v3 > 2;
  v5 = &off_100734F90[3 * a3] + v3;
  if ( v4 )
    v5 = &off_100734E50[10 * a3] + a1;
  return *v5;
}
