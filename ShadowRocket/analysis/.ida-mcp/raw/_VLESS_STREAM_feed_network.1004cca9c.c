// _VLESS_STREAM_feed_network @ 0x1004cca9c
__int64 __fastcall VLESS_STREAM_feed_network(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v3; // x20
  __int64 v6; // x0
  __int64 rbio; // x0
  __int64 v8; // x0
  __int64 v9; // x21
  int is_enc_finished; // w0
  _BOOL4 v11; // w24
  size_t v12; // x23
  char v13; // w25
  int v14; // w8
  int v15; // w8
  int v16; // w0
  __int64 v17; // x8
  __int64 v18; // x2
  __int64 v19; // x8
  size_t v20; // x2
  __int64 v21; // x8
  __int64 v22; // x2
  int v23; // w0
  __int64 v24; // x9
  __int64 v25; // x0
  int v27; // w0
  int v28; // w8
  unsigned __int64 v29; // [xsp+8h] [xbp-48h] BYREF

  v3 = a3;
  if ( !a1 || (int)a3 < 1 )
    return v3;
  *(_QWORD *)(a1 + 48) = 0;
  v6 = *(_QWORD *)(a1 + 16);
  if ( v6 )
  {
    rbio = VLESS_ENC_get_rbio(v6);
  }
  else
  {
    v8 = *(_QWORD *)(a1 + 32);
    if ( !v8 )
    {
      v9 = 0;
      v11 = VLESS_STREAM_is_enc_finished(a1) == 0;
      v12 = (unsigned int)v3;
      goto LABEL_25;
    }
    rbio = sub_10035BAC0(v8);
  }
  v9 = rbio;
  is_enc_finished = VLESS_STREAM_is_enc_finished(a1);
  v11 = is_enc_finished == 0;
  v12 = (unsigned int)v3;
  if ( !v9 )
  {
LABEL_25:
    v13 = 1;
    goto LABEL_26;
  }
  if ( !*(_QWORD *)(a1 + 168) )
  {
    v29 = 0;
    if ( !is_enc_finished )
    {
      v27 = sub_1002A323C(v9, a2, v3);
      if ( v27 <= 0 )
      {
        if ( !(unsigned int)sub_1002A3674(v9) )
        {
LABEL_61:
          if ( *(_QWORD *)(a1 + 16) )
            v28 = -6;
          else
            v28 = -7;
          goto LABEL_64;
        }
        goto LABEL_9;
      }
LABEL_45:
      a2 += (unsigned int)v27;
      v12 = (unsigned int)v3 - (unsigned __int64)(unsigned int)v27;
      goto LABEL_9;
    }
    if ( !*(_QWORD *)(a1 + 16) )
      goto LABEL_13;
    v14 = *(_DWORD *)(a1 + 40);
    if ( (v14 & 0x28) != 0 )
      goto LABEL_13;
    if ( *(_QWORD *)a1 )
    {
      if ( (unsigned int)VLESS_VISION_is_direct_read() )
      {
LABEL_13:
        if ( !*(_QWORD *)(a1 + 32) )
          goto LABEL_9;
        v15 = *(_DWORD *)(a1 + 40);
        if ( (v15 & 0x28) != 0 )
          goto LABEL_9;
        if ( *(_QWORD *)a1 )
        {
          if ( (unsigned int)VLESS_VISION_is_direct_read() )
            goto LABEL_9;
          if ( *(_QWORD *)a1 )
            goto LABEL_20;
          v15 = *(_DWORD *)(a1 + 40);
        }
        if ( (v15 & 0x18) != 0 )
        {
LABEL_20:
          v16 = sub_1004CCDB0(a1);
          if ( (unsigned int)v3 < 5 )
            goto LABEL_9;
          if ( v16 )
            goto LABEL_9;
          v17 = __rev16(*(unsigned __int16 *)(a2 + 3));
          v18 = v17 + 5;
          if ( v17 + 5 > (unsigned __int64)(unsigned int)v3 )
            goto LABEL_9;
          v29 = v17 + 5;
LABEL_66:
          v27 = sub_1002A323C(v9, a2, v18);
          if ( v27 <= 0 )
            goto LABEL_9;
          goto LABEL_45;
        }
LABEL_65:
        v29 = (unsigned int)v3;
        v18 = v3;
        goto LABEL_66;
      }
      if ( *(_QWORD *)a1 )
        goto LABEL_56;
      v14 = *(_DWORD *)(a1 + 40);
    }
    if ( (v14 & 0x18) == 0 )
      goto LABEL_65;
LABEL_56:
    if ( (VLESS_ENC_next_read_feed_len(*(_QWORD *)(a1 + 16), (void *)a2, (unsigned int)v3, &v29) & 0x80000000) != 0 )
    {
      v28 = -6;
LABEL_64:
      *(_DWORD *)(a1 + 48) = v28;
      *(_DWORD *)(a1 + 52) = 0;
      return 0xFFFFFFFFLL;
    }
    if ( !v29 )
      goto LABEL_9;
    v27 = sub_1002A323C(v9, a2, v29);
    if ( v27 < 1 )
      goto LABEL_9;
    goto LABEL_45;
  }
LABEL_9:
  v13 = 0;
LABEL_26:
  v19 = *(_QWORD *)(a1 + 160);
  if ( v19 )
  {
    v20 = *(_QWORD *)(a1 + 168);
    if ( v20 )
    {
      memmove(*(void **)(a1 + 152), (const void *)(*(_QWORD *)(a1 + 152) + v19), v20);
      *(_QWORD *)(a1 + 160) = 0;
    }
  }
  if ( v12 )
  {
    v21 = *(_QWORD *)(a1 + 168);
    if ( __CFADD__(v12, v21) || !(unsigned int)sub_1004CCE10(a1 + 152, a1 + 176, v21 + v12, 4096) )
    {
      *(_QWORD *)(a1 + 48) = 4294967294LL;
      return 0xFFFFFFFFLL;
    }
    memcpy((void *)(*(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 168)), (const void *)a2, v12);
    *(_QWORD *)(a1 + 168) += v12;
  }
  if ( !v11 )
    return v3;
  if ( (v13 & 1) != 0 )
    goto LABEL_39;
  v22 = *(_QWORD *)(a1 + 168);
  if ( !v22 )
    goto LABEL_39;
  v23 = sub_1002A323C(v9, *(_QWORD *)(a1 + 152) + *(_QWORD *)(a1 + 160), v22);
  if ( v23 <= 0 )
  {
    if ( *(_QWORD *)(a1 + 16) && (unsigned int)sub_1002A3674(v9)
      || *(_QWORD *)(a1 + 32) && (unsigned int)sub_1002A3674(v9) )
    {
      return 0;
    }
    goto LABEL_61;
  }
  v24 = *(_QWORD *)(a1 + 168) - (unsigned int)v23;
  *(_QWORD *)(a1 + 160) += (unsigned int)v23;
  *(_QWORD *)(a1 + 168) = v24;
  if ( !v24 )
    *(_QWORD *)(a1 + 160) = 0;
LABEL_39:
  v25 = VLESS_STREAM_handshake(a1);
  if ( (v25 & 0x80000000) != 0 )
    return v25;
  return v3;
}
