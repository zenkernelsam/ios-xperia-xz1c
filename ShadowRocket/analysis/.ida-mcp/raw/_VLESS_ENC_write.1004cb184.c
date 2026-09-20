// _VLESS_ENC_write @ 0x1004cb184
__int64 __fastcall VLESS_ENC_write(__int64 a1, __int64 a2, int a3)
{
  __int64 v3; // x21
  int v7; // w8
  __int64 v8; // x0
  __int64 v9; // x2
  void **v10; // x20
  int v11; // w0
  unsigned int v12; // w8
  unsigned __int64 v13; // x1
  char *v14; // x0
  __int64 v15; // x22
  __int64 v16; // x8
  unsigned __int64 v17; // x28
  _QWORD *v18; // x20
  __int64 v19; // x8
  unsigned __int64 v20; // x8
  __int64 v21; // x26
  unsigned __int64 v22; // x23
  char *v23; // x21
  char *v24; // x0
  unsigned __int64 v25; // x8
  unsigned __int64 v26; // x25
  char *v27; // x0
  char *v28; // x22
  char *v29; // x24
  __int64 v30; // x20
  __int64 v31; // x27
  _BOOL4 is_max_nonce; // w26
  __int64 v33; // x3
  __int64 v34; // x27
  _QWORD *v35; // x0
  __int64 v36; // x1
  _QWORD *v37; // x26
  size_t v38; // x26
  unsigned __int64 v39; // x21
  int v40; // w0
  void *v41; // x0
  void *v42; // x20
  int v43; // w8
  int v44; // w8
  unsigned __int64 v46; // [xsp+10h] [xbp-70h]
  __int64 v47; // [xsp+20h] [xbp-60h]
  char v48[8]; // [xsp+28h] [xbp-58h] BYREF

  v3 = 0;
  if ( a1 && a2 && a3 >= 1 )
  {
    v7 = *(_DWORD *)(a1 + 32);
    if ( v7 == 2 )
      goto LABEL_7;
    if ( v7 != 1 )
    {
LABEL_50:
      v44 = -4;
LABEL_51:
      *(_DWORD *)(a1 + 36) = v44;
      return 0xFFFFFFFFLL;
    }
    v8 = VLESS_ENC_connect(a1);
    if ( (int)v8 > 0 )
    {
LABEL_7:
      v9 = *(_QWORD *)(a1 + 904);
      if ( v9 )
      {
        v3 = *(_QWORD *)(a1 + 912);
        if ( v3 )
        {
          v10 = (void **)(a1 + 896);
          while ( 1 )
          {
            v11 = sub_1002A323C(*(_QWORD *)(a1 + 24), *(_QWORD *)(a1 + 896), v9);
            if ( v11 <= 0 )
              break;
            v12 = v11;
            v13 = *(_QWORD *)(a1 + 904);
            v14 = *(char **)(a1 + 896);
            if ( v13 <= v12 )
            {
              sub_1002DC078(v14, v13);
              free(*v10);
              *v10 = 0;
              *(_QWORD *)(a1 + 904) = 0;
              *(_QWORD *)(a1 + 912) = 0;
              return v3;
            }
            v15 = v12;
            memmove(v14, &v14[v12], v13 - v12);
            v16 = *(_QWORD *)(a1 + 904);
            v9 = v16 - v15;
            *(_QWORD *)(a1 + 904) = v16 - v15;
            if ( v16 == v15 )
              return v3;
          }
          if ( !(unsigned int)sub_1002A3674(*(_QWORD *)(a1 + 24)) )
            goto LABEL_50;
          v44 = -3;
          goto LABEL_51;
        }
      }
      v47 = a2;
      v17 = 0;
      v18 = (_QWORD *)(a1 + 896);
      v19 = (unsigned int)a3;
      v46 = (unsigned int)a3;
      while ( 1 )
      {
        v20 = v19 - v17;
        if ( v20 >= 0x2000 )
          v21 = 0x2000;
        else
          v21 = v20;
        v22 = v21 + 21;
        v23 = *(char **)(a1 + 976);
        if ( (unsigned __int64)(v21 + 21) > *(_QWORD *)(a1 + 984) )
        {
          v24 = (char *)realloc(*(void **)(a1 + 976), v21 + 21);
          if ( !v24 )
            goto LABEL_54;
          v23 = v24;
          *(_QWORD *)(a1 + 976) = v24;
          *(_QWORD *)(a1 + 984) = v22;
        }
        if ( *v18 && (v25 = *(_QWORD *)(a1 + 904)) != 0 )
        {
          if ( v25 > -22 - v21 || (v26 = v25 + v22, (v27 = (char *)malloc(v25 + v22)) == 0) )
          {
LABEL_54:
            v43 = -9;
            goto LABEL_56;
          }
          v28 = v27;
          v29 = v27;
        }
        else
        {
          v28 = 0;
          v26 = v21 + 21;
          v29 = v23;
        }
        v30 = v21;
        v31 = v21 + 16;
        vless_enc_encode_header((__int64)v23, v21 + 16);
        is_max_nonce = vless_enc_aead_is_max_nonce(*(_QWORD *)(a1 + 216) + 576LL);
        v33 = v31;
        v34 = v30;
        if ( !(unsigned int)vless_enc_aead_seal(
                              *(_QWORD *)(a1 + 216),
                              (__int64)(v23 + 5),
                              (__int64)v48,
                              v33,
                              0,
                              v47 + v17,
                              v30,
                              (__int64)v23,
                              5) )
        {
          free(v28);
          v43 = -7;
          goto LABEL_56;
        }
        if ( is_max_nonce )
        {
          v35 = vless_enc_aead_new(v23, v22, (char *)(a1 + 100), *(_QWORD *)(a1 + 200), *(_DWORD *)(a1 + 44));
          if ( !v35 )
            goto LABEL_52;
          v37 = v35;
          vless_enc_aead_free(*(_DWORD **)(a1 + 216), v36);
          *(_QWORD *)(a1 + 216) = v37;
        }
        if ( *(_DWORD *)(a1 + 848) )
          vless_enc_ctr_xor(a1 + 240, (__int64)v23, (__int64)v23, 5);
        if ( v28 )
        {
          v38 = *(_QWORD *)(a1 + 904);
          memcpy(v28, *(const void **)(a1 + 896), v38);
          memcpy(&v28[v38], v23, v22);
        }
        if ( v26 )
          break;
LABEL_39:
        v18 = (_QWORD *)(a1 + 896);
        if ( v28 )
        {
          sub_1002DC078(*(_QWORD *)(a1 + 896), *(_QWORD *)(a1 + 904));
          free(*(void **)(a1 + 896));
          *(_QWORD *)(a1 + 896) = 0;
          *(_QWORD *)(a1 + 904) = 0;
          *(_QWORD *)(a1 + 912) = 0;
        }
        free(v28);
        v17 += v34;
        v19 = v46;
        if ( v17 >= v46 )
          return v17;
      }
      v39 = 0;
      while ( 1 )
      {
        v40 = sub_1002A323C(*(_QWORD *)(a1 + 24), &v29[v39], v26 - v39);
        if ( v40 <= 0 )
          break;
        v39 += (unsigned int)v40;
        if ( v39 >= v26 )
          goto LABEL_39;
      }
      if ( (unsigned int)sub_1002A3674(*(_QWORD *)(a1 + 24)) )
      {
        v41 = malloc(v26 - v39);
        if ( !v41 )
        {
LABEL_52:
          free(v28);
          *(_QWORD *)(a1 + 32) = 0xFFFFFFF7FFFFFFFFLL;
          goto LABEL_57;
        }
        v42 = v41;
        memcpy(v41, &v29[v39], v26 - v39);
        sub_1002DC078(*(_QWORD *)(a1 + 896), *(_QWORD *)(a1 + 904));
        free(*(void **)(a1 + 896));
        *(_QWORD *)(a1 + 896) = v42;
        *(_QWORD *)(a1 + 904) = v26 - v39;
        *(_QWORD *)(a1 + 912) = v34;
        free(v28);
        v43 = -3;
      }
      else
      {
        free(v28);
        v43 = -4;
      }
LABEL_56:
      *(_DWORD *)(a1 + 36) = v43;
LABEL_57:
      if ( v17 )
        return (unsigned int)v17;
      else
        return 0xFFFFFFFFLL;
    }
    else
    {
      return v8;
    }
  }
  return v3;
}
