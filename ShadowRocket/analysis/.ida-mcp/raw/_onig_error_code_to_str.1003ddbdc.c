// _onig_error_code_to_str @ 0x1003ddbdc
__int64 __fastcall onig_error_code_to_str(
        void *a1,
        int a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        _QWORD *a9)
{
  unsigned __int64 v11; // x21
  __int64 v12; // x27
  unsigned __int64 v13; // x22
  int v14; // w26
  unsigned int v15; // w0
  unsigned int v16; // w25
  int v18; // w23
  char *v19; // x26
  char *v20; // x26
  _BOOL4 v21; // w23
  __int64 v22; // x22
  const char *v23; // x22
  _BYTE *v24; // x21
  int v25; // w8
  __int64 v26; // x20
  char *v28; // x21
  _BYTE __src[30]; // [xsp+1Ah] [xbp-76h] BYREF

  if ( (unsigned int)(a2 + 220) >= 6 && a2 != -223 )
  {
    v28 = (char *)onig_error_code_to_format(a2);
    v26 = onigenc_str_bytelen_null((__int64)&OnigEncodingASCII, v28);
    memcpy(a1, v28, (int)v26);
    *((_BYTE *)a1 + (int)v26) = 0;
    return v26;
  }
  v11 = a9[1];
  if ( v11 )
  {
    v12 = *a9;
    v13 = a9[2];
    if ( *(int *)(*a9 + 20LL) < 2 )
    {
      v22 = v13 - v11;
      if ( (int)v22 >= 27 )
        v14 = 27;
      else
        v14 = v22;
      __memcpy_chk(__src, v11, v14, 30);
      v21 = v22 > 27;
    }
    else
    {
      v14 = 0;
      do
      {
        if ( v11 >= v13 )
          break;
        v15 = (*(__int64 (__fastcall **)(unsigned __int64, unsigned __int64))(v12 + 32))(v11, v13);
        v16 = v15;
        if ( v15 < 0x80 )
        {
          __src[v14++] = v15;
        }
        else
        {
          if ( v15 >= 0x10000 && v14 <= 17 )
          {
            v18 = v14 + 10;
            v20 = &__src[v14];
            snprintf(v20, 5u, "\\x%02x", HIBYTE(v15));
            snprintf(v20 + 4, 3u, "%02x", BYTE2(v16));
            snprintf(v20 + 6, 3u, "%02x", BYTE1(v16));
            snprintf(v20 + 8, 3u, "%02x", (unsigned __int8)v16);
          }
          else
          {
            if ( v14 > 21 )
              break;
            v18 = v14 + 6;
            v19 = &__src[v14];
            snprintf(v19, 5u, "\\x%02x", BYTE1(v15));
            snprintf(v19 + 4, 3u, "%02x", (unsigned __int8)v16);
          }
          v14 = v18;
        }
        v11 += (*(int (__fastcall **)(unsigned __int64))v12)(v11);
      }
      while ( v14 < 27 );
      v21 = v11 < v13;
    }
  }
  else
  {
    v21 = 0;
    v14 = 0;
  }
  v23 = onig_error_code_to_format(a2);
  v24 = a1;
  while ( 1 )
  {
    v25 = *(unsigned __int8 *)v23;
    if ( v25 != 37 )
      break;
    v25 = *((unsigned __int8 *)v23 + 1);
    if ( v25 == 110 )
    {
      memcpy(v24, __src, v14);
      v24 += v14;
      if ( v21 )
      {
        v24[2] = 46;
        *(_WORD *)v24 = 11822;
        v24 += 3;
      }
      v23 += 2;
    }
    else
    {
      ++v23;
LABEL_32:
      ++v23;
      *v24++ = v25;
    }
  }
  if ( *v23 )
    goto LABEL_32;
  *v24 = 0;
  return (unsigned int)((_DWORD)v24 - (_DWORD)a1);
}
