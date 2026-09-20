// _ngtcp2_vec_split @ 0x1004997e4
__int64 __fastcall ngtcp2_vec_split(
        __int64 *__src,
        __int64 *a2,
        __int64 a3,
        __int64 *a4,
        unsigned __int64 a5,
        unsigned __int64 a6)
{
  __int64 v6; // x25
  __int64 v10; // x24
  unsigned __int64 *i; // x26
  unsigned __int64 v12; // x8
  __int64 v14; // x11
  __int64 v15; // x8
  __int64 v16; // x9
  __int64 v17; // x10
  __int64 v18; // x28
  __int64 v19; // x27
  __int64 v20; // x10
  __int64 v21; // x8
  unsigned __int64 v22; // x8
  unsigned __int64 v23; // x10
  __int64 v24; // x8
  __int64 v25; // x9
  __int64 *v26; // x10
  __int64 v27; // t1

  v6 = *a4;
  if ( !*a4 )
    return 0;
  v10 = 0;
  for ( i = (unsigned __int64 *)(a3 + 8); ; i += 2 )
  {
    v12 = a5 - *i;
    if ( a5 < *i )
      break;
    ++v10;
    a5 = v12;
    if ( v6 == v10 )
      return 0;
  }
  v14 = *a2;
  if ( *a2 )
  {
    v15 = a3 + 16 * v6;
    v16 = *(_QWORD *)(v15 - 16);
    v17 = *(_QWORD *)(v15 - 8);
    if ( v16 + v17 == *__src )
    {
      if ( ~v10 + v6 + v14 <= a6 )
      {
        v20 = __src[1] + v17;
        *__src = v16;
        __src[1] = v20;
        v18 = *(_QWORD *)(v15 - 8);
        v19 = ~v10 + v6--;
        goto LABEL_13;
      }
      return -1;
    }
  }
  if ( v6 + v14 - v10 > a6 )
    return -1;
  v18 = 0;
  v19 = v6 - v10;
LABEL_13:
  if ( a5 )
    v21 = v10 + 1;
  else
    v21 = v10;
  *a4 = v21;
  v22 = a5;
  if ( v6 != v10 )
  {
    memmove(&__src[2 * v19], __src, 16 * *a2);
    *a2 += v19;
    memcpy(__src, i - 1, 16 * v19);
    v22 = 0;
  }
  v23 = __src[1] - a5;
  *__src += a5;
  __src[1] = v23;
  *i = a5;
  v24 = v18 - v22;
  if ( v6 == v10 )
  {
    v25 = 0;
  }
  else
  {
    v25 = 0;
    v26 = __src + 1;
    do
    {
      v27 = *v26;
      v26 += 2;
      v25 += v27;
      --v19;
    }
    while ( v19 );
  }
  return v24 + v25;
}
