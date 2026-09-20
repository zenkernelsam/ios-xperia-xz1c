// _wa_sudoku_user_hash_from_key @ 0x1004b9378
__int64 __fastcall wa_sudoku_user_hash_from_key(
        const char *a1,
        _QWORD *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        const void *a11,
        __int64 a12)
{
  __int64 result; // x0
  __int64 v15; // x24
  const char *i; // x23
  int v17; // w8
  signed __int64 v18; // x0
  const char *v19; // x8
  const char *v20; // x25
  int v21; // w9
  int v22; // t1
  const void *v23; // x21
  void *v24; // x0
  CC_LONG len[2]; // [xsp+8h] [xbp-78h] BYREF
  void *data; // [xsp+10h] [xbp-70h] BYREF
  unsigned __int8 md[32]; // [xsp+18h] [xbp-68h] BYREF

  result = 0;
  *(_QWORD *)len = 0;
  data = 0;
  if ( a1 && a2 )
  {
    v15 = -(__int64)a1;
    for ( i = a1; ; ++i )
    {
      v17 = *(unsigned __int8 *)a1;
      if ( (unsigned int)(v17 - 9) >= 5 && v17 != 32 )
        break;
      ++a1;
      --v15;
    }
    v18 = strlen(a1);
    v19 = &a1[v18];
    if ( v18 >= 1 )
    {
      v20 = &a1[v18];
      while ( 1 )
      {
        v22 = *(unsigned __int8 *)--v20;
        v21 = v22;
        if ( (unsigned int)(v22 - 9) >= 5 && v21 != 32 )
          break;
        v19 = v20;
        if ( v20 <= a1 )
          goto LABEL_14;
      }
    }
    v20 = v19;
LABEL_14:
    if ( a1 == v20 )
    {
      *a2 = 0;
    }
    else
    {
      result = (__int64)malloc(v20 - i + 1);
      if ( !result )
        return result;
      v23 = (const void *)result;
      memcpy((void *)result, a1, v20 - i);
      v20[(_QWORD)v23 + v15] = 0;
      if ( (unsigned int)sub_1004B9514(v23, &data, len) )
      {
        CC_SHA256(data, len[0], md);
        v24 = data;
        if ( data )
        {
          if ( *(_QWORD *)len )
          {
            sodium_memzero((__int64)data, *(rsize_t *)len);
            v24 = data;
          }
        }
        free(v24);
      }
      else
      {
        CC_SHA256(v23, (_DWORD)v20 - (_DWORD)i, md);
      }
      sub_1004B933C(v23);
      *a2 = *(_QWORD *)md;
      sodium_memzero((__int64)md, 0x20u);
    }
    return 1;
  }
  return result;
}
