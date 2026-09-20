// _nghttp3_qpack_encoder_lookup_dtable @ 0x100468f40
__int64 __usercall nghttp3_qpack_encoder_lookup_dtable@<X0>(
        __int64 result@<X0>,
        __int64 a2@<X1>,
        int a3@<W2>,
        int a4@<W3>,
        int a5@<W4>,
        unsigned __int64 a6@<X5>,
        int a7@<W6>,
        __int64 a8@<X8>)
{
  __int64 v9; // x20
  __int64 v15; // x27
  __int64 v16; // x22
  __int64 v17; // x28
  size_t v18; // x2
  int v19; // w8

  *(_OWORD *)a8 = xmmword_10066AF40;
  *(_QWORD *)(a8 + 16) = -1;
  v9 = *(_QWORD *)(result + 8LL * (a4 & 0x3F) + 112);
  if ( v9 )
  {
    v15 = result;
    v16 = 0;
    v17 = 0;
    do
    {
      if ( *(_DWORD *)(v9 + 16) == a3 )
      {
        if ( a3 != -1
          || *(_DWORD *)(v9 + 48) == a4
          && (v18 = *(_QWORD *)(*(_QWORD *)v9 + 16LL), v18 == *(_QWORD *)(a2 + 16))
          && (!v18 || (result = memcmp(*(const void **)(*(_QWORD *)v9 + 8LL), *(const void **)a2, v18), !(_DWORD)result)) )
        {
          result = nghttp3_qpack_context_dtable_get(v15, *(_QWORD *)(v9 + 40));
          if ( *(_QWORD *)(v15 + 64) - *(_QWORD *)(result + 32) <= *(_QWORD *)(v15 + 80) )
          {
            if ( a7 || *(_QWORD *)(v9 + 40) + 1LL <= a6 )
            {
              if ( a5 == 2 && !v16 )
              {
                v19 = 0;
                goto LABEL_25;
              }
              if ( !v16 )
                v16 = v9;
              result = sub_10046BF6C(v9, a2);
              if ( (_DWORD)result )
              {
                v19 = 1;
                goto LABEL_25;
              }
            }
            else if ( !v17 )
            {
              result = sub_10046BF6C(v9, a2);
              if ( (_DWORD)result )
                v17 = v9;
              else
                v17 = 0;
            }
          }
        }
      }
      v9 = *(_QWORD *)(v9 + 24);
    }
    while ( v9 );
    if ( !v16 )
      goto LABEL_26;
    v19 = 0;
    v9 = v16;
LABEL_25:
    *(_QWORD *)a8 = *(_QWORD *)(v9 + 40);
    *(_DWORD *)(a8 + 8) = v19;
LABEL_26:
    if ( v17 )
      *(_QWORD *)(a8 + 16) = *(_QWORD *)(v17 + 40);
  }
  return result;
}
