// _http_post_client_encode @ 0x1004a0bac
__int64 __fastcall http_post_client_encode(__int64 a1, char **a2, __int64 a3, size_t *a4)
{
  __int64 v5; // x20
  char *v9; // x23
  int v10; // w22
  int v11; // w22
  char *v12; // x24
  const char *v13; // x1
  void *v14; // x0
  __int64 v15; // x22
  int v16; // w28
  int v17; // w10
  char *v18; // x10
  int v19; // w11
  void *v20; // x26
  char *v21; // x25
  int v22; // w12
  _BYTE *v23; // x8
  int v24; // w13
  int v25; // t1
  int v26; // w27
  int v27; // w19
  char *v28; // x0
  size_t v29; // x1
  void *v30; // x0
  size_t *v32; // [xsp+20h] [xbp-920h]
  int v33; // [xsp+2Ch] [xbp-914h]
  char v34[32]; // [xsp+30h] [xbp-910h] BYREF
  char v35; // [xsp+50h] [xbp-8F0h]
  char __str[128]; // [xsp+60h] [xbp-8E0h] BYREF
  _QWORD v37[128]; // [xsp+E0h] [xbp-860h]
  char __dst[1024]; // [xsp+4E0h] [xbp-460h] BYREF

  v5 = *(_QWORD *)(a1 + 72);
  if ( !*(_DWORD *)v5 )
  {
    v9 = *a2;
    v10 = *(_DWORD *)(a1 + 48);
    v11 = (xorshift128plus(a1) & 0x3F) + v10;
    v12 = (char *)malloc((int)a3 + 4096);
    if ( v11 >= (int)a3 )
      v11 = a3;
    http_simple_encode_head(v5, v9, v11);
    v13 = *(const char **)(a1 + 8);
    v33 = v11;
    if ( v13 && *v13 || (v13 = *(const char **)a1) != 0 )
      v14 = strncpy(__dst, v13, 0x400u);
    else
      bzero(__dst, 0x400u);
    v15 = 0;
    v37[0] = __dst;
    v16 = 1;
    while ( 1 )
    {
      v17 = (unsigned __int8)__dst[v15];
      if ( !__dst[v15] )
      {
        v20 = 0;
        goto LABEL_35;
      }
      if ( v17 == 35 )
        break;
      if ( v17 == 44 )
      {
        v18 = &__dst[v15 + 1];
        v19 = (unsigned __int8)*v18;
        __dst[v15++] = 0;
        v37[v16] = v18;
        if ( v19 )
          ++v16;
      }
      else
      {
        ++v15;
      }
    }
    v32 = a4;
    v21 = &__dst[(unsigned int)(v15 + 1)];
    v14 = malloc(0x800u);
    v20 = v14;
    v22 = (unsigned __int8)*v21;
    v23 = v14;
    if ( *v21 )
    {
      v24 = 0;
      v23 = v14;
      do
      {
        if ( v24 )
        {
          if ( v22 == 110 )
          {
            *(_WORD *)v23++ = 2573;
          }
          else
          {
            *v23 = 92;
            if ( v22 != 92 )
              *++v23 = *v21;
          }
        }
        else
        {
          if ( v22 == 92 )
          {
            v24 = 1;
            goto LABEL_31;
          }
          if ( v22 == 10 )
          {
            *v23++ = 13;
            LOBYTE(v22) = *v21;
          }
          *v23 = v22;
        }
        v24 = 0;
        ++v23;
LABEL_31:
        v25 = (unsigned __int8)*++v21;
        v22 = v25;
      }
      while ( v25 );
    }
    *v23 = 0;
    __dst[v15] = 0;
    a4 = v32;
LABEL_35:
    xorshift128plus(v14);
    if ( *(_WORD *)(a1 + 56) == 80 )
      snprintf(__str, 0x80u, "%s");
    else
      snprintf(__str, 0x80u, "%s:%d");
    if ( v20 )
    {
      snprintf(v12, 0x800u, "POST /%s HTTP/1.1\r\nHost: %s\r\n%s\r\n\r\n");
    }
    else
    {
      v35 = 0;
      memset(v34, 0, sizeof(v34));
      boundary(v34);
      snprintf(
        v12,
        0x800u,
        "POST /%s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "User-Agent: %s\r\n"
        "Accept: text/html,application/xhtml+xml,application/xml;q=0.9,*/*;q=0.8\r\n"
        "Accept-Language: en-US,en;q=0.8\r\n"
        "Accept-Encoding: gzip, deflate\r\n"
        "Content-Type: multipart/form-data; boundary=%s\r\n"
        "DNT: 1\r\n"
        "Connection: keep-alive\r\n"
        "\r\n");
    }
    v26 = strlen(v12);
    v27 = a3 - v33;
    memmove(&v12[v26], &v9[v33], v27);
    a3 = (unsigned int)(v27 + v26);
    *(_DWORD *)v5 = 1;
    if ( (int)a3 > *(_DWORD *)a4 )
    {
      v28 = *a2;
      v29 = 2 * (int)a3;
      *a4 = v29;
      v9 = (char *)realloc(v28, v29);
      *a2 = v9;
    }
    memmove(v9, v12, (int)a3);
    free(v12);
    if ( v20 )
      free(v20);
    v30 = *(void **)(v5 + 8);
    if ( v30 )
    {
      free(v30);
      *(_QWORD *)(v5 + 8) = 0;
    }
  }
  return a3;
}
