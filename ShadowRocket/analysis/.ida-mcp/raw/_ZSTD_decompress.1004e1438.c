// _ZSTD_decompress @ 0x1004e1438
__int64 __fastcall ZSTD_decompress(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x20
  __int64 v10; // x0
  __int64 v11; // x19

  v8 = sub_1004E092C(&unk_1006751B0);
  if ( !v8 )
    return -64;
  v9 = v8;
  v10 = sub_1004E13DC(v8);
  v11 = sub_1004E0F68(v9, a1, a2, a3, a4, 0, 0, v10);
  ZSTD_freeDCtx(v9);
  return v11;
}
