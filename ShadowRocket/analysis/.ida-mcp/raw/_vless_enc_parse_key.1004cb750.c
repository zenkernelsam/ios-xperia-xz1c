// _vless_enc_parse_key @ 0x1004cb750
__int64 __fastcall vless_enc_parse_key(char *__s1, __int64 a2)
{
  __int64 v2; // x20
  char *v5; // x21
  char *v6; // x0
  char *v7; // x20
  int v8; // w22
  int v9; // w8
  int v11; // w21
  char *v12; // x0
  char *v13; // x20
  int v14; // w22
  int v15; // w8
  char *v16; // x20
  int v17; // t1
  __int64 v18; // x23
  int v19; // w25
  char *v20; // x0
  char *v21; // x21
  size_t v22; // x22
  char *v23; // x0
  char *v24; // x0
  __int64 v25; // x26
  char *v26; // x23
  size_t v27; // x24
  void *v28; // x0
  size_t v29; // x8
  __int128 v30; // q1
  __int64 v31; // x8
  size_t v32; // x20
  const char **v33; // x22
  __int64 v34; // x23
  const char *v35; // t1
  char *v36; // x0
  char *v37; // x20
  __int64 v38; // x22
  int v39; // w21
  __int64 v40; // x19
  void **v41; // x21
  void *v42; // t1
  _QWORD v43[2]; // [xsp+8h] [xbp-908h] BYREF
  size_t __size; // [xsp+18h] [xbp-8F8h] BYREF
  _OWORD __src[128]; // [xsp+20h] [xbp-8F0h] BYREF
  _QWORD v46[17]; // [xsp+820h] [xbp-F0h] BYREF

  v2 = 0xFFFFFFFFLL;
  if ( __s1 && a2 )
  {
    if ( !*__s1 || !strcmp(__s1, "none") )
      return 1;
    if ( !strncmp(__s1, "mlkem768x25519plus.", 0x13u) )
    {
      v5 = __s1 + 19;
      v6 = strchr(v5, 46);
      if ( v6 )
      {
        v7 = v6;
        v8 = (_DWORD)v6 - (_DWORD)v5;
        if ( (unsigned int)sub_100406FC0((int)v5, (int)v6 - (int)v5, "native") )
        {
          v9 = 0;
        }
        else if ( (unsigned int)sub_100406FC0((int)v5, v8, "xorpub") )
        {
          v9 = 1;
        }
        else
        {
          if ( !(unsigned int)sub_100406FC0((int)v5, v8, "random") )
            return 0xFFFFFFFFLL;
          v9 = 2;
        }
        *(_DWORD *)(a2 + 32) = v9;
        v11 = (_DWORD)v7 + 1;
        v12 = strchr(v7 + 1, 46);
        if ( v12 )
        {
          v13 = v12;
          v14 = (_DWORD)v12 - v11;
          if ( (unsigned int)sub_100406FC0(v11, (int)v12 - v11, "1rtt") )
          {
            v15 = 0;
LABEL_20:
            *(_DWORD *)(a2 + 36) = v15;
            *(_QWORD *)(a2 + 16) = 0;
            *(_QWORD *)(a2 + 24) = 0;
            *(_QWORD *)(a2 + 8) = 0;
            v17 = (unsigned __int8)v13[1];
            v16 = v13 + 1;
            memset(v46, 0, 128);
            if ( v17 )
            {
              v18 = 0;
              v19 = 0;
              do
              {
                v20 = strchr(v16, 46);
                v21 = v20;
                if ( v20 )
                  v22 = v20 - v16;
                else
                  v22 = strlen(v16);
                if ( v22 > 0x13 )
                {
                  __size = 2048;
                  if ( (unsigned int)vless_enc_base64url_decode(v16, v22, __src, &__size)
                    || __size != 1184 && __size != 32 )
                  {
                    goto LABEL_54;
                  }
                  v24 = (char *)realloc(*(void **)(a2 + 8), 6264LL * *(_QWORD *)(a2 + 16) + 6264);
                  if ( !v24 )
                    goto LABEL_54;
                  *(_QWORD *)(a2 + 8) = v24;
                  v25 = *(_QWORD *)(a2 + 16);
                  v26 = &v24[6264 * v25];
                  bzero(v26, 0x1878u);
                  v27 = __size;
                  v28 = malloc(__size);
                  *((_QWORD *)v26 + 1) = v28;
                  if ( !v28 )
                    goto LABEL_54;
                  memcpy(v28, __src, v27);
                  *((_QWORD *)v26 + 2) = v27;
                  *(_QWORD *)(a2 + 16) = v25 + 1;
                  vless_enc_hash256(v26 + 24, __src, v27);
                  v29 = __size;
                  if ( __size == 32 )
                  {
                    *(_DWORD *)v26 = 0;
                    v30 = __src[1];
                    *(_OWORD *)(v26 + 56) = __src[0];
                    *(_OWORD *)(v26 + 72) = v30;
                    v18 = *(_QWORD *)(a2 + 24) + 64LL;
                  }
                  else
                  {
                    *(_DWORD *)v26 = 1;
                    v43[0] = __src;
                    v43[1] = v29;
                    if ( !(unsigned int)sub_1002DCDE0(v26 + 56, v43) )
                      goto LABEL_54;
                    v18 = *(_QWORD *)(a2 + 24) + 1120LL;
                  }
                  *(_QWORD *)(a2 + 24) = v18;
                }
                else if ( v19 <= 15 )
                {
                  v23 = strndup(v16, v22);
                  v46[v19] = v23;
                  if ( !v23 )
                    goto LABEL_54;
                  ++v19;
                }
                if ( v21 )
                  v16 = v21 + 1;
                else
                  v16 += v22;
              }
              while ( *v16 );
              v31 = *(_QWORD *)(a2 + 16);
              if ( v31 )
                *(_QWORD *)(a2 + 24) = v18 - 32;
              if ( v19 >= 1 )
              {
                v32 = 0;
                v33 = (const char **)v46;
                v34 = (unsigned int)v19;
                do
                {
                  v35 = *v33++;
                  v32 += strlen(v35) + 1;
                  --v34;
                }
                while ( v34 );
                v36 = (char *)malloc(v32);
                if ( !v36 )
                  goto LABEL_54;
                v37 = v36;
                v38 = 0;
                *v36 = 0;
                do
                {
                  if ( v38 * 8 )
                    *(_WORD *)&v37[strlen(v37)] = 46;
                  strcat(v37, (const char *)v46[v38++]);
                }
                while ( v19 != v38 );
                v39 = vless_enc_parse_padding(v37, a2);
                free(v37);
                if ( v39 )
                {
LABEL_54:
                  v2 = 0xFFFFFFFFLL;
                  goto LABEL_60;
                }
                v31 = *(_QWORD *)(a2 + 16);
              }
            }
            else
            {
              v19 = 0;
              v31 = 0;
            }
            if ( v31 )
              v2 = 0;
            else
              v2 = 0xFFFFFFFFLL;
LABEL_60:
            if ( v19 >= 1 )
            {
              v40 = (unsigned int)v19;
              v41 = (void **)v46;
              do
              {
                v42 = *v41++;
                free(v42);
                --v40;
              }
              while ( v40 );
            }
            return v2;
          }
          if ( (unsigned int)sub_100406FC0(v11, v14, "0rtt") )
          {
            v15 = 1;
            goto LABEL_20;
          }
        }
        return 0xFFFFFFFFLL;
      }
    }
  }
  return v2;
}
