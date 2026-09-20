// _VLESS_STREAM_get_ciphertext @ 0x1004cde84
__int64 __fastcall VLESS_STREAM_get_ciphertext(_QWORD *a1, _QWORD *a2, __int64 *a3)
{
  size_t v6; // x25
  char *v7; // x22
  size_t v8; // x24
  __int64 v9; // x26
  char *v10; // x0
  char *v11; // x23
  size_t v12; // x27
  size_t v13; // x24
  __int64 v14; // d0
  __int64 v16; // x0
  __int64 v17; // x0
  __int64 v18; // [xsp+8h] [xbp-58h] BYREF

  if ( !a1 || !a2 || !a3 )
  {
    if ( !a1 )
      return 0xFFFFFFFFLL;
    v14 = 0xFFFFFFFFLL;
LABEL_20:
    a1[6] = v14;
    return 0xFFFFFFFFLL;
  }
  a1[6] = 0;
  v6 = a1[25];
  if ( v6 )
  {
    v7 = (char *)a1[23];
    if ( v7 )
    {
      v8 = a1[26];
      if ( v8 )
      {
        v9 = a1[24];
        if ( v9 + v6 <= v8 )
        {
LABEL_16:
          *a2 = a1[23] + v9;
          *a3 = v6;
          return 1;
        }
        v10 = (char *)malloc(a1[26]);
        if ( v10 )
        {
          v11 = v10;
          v12 = v8 - v9;
          if ( v8 - v9 >= v6 )
            v13 = v6;
          else
            v13 = v8 - v9;
          memcpy(v10, &v7[v9], v13);
          if ( v12 < v6 )
            memcpy(&v11[v13], v7, v6 - v13);
          free(v7);
          v6 = a1[25];
          a1[23] = v11;
          a1[24] = 0;
          if ( v6 )
          {
            v9 = 0;
            goto LABEL_16;
          }
          goto LABEL_24;
        }
      }
    }
    v14 = 4294967294LL;
    goto LABEL_20;
  }
  a1[24] = 0;
LABEL_24:
  if ( (unsigned int)sub_1004CDFE8(a1) )
  {
    v16 = sub_1004CE038(a1);
    v18 = 0;
    if ( v16 )
    {
      v17 = sub_1002A3C60(v16, &v18);
      if ( v17 >= 1 )
      {
        if ( v18 )
        {
          *a2 = v18;
          *a3 = v17;
          return 1;
        }
      }
    }
  }
  *a2 = 0;
  *a3 = 0;
  return 0;
}
