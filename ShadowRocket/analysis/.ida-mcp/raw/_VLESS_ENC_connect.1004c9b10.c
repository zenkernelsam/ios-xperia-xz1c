// _VLESS_ENC_connect @ 0x1004c9b10
__int64 __fastcall VLESS_ENC_connect(__int64 a1)
{
  __int64 v2; // x22
  int v3; // w8
  __int64 v4; // x20
  unsigned __int64 v5; // x8
  unsigned __int64 v6; // x10
  __int64 v7; // x10
  unsigned __int64 v8; // x8
  unsigned __int64 v9; // x9
  unsigned __int64 v10; // x23
  int v11; // w0
  __int64 v12; // x9
  __int64 v13; // x23
  unsigned __int64 *v16; // x23
  __int64 v17; // x9
  unsigned __int64 *v18; // x24
  __int64 v19; // x8
  unsigned int v20; // w8
  int v21; // w0
  int v22; // w0
  unsigned __int64 v23; // x6
  __int64 v24; // x8
  int v25; // w0
  __int64 v26; // x1
  __int128 v27; // q1
  __int128 v28; // q1
  _QWORD *v29; // x0
  int v30; // w0
  unsigned __int64 v31; // x8
  int v32; // w0
  __int64 v33; // x20
  int v34; // w8
  unsigned int v35; // w21
  time_t v36; // x0
  __int64 v37; // x0
  __int64 v38; // x9
  __int64 v39; // x8
  __int64 v40; // x0
  __int64 v41; // x1
  int v42; // w0
  int v43; // w0
  unsigned __int64 v44; // x8
  int v45; // w0
  __int64 v46; // x20
  void *v47; // x0
  _BYTE v48[8]; // [xsp+10h] [xbp-4F0h] BYREF
  _OWORD v49[2]; // [xsp+18h] [xbp-4E8h] BYREF
  _OWORD v50[2]; // [xsp+38h] [xbp-4C8h] BYREF
  unsigned __int16 v51[544]; // [xsp+58h] [xbp-4A8h] BYREF
  __int64 v52; // [xsp+498h] [xbp-68h] BYREF

  if ( !a1 || !*(_QWORD *)(a1 + 16) || !*(_QWORD *)(a1 + 24) )
    return 4294967292LL;
  if ( *(_DWORD *)(a1 + 32) == 2 )
    return 1;
  v2 = *(_QWORD *)(a1 + 208);
  v3 = *(_DWORD *)(a1 + 40);
  v4 = 4294967289LL;
  if ( v3 <= 3 )
  {
    if ( v3 > 1 )
    {
      if ( v3 != 2 )
      {
        v16 = (unsigned __int64 *)(v2 + 10376);
        v17 = *(_QWORD *)(v2 + 10376);
        v18 = (unsigned __int64 *)(v2 + 10368);
        v19 = *(_QWORD *)(v2 + 10368);
        if ( v17 == v19 )
        {
LABEL_60:
          if ( (unsigned int)vless_enc_aead_open(
                               *(_QWORD *)(a1 + 224),
                               (__int64)v51,
                               (__int64)v50,
                               16,
                               0,
                               v2 + 10336,
                               32,
                               0,
                               0) )
          {
            *(_OWORD *)(a1 + 856) = *(_OWORD *)v51;
            v32 = vless_enc_decode_length(v51);
            v33 = *(_QWORD *)(a1 + 8);
            v34 = *(_DWORD *)(v33 + 36);
            if ( v34 && (v35 = v32, v32 >= 1) )
            {
              v36 = vless_enc_time_now();
              vless_enc_ctx_store_cached_ticket((pthread_mutex_t *)v33, (__int128 *)(a1 + 100), v51, v36 + v35);
            }
            else if ( v34 )
            {
              vless_enc_ctx_clear_cached_ticket(*(pthread_mutex_t **)(a1 + 8));
            }
            v39 = 0;
            *(_DWORD *)(a1 + 40) = 4;
            *v18 = 0;
            LODWORD(v38) = 18;
            *v16 = 18;
            goto LABEL_78;
          }
LABEL_68:
          v4 = 4294967288LL;
          v40 = a1;
          v41 = 4294967288LL;
LABEL_96:
          sub_1004CA804(v40, v41);
          return v4;
        }
        goto LABEL_58;
      }
    }
    else
    {
      if ( v3 )
      {
        if ( v3 != 1 )
          return v4;
        v5 = *(_QWORD *)(v2 + 16);
      }
      else
      {
        *(_DWORD *)(a1 + 32) = 1;
        v37 = sub_1004CA1B0(a1);
        if ( (_DWORD)v37 )
        {
          v4 = v37;
          goto LABEL_92;
        }
        if ( *(_DWORD *)(a1 + 1036) )
        {
          if ( *(_DWORD *)(*(_QWORD *)(a1 + 8) + 32LL) == 2 )
          {
            vless_enc_ctr_init(a1 + 240, a1 + 100, *(_QWORD *)(a1 + 200), (__n128 *)(a1 + 52), 0);
            if ( !v42 )
              *(_DWORD *)(a1 + 848) = 1;
          }
          sub_1004CA87C(a1);
          *(_DWORD *)(a1 + 40) = 6;
          goto LABEL_47;
        }
        v5 = 0;
        v2 = *(_QWORD *)(a1 + 208);
        *(_QWORD *)(v2 + 16) = 0;
        *(_DWORD *)(a1 + 40) = 1;
      }
      if ( v5 < *(_QWORD *)(v2 + 8) )
      {
        v6 = *(_QWORD *)(v2 + 144);
        while ( v6 < *(_QWORD *)(v2 + 136) )
        {
          if ( *(_QWORD *)(v2 + 152) > vless_enc_time_now_ms() )
            goto LABEL_97;
          *(_QWORD *)(v2 + 152) = 0;
          v7 = *(_QWORD *)(v2 + 144);
          v9 = *(_QWORD *)(v2 + 8);
          v8 = *(_QWORD *)(v2 + 16);
          if ( *(_QWORD *)(v2 + 24 + 8 * v7) >= v9 )
            v10 = *(_QWORD *)(v2 + 8);
          else
            v10 = *(_QWORD *)(v2 + 24 + 8 * v7);
          if ( v10 <= v8 )
          {
            v6 = v7 + 1;
            *(_QWORD *)(v2 + 144) = v6;
          }
          else
          {
            v11 = sub_1002A323C(*(_QWORD *)(a1 + 24), *(_QWORD *)v2 + v8, (unsigned int)(v10 - v8));
            if ( v11 <= 0 )
            {
              if ( !(unsigned int)sub_1002A3674(*(_QWORD *)(a1 + 24)) )
                goto LABEL_95;
LABEL_94:
              v4 = 4294967293LL;
              goto LABEL_86;
            }
            v8 = *(_QWORD *)(v2 + 16) + (unsigned int)v11;
            *(_QWORD *)(v2 + 16) = v8;
            if ( v8 < v10 )
              goto LABEL_94;
            v12 = *(_QWORD *)(v2 + 144);
            v13 = *(unsigned int *)(v2 + 96 + 4 * v12);
            v6 = v12 + 1;
            *(_QWORD *)(v2 + 144) = v12 + 1;
            v9 = *(_QWORD *)(v2 + 8);
            if ( (int)v13 >= 1 && v8 < v9 )
            {
              *(_QWORD *)(v2 + 152) = vless_enc_time_now_ms() + v13;
LABEL_97:
              v4 = 4294967284LL;
              goto LABEL_86;
            }
          }
          if ( v8 >= v9 )
            goto LABEL_27;
        }
        goto LABEL_69;
      }
LABEL_27:
      free(*(void **)v2);
      *(_QWORD *)v2 = 0;
      *(_QWORD *)(v2 + 8) = 0;
      *(_QWORD *)(v2 + 16) = 0;
      *(_DWORD *)(a1 + 40) = 2;
    }
    v23 = *(_QWORD *)(v2 + 10328);
    v24 = *(_QWORD *)(v2 + 10320);
    if ( v23 != v24 )
    {
      v25 = sub_1002A2FF4(*(_QWORD *)(a1 + 16), v2 + v24 + 9184, (unsigned int)(v23 - v24));
      if ( v25 <= 0 )
        goto LABEL_84;
      v23 = *(_QWORD *)(v2 + 10320) + (unsigned int)v25;
      *(_QWORD *)(v2 + 10320) = v23;
      if ( v23 < *(_QWORD *)(v2 + 10328) )
        goto LABEL_85;
    }
    if ( !(unsigned int)vless_enc_aead_open(
                          *(_QWORD *)(a1 + 232),
                          (__int64)v51,
                          (__int64)v48,
                          1120,
                          (__int64)&VLESS_ENC_MAX_NONCE,
                          v2 + 9184,
                          v23,
                          0,
                          0) )
      goto LABEL_68;
    vless_enc_aead_free(*(_DWORD **)(a1 + 232), v26);
    *(_QWORD *)(a1 + 232) = 0;
    if ( !(unsigned int)sub_1002DCDA0(v50, v51, 1088, v2 + 160) )
    {
LABEL_69:
      v4 = 4294967289LL;
      v40 = a1;
      v41 = 4294967289LL;
      goto LABEL_96;
    }
    if ( !(unsigned int)sub_1002B8824(v49, v2 + 7936, &v52) )
    {
      v4 = 4294967289LL;
      goto LABEL_92;
    }
    v27 = v50[1];
    *(_OWORD *)(a1 + 100) = v50[0];
    *(_OWORD *)(a1 + 116) = v27;
    v28 = v49[1];
    *(_OWORD *)(a1 + 132) = v49[0];
    *(_OWORD *)(a1 + 148) = v28;
    *(_OWORD *)(a1 + 164) = *(_OWORD *)(a1 + 68);
    *(_OWORD *)(a1 + 180) = *(_OWORD *)(a1 + 84);
    *(_QWORD *)(a1 + 200) = 96;
    *(_QWORD *)(a1 + 216) = vless_enc_aead_new(
                              (char *)(v2 + 7968),
                              0x4C0u,
                              (char *)(a1 + 100),
                              0x60u,
                              *(_DWORD *)(a1 + 44));
    v29 = vless_enc_aead_new((char *)v51, 0x460u, (char *)(a1 + 100), 0x60u, *(_DWORD *)(a1 + 44));
    *(_QWORD *)(a1 + 224) = v29;
    v4 = 4294967287LL;
    if ( !*(_QWORD *)(a1 + 216) || !v29 )
      goto LABEL_92;
    v19 = 0;
    v16 = (unsigned __int64 *)(v2 + 10376);
    v18 = (unsigned __int64 *)(v2 + 10368);
    *(_OWORD *)(v2 + 10368) = xmmword_100673B10;
    *(_DWORD *)(a1 + 40) = 3;
    LODWORD(v17) = 32;
LABEL_58:
    v30 = sub_1002A2FF4(*(_QWORD *)(a1 + 16), v2 + 10336 + v19, (unsigned int)(v17 - v19));
    if ( v30 > 0 )
    {
      v31 = *v18 + (unsigned int)v30;
      *v18 = v31;
      if ( v31 >= *v16 )
        goto LABEL_60;
LABEL_85:
      v4 = 4294967294LL;
LABEL_86:
      *(_DWORD *)(a1 + 36) = v4;
      return v4;
    }
LABEL_84:
    if ( !(unsigned int)sub_1002A3674(*(_QWORD *)(a1 + 16)) )
    {
LABEL_95:
      v4 = 4294967292LL;
      v40 = a1;
      v41 = 4294967292LL;
      goto LABEL_96;
    }
    goto LABEL_85;
  }
  if ( v3 <= 5 )
  {
    if ( v3 != 4 )
    {
LABEL_32:
      *(_DWORD *)(a1 + 40) = 6;
      goto LABEL_41;
    }
    v38 = *(_QWORD *)(v2 + 10376);
    v39 = *(_QWORD *)(v2 + 10368);
    if ( v38 == v39 )
      goto LABEL_80;
LABEL_78:
    v43 = sub_1002A2FF4(*(_QWORD *)(a1 + 16), v2 + 10336 + v39, (unsigned int)(v38 - v39));
    if ( v43 > 0 )
    {
      v44 = *(_QWORD *)(v2 + 10368) + (unsigned int)v43;
      *(_QWORD *)(v2 + 10368) = v44;
      if ( v44 >= *(_QWORD *)(v2 + 10376) )
      {
LABEL_80:
        if ( (unsigned int)vless_enc_aead_open(
                             *(_QWORD *)(a1 + 224),
                             (__int64)v50,
                             (__int64)v51,
                             2,
                             0,
                             v2 + 10336,
                             18,
                             0,
                             0) )
        {
          v45 = vless_enc_decode_length((unsigned __int16 *)v50);
          *(_DWORD *)(v2 + 10384) = v45;
          *(_QWORD *)(v2 + 10392) = 0;
          if ( v45 < 1 )
          {
            *(_OWORD *)(a1 + 880) = 0u;
            goto LABEL_32;
          }
          v46 = (unsigned int)v45;
          v47 = malloc((unsigned int)v45);
          *(_QWORD *)(a1 + 872) = v47;
          if ( v47 )
          {
            *(_QWORD *)(a1 + 880) = v46;
            *(_QWORD *)(a1 + 888) = 0;
            goto LABEL_32;
          }
          v4 = 4294967287LL;
        }
        else
        {
          v4 = 4294967288LL;
        }
LABEL_92:
        v40 = a1;
        v41 = v4;
        goto LABEL_96;
      }
      goto LABEL_85;
    }
    goto LABEL_84;
  }
  if ( v3 == 6 )
  {
LABEL_41:
    if ( *(_DWORD *)(*(_QWORD *)(a1 + 8) + 32LL) == 2 )
    {
      vless_enc_ctr_init(a1 + 240, a1 + 100, *(_QWORD *)(a1 + 200), (__n128 *)(a1 + 52), 0);
      if ( !v21 )
      {
        *(_DWORD *)(a1 + 848) = 1;
        if ( !*(_DWORD *)(a1 + 1036) )
        {
          vless_enc_ctr_init(a1 + 240, a1 + 100, *(_QWORD *)(a1 + 200), (__n128 *)(a1 + 856), 1);
          if ( v22 )
            *(_DWORD *)(a1 + 848) = 0;
        }
      }
    }
    sub_1004CA87C(a1);
LABEL_47:
    *(_QWORD *)(a1 + 32) = 2;
    return 1;
  }
  if ( v3 == 7 )
  {
    sub_1004CA87C(a1);
    v20 = *(_DWORD *)(a1 + 36);
    if ( v20 )
      return v20;
    else
      return 4294967289LL;
  }
  return v4;
}
