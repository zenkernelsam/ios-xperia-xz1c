// _VLESS_STREAM_write @ 0x1004ce324
__int64 __fastcall VLESS_STREAM_write(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v4; // x19
  __int64 v6; // x0
  __int64 v7; // x0
  int v8; // w0
  __int64 v9; // d0
  __int64 v10; // x23
  size_t v11; // x22
  size_t v12; // x8
  __int64 v13; // x9
  __int64 v14; // x9
  __int64 v15; // x10
  void *v16; // x1
  unsigned int v17; // w0
  unsigned int v18; // w22
  __int64 v19; // x26
  int v20; // w0
  __int64 v21; // x0
  int v22; // w0
  __int64 v23; // x0
  unsigned int v24; // w8
  __int64 v25; // x22
  int v26; // w0
  __int64 v27; // x0
  __int64 v29; // x22
  int v30; // w0
  int v31; // [xsp+Ch] [xbp-54h] BYREF

  if ( !a1 || (v4 = a3, (a3 & 0x80000000) != 0) )
  {
    if ( a1 )
    {
      v9 = 0xFFFFFFFFLL;
LABEL_15:
      *(_QWORD *)(a1 + 48) = v9;
    }
    return 0xFFFFFFFFLL;
  }
  *(_QWORD *)(a1 + 48) = 0;
  if ( (*(_QWORD *)(a1 + 16) || *(_QWORD *)(a1 + 32)) && !(unsigned int)VLESS_STREAM_is_enc_finished(a1) )
  {
    v6 = VLESS_STREAM_handshake(a1);
    if ( (int)v6 < 1 )
      return v6;
  }
  if ( (*(_BYTE *)(a1 + 40) & 0x40) != 0 && !*(_QWORD *)(a1 + 200) )
  {
    v25 = *(_QWORD *)(a1 + 64);
    v26 = sub_1004CE6CC(a1, a2, (unsigned int)v4, 1);
    if ( v25 )
    {
      if ( v26 && (sub_1004CE880(a1) & 0x80000000) == 0 )
        goto LABEL_81;
    }
    else if ( v26 )
    {
      goto LABEL_81;
    }
    return 0xFFFFFFFFLL;
  }
  if ( !*(_QWORD *)a1 && (*(_BYTE *)(a1 + 40) & 8) == 0 )
  {
    v7 = *(_QWORD *)(a1 + 16);
    if ( v7 )
    {
      v8 = VLESS_ENC_write(v7, a2, v4);
    }
    else
    {
      v27 = *(_QWORD *)(a1 + 32);
      if ( !v27 )
      {
        v29 = *(_QWORD *)(a1 + 64);
        v30 = sub_1004CE6CC(a1, a2, (unsigned int)v4, 0);
        if ( v29 )
        {
          if ( v30 && (sub_1004CE880(a1) & 0x80000000) == 0 )
          {
LABEL_80:
            if ( (*(_BYTE *)(a1 + 41) & 0x20) == 0 )
              return v4;
LABEL_81:
            sub_1004CBFD4(a1);
            return v4;
          }
        }
        else if ( v30 )
        {
          goto LABEL_80;
        }
        return 0xFFFFFFFFLL;
      }
      v8 = sub_10035C748(v27);
    }
    if ( v8 >= 1 && (sub_1004CC9F8(a1) & 0x80000000) == 0 )
      goto LABEL_80;
    return 0xFFFFFFFFLL;
  }
  v10 = 0;
  if ( !(_DWORD)v4 )
  {
LABEL_58:
    sub_1004CBFD4(a1);
    return v10;
  }
  while ( *(_QWORD *)a1 )
  {
    if ( (*(_BYTE *)(a1 + 40) & 8) == 0 && (unsigned int)VLESS_VISION_is_pending_direct_write() && *(_QWORD *)(a1 + 200) )
    {
      if ( !*(_QWORD *)(a1 + 64) )
        return v10;
      if ( (sub_1004CE880(a1) & 0x80000000) != 0 )
        goto LABEL_68;
      if ( *(_QWORD *)(a1 + 200) )
        return v10;
    }
    v11 = (int)v4 - (int)v10;
    if ( (unsigned int)(v4 - v10) >= 0x1FEB )
    {
      if ( !a2 )
        goto LABEL_36;
      v12 = 0;
      v13 = 4;
      if ( v11 + 1 > 4 )
        v13 = v11 + 1;
      v14 = v13 - 3;
      v15 = a2 + 1 + (unsigned int)v10;
      v11 = -1;
      do
      {
        if ( *(_BYTE *)(a2 + (unsigned int)v10 + v12) == 23
          && *(_BYTE *)(v15 + v12) == 3
          && *(_BYTE *)(v15 + v12 + 1) == 3 )
        {
          v11 = v12;
        }
        ++v12;
      }
      while ( v14 != v12 );
      if ( v11 - 8172 <= 0xFFFFFFFFFFFFE028LL )
LABEL_36:
        v11 = 4096;
    }
    if ( !(unsigned int)sub_1004CCE10(a1 + 136, a1 + 144, v11 + 1421, 4096) )
    {
      v9 = 4294967294LL;
      goto LABEL_15;
    }
    v16 = *(void **)(a1 + 136);
    v31 = *(_QWORD *)(a1 + 144);
    v17 = VLESS_VISION_padding(*(_QWORD *)a1, v16, (int)&v31, (void *)(a2 + (unsigned int)v10), v11);
    v18 = v17;
    if ( (v17 & 0x80000000) != 0 )
    {
      *(_DWORD *)(a1 + 48) = -5;
      *(_DWORD *)(a1 + 52) = v17;
      v24 = v17;
LABEL_73:
      if ( (int)v10 <= 0 )
        return v24;
      else
        return (unsigned int)v10;
    }
    if ( !(v17 | v31) )
      goto LABEL_58;
    if ( (unsigned int)VLESS_VISION_is_direct_write(*(_QWORD *)a1) )
    {
      v19 = *(_QWORD *)(a1 + 64);
      v20 = sub_1004CE6CC(a1, *(_QWORD *)(a1 + 136), v31, 1);
      if ( v19 )
      {
        if ( !v20 )
          goto LABEL_57;
LABEL_43:
        if ( (sub_1004CE880(a1) & 0x80000000) != 0 )
          goto LABEL_57;
        goto LABEL_54;
      }
      if ( !v20 )
        goto LABEL_57;
    }
    else
    {
      v21 = *(_QWORD *)(a1 + 16);
      if ( v21 )
      {
        v22 = VLESS_ENC_write(v21, *(_QWORD *)(a1 + 136), v31);
      }
      else
      {
        v23 = *(_QWORD *)(a1 + 32);
        if ( !v23 )
        {
          if ( !(unsigned int)sub_1004CE6CC(a1, *(_QWORD *)(a1 + 136), v31, 0) )
          {
LABEL_57:
            v24 = -1;
            goto LABEL_73;
          }
          goto LABEL_43;
        }
        v22 = sub_10035C748(v23);
      }
      v24 = -1;
      if ( v22 < 1 || v22 != v31 )
        goto LABEL_73;
      if ( (sub_1004CC9F8(a1) & 0x80000000) != 0 )
        goto LABEL_57;
    }
LABEL_54:
    v10 = v18 + (unsigned int)v10;
    if ( (int)v10 >= (int)v4 )
      goto LABEL_58;
  }
  *(_QWORD *)(a1 + 48) = 4294967293LL;
LABEL_68:
  if ( (int)v10 <= 0 )
    return 0xFFFFFFFFLL;
  else
    return (unsigned int)v10;
}
