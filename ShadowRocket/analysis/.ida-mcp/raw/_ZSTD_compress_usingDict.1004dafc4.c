// _ZSTD_compress_usingDict @ 0x1004dafc4
unsigned __int64 __fastcall ZSTD_compress_usingDict(
        int *a1,
        __int64 a2,
        __int64 a3,
        int a4,
        size_t a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  unsigned int v8; // w19
  __int64 v16; // x2
  __int64 v17; // x2
  _QWORD v19[3]; // [xsp+8h] [xbp-68h] BYREF
  int v20; // [xsp+24h] [xbp-4Ch]
  __int64 v21; // [xsp+28h] [xbp-48h]

  v8 = a8;
  if ( a6 )
    v16 = a7;
  else
    v16 = 0;
  sub_1004D95C8(v19, a8, a5, v16, 0);
  v21 = 0;
  v20 = 1;
  if ( v8 )
    v17 = v8;
  else
    v17 = 3;
  sub_1004D92F8(a1 + 116, v19, v17);
  return ZSTD_compress_advanced_internal(a1, a2, a3, a4, a5, a6, a7, (__int64)(a1 + 116));
}
