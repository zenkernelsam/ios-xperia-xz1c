// _vless_enc_parse_padding @ 0x1004cb538
__int64 __fastcall vless_enc_parse_padding(char *__s, __int64 a2)
{
  char *v2; // x20
  __int64 v3; // x8
  int v5; // w27
  int v6; // w26
  char *v7; // x0
  char *v8; // x21
  size_t v9; // x22
  char *v10; // x0
  const char *v11; // x24
  char *v12; // x0
  const char *v13; // x25
  int v14; // w23
  int v15; // w24
  int v16; // w0
  unsigned __int64 v17; // x8
  int *v18; // x8
  int v19; // w8
  unsigned __int64 v20; // x8
  int *v21; // x8
  __int64 v23; // [xsp+8h] [xbp-A8h]
  __int64 v24; // [xsp+10h] [xbp-A0h]
  char __sa[64]; // [xsp+18h] [xbp-98h] BYREF

  if ( !__s )
    return 0;
  v2 = __s;
  v3 = (unsigned __int8)*__s;
  if ( *__s )
  {
    *(_QWORD *)(a2 + 136) = 0;
    *(_QWORD *)(a2 + 240) = 0;
    v3 = (unsigned __int8)*__s;
    if ( *__s )
    {
      v5 = 0;
      v6 = 0;
      v23 = a2 + 40;
      v24 = a2 + 144;
      do
      {
        v7 = strchr(v2, 46);
        v8 = v7;
        if ( v7 )
          v9 = v7 - v2;
        else
          v9 = strlen(v2);
        if ( v9 > 0x3F )
          return 0xFFFFFFFFLL;
        __memcpy_chk(__sa, v2, v9, 64);
        __sa[v9] = 0;
        v10 = strchr(__sa, 45);
        if ( !v10 )
          return 0xFFFFFFFFLL;
        *v10 = 0;
        v11 = v10 + 1;
        v12 = strchr(v10 + 1, 45);
        if ( !v12 )
          return 0xFFFFFFFFLL;
        *v12 = 0;
        v13 = v12 + 1;
        if ( !__sa[0] || !*v11 || !*v13 )
          return 0xFFFFFFFFLL;
        v14 = atoi(__sa);
        v15 = atoi(v11);
        v16 = atoi(v13);
        if ( (v5 & 1) != 0 )
        {
          v20 = *(_QWORD *)(a2 + 240);
          if ( v20 <= 7 )
          {
            *(_QWORD *)(a2 + 240) = v20 + 1;
            v21 = (int *)(v24 + 12 * v20);
            *v21 = v14;
            v21[1] = v15;
            v21[2] = v16;
          }
        }
        else
        {
          if ( !v5 )
          {
            v3 = 0xFFFFFFFFLL;
            if ( v14 < 100 || v15 < 35 || v16 < 35 )
              return v3;
          }
          v17 = *(_QWORD *)(a2 + 136);
          if ( v17 <= 7 )
          {
            *(_QWORD *)(a2 + 136) = v17 + 1;
            v18 = (int *)(v23 + 12 * v17);
            *v18 = v14;
            v18[1] = v15;
            v18[2] = v16;
            if ( v15 <= v16 )
              v19 = v16;
            else
              v19 = v15;
            v6 += v19;
          }
        }
        ++v5;
        if ( v8 )
          v2 = v8 + 1;
        else
          v2 += v9;
      }
      while ( *v2 );
      if ( v6 <= 65553 )
        return 0;
      else
        return 0xFFFFFFFFLL;
    }
  }
  return v3;
}
