// _ZSTD_decodeSeqHeaders @ 0x1004e3184
__int64 __fastcall ZSTD_decodeSeqHeaders(__int64 a1, int *a2, unsigned __int8 *a3, __int64 a4)
{
  unsigned __int64 v6; // x22
  unsigned __int8 *v7; // x8
  int v8; // w23
  unsigned __int8 *v9; // x21
  unsigned int v10; // w25
  unsigned __int64 v11; // x0
  unsigned __int8 *v12; // x21
  unsigned __int64 v13; // x0
  unsigned __int8 *v14; // x21
  unsigned __int64 v15; // x0
  __int64 v17; // [xsp+10h] [xbp-60h]
  __int64 v18; // [xsp+10h] [xbp-60h]
  __int64 v19; // [xsp+10h] [xbp-60h]

  if ( !a4 )
    return -72;
  v6 = (unsigned __int64)&a3[a4];
  v7 = a3 + 1;
  v8 = *a3;
  if ( ((char)*a3 & 0x80000000) == 0 )
  {
LABEL_3:
    *a2 = v8;
    if ( !v8 )
    {
      if ( v7 == (unsigned __int8 *)v6 )
        return a4;
      else
        return -20;
    }
    goto LABEL_4;
  }
  if ( v8 != 255 )
  {
    if ( a4 < 2 )
      return -72;
    v7 = a3 + 2;
    v8 = (a3[1] | (v8 << 8)) - 0x8000;
    goto LABEL_3;
  }
  if ( a4 < 3 )
    return -72;
  v7 = a3 + 3;
  v8 = *(unsigned __int16 *)(a3 + 1) + 32512;
  *a2 = v8;
LABEL_4:
  v9 = v7 + 1;
  if ( (unsigned __int64)(v7 + 1) > v6 )
    return -72;
  v10 = *v7;
  if ( (v10 & 3) != 0 )
    return -20;
  HIDWORD(v17) = *(_DWORD *)(a1 + 30204);
  LODWORD(v17) = *(_DWORD *)(a1 + 30004);
  v11 = sub_1004E3394(
          a1 + 32,
          a1,
          v10 >> 6,
          35,
          9,
          v9,
          v6 - (_QWORD)v9,
          &unk_100675490,
          &unk_100675520,
          &unk_100675544,
          v17,
          v8,
          a1 + 27324);
  if ( v11 > 0xFFFFFFFFFFFFFF88LL )
    return -20;
  v12 = &v9[v11];
  HIDWORD(v18) = *(_DWORD *)(a1 + 30204);
  LODWORD(v18) = *(_DWORD *)(a1 + 30004);
  v13 = sub_1004E3394(
          a1 + 4136,
          a1 + 16,
          (v10 >> 4) & 3,
          31,
          8,
          v12,
          v6 - (_QWORD)v12,
          &unk_10067574C,
          &unk_1006757CC,
          &unk_1006757EC,
          v18,
          v8,
          a1 + 27324);
  if ( v13 > 0xFFFFFFFFFFFFFF88LL )
    return -20;
  v14 = &v12[v13];
  HIDWORD(v19) = *(_DWORD *)(a1 + 30204);
  LODWORD(v19) = *(_DWORD *)(a1 + 30004);
  v15 = sub_1004E3394(
          a1 + 6192,
          a1 + 8,
          (v10 >> 2) & 3,
          52,
          9,
          v14,
          v6 - (_QWORD)v14,
          &unk_1006758F4,
          &unk_1006759C8,
          &unk_100675A00,
          v19,
          v8,
          a1 + 27324);
  if ( v15 > 0xFFFFFFFFFFFFFF88LL )
    return -20;
  else
    return &v14[v15] - a3;
}
