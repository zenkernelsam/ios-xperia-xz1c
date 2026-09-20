// _ZSTD_compress_advanced_internal @ 0x1004daf28
unsigned __int64 __fastcall ZSTD_compress_advanced_internal(
        int *a1,
        __int64 a2,
        __int64 a3,
        int a4,
        size_t a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  unsigned __int64 result; // x0

  result = sub_1004DA910(a1, a6, a7, 0, 0, 0, a8, a5, 0);
  if ( result <= 0xFFFFFFFFFFFFFF88LL )
    return ZSTD_compressEnd_public(a1, a2, a3, a4, a5);
  return result;
}
