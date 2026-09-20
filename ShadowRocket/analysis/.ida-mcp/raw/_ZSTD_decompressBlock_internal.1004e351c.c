// _ZSTD_decompressBlock_internal @ 0x1004e351c
unsigned __int64 __fastcall ZSTD_decompressBlock_internal(
        __int64 a1,
        void *a2,
        unsigned __int64 a3,
        __int64 a4,
        unsigned __int64 a5)
{
  unsigned int *v10; // x26
  unsigned __int64 v11; // x8
  unsigned __int64 result; // x0
  unsigned __int8 *v13; // x22
  __int64 v14; // x25
  unsigned __int64 v15; // x8
  unsigned __int64 v16; // x28
  __int64 v17; // x23
  unsigned int v18; // w27
  bool v19; // zf
  bool v20; // cc
  bool v21; // w8
  int v22; // [xsp+Ch] [xbp-54h] BYREF

  v10 = (unsigned int *)(a1 + 28672);
  if ( *(_DWORD *)(a1 + 30176) )
    v11 = *(unsigned int *)(a1 + 29944);
  else
    v11 = 0x20000;
  if ( v11 < a5 )
    return -72;
  result = sub_1004E29C0(a1, a4, a5, a2, a3);
  if ( result <= 0xFFFFFFFFFFFFFF88LL )
  {
    v13 = (unsigned __int8 *)(a4 + result);
    v14 = a5 - result;
    if ( v10[376] )
    {
      v15 = v10[318];
      v16 = a3;
      if ( v15 > a3 )
        goto LABEL_13;
    }
    else
    {
      v16 = a3;
      if ( a3 < 0x20000 )
      {
LABEL_13:
        v17 = *(_QWORD *)(a1 + 29904);
        v18 = v10[383];
        result = ZSTD_decodeSeqHeaders(a1, &v22, v13, v14);
        if ( result <= 0xFFFFFFFFFFFFFF88LL )
        {
          v19 = !a2 || a3 == 0;
          v20 = !v19 || v22 <= 0;
          v21 = !v20;
          result = -70;
          if ( (unsigned __int64)a2 <= 0xFFFFFFFFFFEFFFFFLL && !v21 )
          {
            if ( !v18 && (unsigned __int64)a2 + v16 - v17 >= 0x1000001 && v22 >= 9 )
              v18 = (unsigned int)sub_1004E36D4(*(_QWORD *)(a1 + 16), (unsigned int)v22) > 6;
            v10[383] = 0;
            if ( v18 )
            {
              return sub_1004E3730(a1, a2);
            }
            else if ( v10[424] == 2 )
            {
              return sub_1004E50E0(a1, a2);
            }
            else
            {
              return sub_1004E6070(a1, a2);
            }
          }
        }
        return result;
      }
      v15 = 0x20000;
    }
    v16 = v15;
    goto LABEL_13;
  }
  return result;
}
