// _nghttp2_nv_array_copy @ 0x100454454
__int64 __fastcall nghttp2_nv_array_copy(__int64 *a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v5; // x19
  __int64 v7; // x8
  _BYTE *v8; // x9
  __int64 v9; // x10
  __int64 v10; // x0
  char *v11; // x20
  __int64 v12; // x22
  __int64 i; // x21
  char v14; // w8
  size_t v15; // x8
  size_t v16; // x2
  __int64 v17; // x8

  if ( a3 )
  {
    v5 = a3;
    v7 = 0;
    v8 = (_BYTE *)(a2 + 32);
    v9 = a3;
    do
    {
      if ( (*v8 & 2) == 0 )
        v7 += *((_QWORD *)v8 - 2) + 1LL;
      if ( (*v8 & 4) == 0 )
        v7 += *((_QWORD *)v8 - 1) + 1LL;
      v8 += 40;
      --v9;
    }
    while ( v9 );
    v10 = nghttp2_mem_malloc(a4, v7 + 40 * a3);
    *a1 = v10;
    if ( v10 )
    {
      v11 = (char *)(v10 + 40 * v5);
      v12 = v10 + 16;
      for ( i = a2 + 16; ; i += 40 )
      {
        v14 = *(_BYTE *)(i + 16);
        *(_BYTE *)(v12 + 16) = v14;
        if ( (v14 & 2) != 0 )
        {
          *(_QWORD *)(v12 - 16) = *(_QWORD *)(i - 16);
          *(_QWORD *)v12 = *(_QWORD *)i;
          if ( (v14 & 4) == 0 )
            goto LABEL_17;
        }
        else
        {
          if ( *(_QWORD *)i )
          {
            memcpy(v11, *(const void **)(i - 16), *(_QWORD *)i);
            v15 = *(_QWORD *)i;
          }
          else
          {
            v15 = 0;
          }
          *(_QWORD *)(v12 - 16) = v11;
          *(_QWORD *)v12 = v15;
          v11[v15] = 0;
          nghttp2_downcase(v11, *(_QWORD *)v12);
          v11 += *(_QWORD *)i + 1;
          if ( (*(_BYTE *)(i + 16) & 4) == 0 )
          {
LABEL_17:
            v16 = *(_QWORD *)(i + 8);
            if ( v16 )
            {
              memcpy(v11, *(const void **)(i - 8), v16);
              v17 = *(_QWORD *)(i + 8);
            }
            else
            {
              v17 = 0;
            }
            *(_QWORD *)(v12 - 8) = v11;
            *(_QWORD *)(v12 + 8) = v17;
            v11[v17] = 0;
            v11 += *(_QWORD *)(i + 8) + 1;
            goto LABEL_21;
          }
        }
        *(_QWORD *)(v12 - 8) = *(_QWORD *)(i - 8);
        *(_QWORD *)(v12 + 8) = *(_QWORD *)(i + 8);
LABEL_21:
        v12 += 40;
        if ( !--v5 )
          return 0;
      }
    }
    return 4294966395LL;
  }
  else
  {
    *a1 = 0;
    return 0;
  }
}
