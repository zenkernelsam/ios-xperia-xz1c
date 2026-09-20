// _VLESS_ENC_get_read_contents @ 0x1004cac98
__int64 __fastcall VLESS_ENC_get_read_contents(__int64 a1, _QWORD *a2, _QWORD *a3)
{
  __int64 result; // x0
  __int64 v7; // x8
  int v8; // w8
  unsigned __int64 v9; // x3
  __int64 v10; // x1
  unsigned __int64 v11; // x8
  __int64 *v12; // x22
  int v13; // w0
  int v14; // w9
  size_t v15; // x22
  unsigned __int64 v16; // x23
  int v17; // w0
  _BOOL4 is_max_nonce; // w23
  char *v19; // x0
  char *v20; // x25
  _QWORD *v21; // x24
  unsigned __int64 v22; // x8
  _QWORD *v23; // x0
  int v24; // w0
  __int64 v25; // x8
  __int64 v26; // x22
  int v27; // w0
  int v28; // w23
  int v29; // w8
  size_t v30; // x25
  __int64 v31; // x1
  size_t v32; // x8
  size_t v33; // x26
  void *v34; // x0
  __int64 v35; // x1
  __int64 v36; // x1
  int v37; // w0
  size_t v38; // x8
  void *v39; // x0
  size_t v40; // x10
  size_t v41; // x22
  void *v42; // x0
  __int64 v43; // [xsp+8h] [xbp-48h] BYREF

  result = 0xFFFFFFFFLL;
  if ( !a1 || !a2 || !a3 )
    return result;
  v7 = *(_QWORD *)(a1 + 944);
  if ( v7 )
  {
LABEL_5:
    *a2 = *(_QWORD *)(a1 + 920) + *(_QWORD *)(a1 + 936);
    *a3 = v7;
    return 1;
  }
  v8 = *(_DWORD *)(a1 + 32);
  if ( v8 == 2 )
  {
LABEL_11:
    if ( !*(_QWORD *)(a1 + 224) && *(_DWORD *)(a1 + 1036) )
    {
      v22 = *(_QWORD *)(a1 + 1008);
      if ( v22 > 0x10 )
      {
LABEL_62:
        v29 = -4;
        goto LABEL_83;
      }
      if ( v22 != 16 )
      {
        while ( 1 )
        {
          v37 = sub_1002A2FF4(*(_QWORD *)(a1 + 16), a1 + 992 + v22, (unsigned int)(16 - v22));
          if ( v37 <= 0 )
            break;
          v22 = *(_QWORD *)(a1 + 1008) + (unsigned int)v37;
          *(_QWORD *)(a1 + 1008) = v22;
          if ( v22 > 0xF )
          {
            if ( v22 == 16 )
              goto LABEL_33;
            return 0xFFFFFFFFLL;
          }
        }
LABEL_61:
        if ( !(unsigned int)sub_1002A3674(*(_QWORD *)(a1 + 16)) )
          goto LABEL_62;
        goto LABEL_73;
      }
LABEL_33:
      v23 = vless_enc_aead_new(
              (char *)(a1 + 992),
              0x10u,
              (char *)(a1 + 100),
              *(_QWORD *)(a1 + 200),
              *(_DWORD *)(a1 + 44));
      *(_QWORD *)(a1 + 224) = v23;
      if ( !v23 )
        goto LABEL_82;
      if ( *(_DWORD *)(a1 + 848) )
      {
        vless_enc_ctr_init(a1 + 240, a1 + 100, *(_QWORD *)(a1 + 200), (__n128 *)(a1 + 992), 1);
        if ( v24 )
          *(_DWORD *)(a1 + 848) = 0;
      }
      sub_1002DC078(a1 + 992, 16);
      *(_QWORD *)(a1 + 1008) = 0;
    }
    v9 = *(_QWORD *)(a1 + 880);
    if ( v9 )
    {
      v10 = *(_QWORD *)(a1 + 872);
      if ( !v10 )
        goto LABEL_62;
      v11 = *(_QWORD *)(a1 + 888);
      if ( v11 > v9 )
        goto LABEL_62;
      v12 = (__int64 *)(a1 + 872);
      if ( v11 < v9 )
      {
        while ( 1 )
        {
          v13 = sub_1002A2FF4(*(_QWORD *)(a1 + 16), *(_QWORD *)(a1 + 872) + v11, (unsigned int)(v9 - v11));
          if ( v13 <= 0 )
            goto LABEL_61;
          v11 = *(_QWORD *)(a1 + 888) + (unsigned int)v13;
          *(_QWORD *)(a1 + 888) = v11;
          v9 = *(_QWORD *)(a1 + 880);
          if ( v11 >= v9 )
          {
            v10 = *v12;
            break;
          }
        }
      }
      if ( !(unsigned int)vless_enc_aead_open(*(_QWORD *)(a1 + 224), v10, (__int64)&v43, v9, 0, v10, v9, 0, 0) )
        goto LABEL_71;
      sub_1002DC078(*(_QWORD *)(a1 + 872), *(_QWORD *)(a1 + 880));
      free(*(void **)(a1 + 872));
      *v12 = 0;
      *(_QWORD *)(a1 + 880) = 0;
      *(_QWORD *)(a1 + 888) = 0;
    }
    v14 = *(_DWORD *)(a1 + 1032);
    if ( v14 != -1 )
    {
LABEL_22:
      v15 = v14;
      v16 = *(_QWORD *)(a1 + 968);
      if ( v16 < v14 )
      {
        while ( 1 )
        {
          v17 = sub_1002A2FF4(*(_QWORD *)(a1 + 16), *(_QWORD *)(a1 + 952) + v16, (unsigned int)(v15 - v16));
          if ( v17 <= 0 )
            break;
          v16 += (unsigned int)v17;
          if ( v16 >= v15 )
            goto LABEL_25;
        }
        *(_QWORD *)(a1 + 968) = v16;
        goto LABEL_61;
      }
LABEL_25:
      *(_QWORD *)(a1 + 968) = v16;
      is_max_nonce = vless_enc_aead_is_max_nonce(*(_QWORD *)(a1 + 224) + 576LL);
      if ( is_max_nonce )
      {
        v19 = (char *)malloc(v15 + 5);
        if ( !v19 )
          goto LABEL_82;
        v20 = v19;
        *(_DWORD *)v19 = *(_DWORD *)(a1 + 1016);
        v19[4] = *(_BYTE *)(a1 + 1020);
        memcpy(v19 + 5, *(const void **)(a1 + 952), v15);
        v21 = vless_enc_aead_new(v20, v15 + 5, (char *)(a1 + 100), *(_QWORD *)(a1 + 200), *(_DWORD *)(a1 + 44));
        free(v20);
        if ( !v21 )
          goto LABEL_82;
      }
      else
      {
        v21 = 0;
      }
      v30 = v15 - 16;
      v31 = *(_QWORD *)(a1 + 920);
      v32 = *(_QWORD *)(a1 + 928);
      if ( !v31 || v30 > v32 )
      {
        if ( v30 <= v32 )
          v33 = *(_QWORD *)(a1 + 928);
        else
          v33 = v15 - 16;
        v34 = realloc(*(void **)(a1 + 920), v33);
        if ( !v34 )
        {
          vless_enc_aead_free(v21, v35);
LABEL_82:
          v29 = -9;
          goto LABEL_83;
        }
        v31 = (__int64)v34;
        *(_QWORD *)(a1 + 920) = v34;
        *(_QWORD *)(a1 + 928) = v33;
      }
      if ( (unsigned int)vless_enc_aead_open(
                           *(_QWORD *)(a1 + 224),
                           v31,
                           (__int64)&v43,
                           v15 - 16,
                           0,
                           *(_QWORD *)(a1 + 952),
                           v15,
                           a1 + 1016,
                           5) )
      {
        if ( is_max_nonce )
        {
          if ( v21 )
          {
            vless_enc_aead_free(*(_DWORD **)(a1 + 224), v36);
            *(_QWORD *)(a1 + 224) = v21;
          }
        }
        *(_DWORD *)(a1 + 1032) = -1;
        *(_QWORD *)(a1 + 1024) = 0;
        *(_QWORD *)(a1 + 968) = 0;
        *(_QWORD *)(a1 + 936) = 0;
        v7 = v43;
        *(_QWORD *)(a1 + 944) = v43;
        goto LABEL_5;
      }
      vless_enc_aead_free(v21, v36);
LABEL_71:
      v29 = -8;
      goto LABEL_83;
    }
    v25 = *(_QWORD *)(a1 + 1024);
    if ( v25 != 5 )
    {
      v26 = 5 - v25;
      while ( 1 )
      {
        v27 = sub_1002A2FF4(*(_QWORD *)(a1 + 16), a1 + 1016 + v25, v26);
        v28 = v27;
        if ( v27 <= 0 )
          break;
        v25 = *(_QWORD *)(a1 + 1024) + (unsigned int)v27;
        *(_QWORD *)(a1 + 1024) = v25;
        v26 -= (unsigned int)v27;
        if ( !v26 )
          goto LABEL_42;
      }
      if ( !(unsigned int)sub_1002A3674(*(_QWORD *)(a1 + 16)) )
      {
        if ( !v28 && !*(_QWORD *)(a1 + 1024) )
          return 0;
        goto LABEL_62;
      }
LABEL_73:
      v29 = -2;
      goto LABEL_83;
    }
LABEL_42:
    if ( *(_DWORD *)(a1 + 848) )
      vless_enc_ctr_xor(a1 + 240, a1 + 1016, a1 + 1016, 5);
    if ( (unsigned int)vless_enc_decode_header(a1 + 1016, (unsigned int *)&v43) )
    {
      if ( *(_DWORD *)(a1 + 1040) )
      {
        vless_enc_ctx_clear_cached_ticket(*(pthread_mutex_t **)(a1 + 8));
        v29 = -11;
      }
      else
      {
        v29 = -10;
      }
LABEL_83:
      *(_DWORD *)(a1 + 36) = v29;
      return 0xFFFFFFFFLL;
    }
    *(_DWORD *)(a1 + 1040) = 0;
    v14 = v43;
    v38 = (int)v43;
    *(_DWORD *)(a1 + 1032) = v43;
    *(_QWORD *)(a1 + 968) = 0;
    v39 = *(void **)(a1 + 952);
    if ( v39 )
    {
      v40 = *(_QWORD *)(a1 + 960);
      if ( v40 >= v38 )
        goto LABEL_22;
    }
    else
    {
      v40 = *(_QWORD *)(a1 + 960);
    }
    if ( v40 <= v38 )
      v41 = v38;
    else
      v41 = v40;
    v42 = realloc(v39, v41);
    if ( !v42 )
      goto LABEL_82;
    *(_QWORD *)(a1 + 952) = v42;
    *(_QWORD *)(a1 + 960) = v41;
    v14 = *(_DWORD *)(a1 + 1032);
    goto LABEL_22;
  }
  if ( v8 != 1 )
  {
    *(_DWORD *)(a1 + 36) = -4;
    return result;
  }
  result = VLESS_ENC_connect(a1);
  if ( (int)result > 0 )
  {
    v7 = *(_QWORD *)(a1 + 944);
    if ( v7 )
      goto LABEL_5;
    goto LABEL_11;
  }
  return result;
}
