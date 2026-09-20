// _lea_gcm_encrypt @ 0x1003fc4b4
__int64 __fastcall lea_gcm_encrypt(
        __int64 a1,
        unsigned __int64 *a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 *a7,
        const void *a8,
        __int64 a9)
{
  bool v16; // zf
  char v17; // w8
  __int64 result; // x0
  unsigned __int64 v19; // x8
  char v20[772]; // [xsp+4h] [xbp-38Ch] BYREF
  __int128 v21; // [xsp+308h] [xbp-88h] BYREF
  __int64 v22; // [xsp+318h] [xbp-78h] BYREF
  int v23; // [xsp+320h] [xbp-70h]
  __int16 v24; // [xsp+324h] [xbp-6Ch]
  char v25; // [xsp+326h] [xbp-6Ah]
  char v26; // [xsp+327h] [xbp-69h]
  _QWORD v27[2]; // [xsp+328h] [xbp-68h] BYREF

  v27[0] = 0;
  v27[1] = 0;
  v25 = 0;
  v24 = 0;
  if ( !a1
    || !a3 && a4
    || (!a5 ? (v16 = a6 == 0) : (v16 = 1),
        v16 ? (v17 = 0) : (v17 = 1),
        a4 > 0xFFFFFFFFFFFFFFEFLL || (v17 & 1) != 0 || !a7 || !a8 || (unsigned int)lea_set_key(v20, a8, a9)) )
  {
    result = 0xFFFFFFFFLL;
    if ( !a2 )
      return result;
    v19 = 0;
    goto LABEL_17;
  }
  lea_encrypt_block((__int64)v20, v27, (int *)v27);
  v22 = *a7;
  v23 = *((_DWORD *)a7 + 2);
  v26 = 1;
  sub_1003FC618(v20, a1, a3, a4, &v22);
  sub_1003FC7AC(v20, &v21, v27, &v22, a5, a6, a1, a4);
  *(_OWORD *)(a1 + a4) = v21;
  result = 0;
  if ( a2 )
  {
    v19 = a4 + 16;
LABEL_17:
    *a2 = v19;
  }
  return result;
}
