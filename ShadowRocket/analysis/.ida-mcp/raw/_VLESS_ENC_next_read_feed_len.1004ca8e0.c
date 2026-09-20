// _VLESS_ENC_next_read_feed_len @ 0x1004ca8e0
__int64 __fastcall VLESS_ENC_next_read_feed_len(__int64 a1, void *a2, unsigned __int64 a3, unsigned __int64 *a4)
{
  __int64 result; // x0
  __int64 v9; // x0
  __int64 v10; // x0
  unsigned __int64 v11; // x21
  bool v12; // zf
  unsigned __int64 v13; // x8
  unsigned __int64 v14; // x9
  bool v15; // cc
  unsigned __int64 v16; // x8
  unsigned __int64 v17; // x9
  unsigned __int64 v18; // x10
  unsigned __int64 v19; // x8
  unsigned __int64 v20; // x8
  unsigned __int64 v21; // x23
  unsigned __int64 v22; // x9
  unsigned __int64 v23; // x8
  bool v24; // cf
  unsigned __int64 v25; // x8
  __int64 v26; // x25
  unsigned __int64 v27; // x8
  unsigned __int64 v28; // x8
  unsigned __int64 v29; // x9
  unsigned __int64 v30; // x9
  unsigned __int64 v31; // x9
  unsigned __int64 v32; // x8
  _BYTE v33[5]; // [xsp+Fh] [xbp-2C1h] BYREF
  unsigned int v34; // [xsp+14h] [xbp-2BCh] BYREF
  void *__src; // [xsp+18h] [xbp-2B8h] BYREF
  _BYTE __dst[616]; // [xsp+20h] [xbp-2B0h] BYREF

  result = 0xFFFFFFFFLL;
  if ( a1 && a4 )
  {
    *a4 = 0;
    if ( *(_QWORD *)(a1 + 944) )
      return 0;
    v9 = *(_QWORD *)(a1 + 16);
    __src = 0;
    if ( v9 )
    {
      v10 = sub_1002A3C60(v9, &__src);
      v11 = v10 & ~(v10 >> 63);
    }
    else
    {
      v11 = 0;
    }
    if ( a3 )
      v12 = a2 == 0;
    else
      v12 = 1;
    if ( v12 && !v11 )
      return 1;
    if ( !*(_QWORD *)(a1 + 224) && *(_DWORD *)(a1 + 1036) )
    {
      v25 = *(_QWORD *)(a1 + 1008);
      if ( v25 > 0x10 )
        return 0xFFFFFFFFLL;
      v28 = 16 - v25;
      v29 = v28 - v11;
      if ( v28 - v11 >= a3 )
        v29 = a3;
      if ( v28 <= v11 )
        v19 = 0;
      else
        v19 = v29;
      goto LABEL_69;
    }
    v13 = *(_QWORD *)(a1 + 880);
    v14 = *(_QWORD *)(a1 + 888);
    v15 = v13 > v14;
    v16 = v13 - v14;
    if ( v15 )
    {
      if ( v11 >= v16 )
        v17 = v16;
      else
        v17 = v11;
      if ( !v11 )
        v17 = 0;
      v18 = v16 - v17;
      if ( v16 - v17 >= a3 )
        v18 = a3;
      if ( v16 <= v17 )
        v19 = 0;
      else
        v19 = v18;
      goto LABEL_69;
    }
    LODWORD(v20) = *(_DWORD *)(a1 + 1032);
    v34 = v20;
    if ( (_DWORD)v20 == -1 )
    {
      v26 = *(_QWORD *)(a1 + 1024);
      v21 = 5 - v26;
      if ( v11 >= 5 - v26 )
        v27 = 5 - v26;
      else
        v27 = v11;
      if ( !v11 )
        v27 = 0;
      v24 = v21 >= v27;
      v19 = v21 - v27;
      if ( v19 != 0 && v24 )
        goto LABEL_67;
      if ( v26 )
        __memcpy_chk(v33, a1 + 1016, *(_QWORD *)(a1 + 1024), 5);
      if ( !(unsigned int)sub_1004CAB50(__src, v11, a2, a3, &v33[v26]) )
        return 0xFFFFFFFFLL;
      if ( *(_DWORD *)(a1 + 848) )
      {
        memcpy(__dst, (const void *)(a1 + 240), sizeof(__dst));
        vless_enc_ctr_xor((__int64)__dst, (__int64)v33, (__int64)v33, 5);
      }
      if ( (unsigned int)vless_enc_decode_header((__int64)v33, &v34) )
        return 0xFFFFFFFFLL;
      LODWORD(v20) = v34;
      if ( (v34 & 0x80000000) != 0 )
        return 0xFFFFFFFFLL;
    }
    else
    {
      v21 = 0;
      if ( (v20 & 0x80000000) != 0 )
        return 0xFFFFFFFFLL;
    }
    v22 = *(int *)(a1 + 1032);
    if ( (_DWORD)v22 == -1 )
    {
      v20 = (unsigned int)v20;
    }
    else
    {
      v23 = *(_QWORD *)(a1 + 968);
      v24 = v22 >= v23;
      v20 = v22 - v23;
      if ( v20 == 0 || !v24 )
        return 0;
    }
    v30 = v11 - v21;
    if ( v11 - v21 >= v20 )
      v30 = v20;
    if ( v11 <= v21 )
      v30 = 0;
    v24 = v20 >= v30;
    v31 = v20 - v30;
    if ( v31 != 0 && v24 )
    {
      if ( v31 >= a3 )
        v19 = a3;
      else
        v19 = v31;
      goto LABEL_69;
    }
    v32 = v20 + v21;
    v15 = v32 > v11;
    v19 = v32 - v11;
    if ( !v15 )
    {
      *a4 = 0;
      return 1;
    }
LABEL_67:
    if ( v19 >= a3 )
      v19 = a3;
LABEL_69:
    *a4 = v19;
    return 1;
  }
  return result;
}
