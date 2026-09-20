// _nghttp3_nva_copy @ 0x1004646d0
__int64 __fastcall nghttp3_nva_copy(__int64 *a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v5; // x19
  __int64 v7; // x8
  _BYTE *v8; // x9
  __int64 v9; // x10
  __int64 v10; // x0
  char *v11; // x20
  __int64 v12; // x22
  _QWORD *i; // x21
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
    v10 = nghttp3_mem_malloc(a4, v7 + 40 * a3);
    *a1 = v10;
    if ( v10 )
    {
      v11 = (char *)(v10 + 40 * v5);
      v12 = v10 + 16;
      for ( i = (_QWORD *)(a2 + 16); ; i += 5 )
      {
        v14 = *((_BYTE *)i + 16);
        *(_BYTE *)(v12 + 16) = v14;
        if ( (v14 & 2) != 0 )
        {
          *(_QWORD *)(v12 - 16) = *(i - 2);
          *(_QWORD *)v12 = *i;
          if ( (v14 & 4) == 0 )
            goto LABEL_17;
        }
        else
        {
          if ( *i )
          {
            memcpy(v11, (const void *)*(i - 2), *i);
            nghttp3_downcase(v11, *i);
            v15 = *i;
          }
          else
          {
            v15 = 0;
          }
          *(_QWORD *)(v12 - 16) = v11;
          *(_QWORD *)v12 = v15;
          v11[v15] = 0;
          v11 += *i + 1;
          if ( (i[2] & 4) == 0 )
          {
LABEL_17:
            v16 = i[1];
            if ( v16 )
            {
              memcpy(v11, (const void *)*(i - 1), v16);
              v17 = i[1];
            }
            else
            {
              v17 = 0;
            }
            *(_QWORD *)(v12 - 8) = v11;
            *(_QWORD *)(v12 + 8) = v17;
            v11[v17] = 0;
            v11 += i[1] + 1;
            goto LABEL_21;
          }
        }
        *(_QWORD *)(v12 - 8) = *(i - 1);
        *(_QWORD *)(v12 + 8) = i[1];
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
