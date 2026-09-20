// _ngtcp2_vec_merge @ 0x100499968
unsigned __int64 __fastcall ngtcp2_vec_merge(
        __int64 a1,
        __int64 *a2,
        _QWORD *__dst,
        unsigned __int64 *a4,
        unsigned __int64 a5,
        __int64 a6)
{
  unsigned __int64 v6; // x19
  unsigned __int64 v8; // x21
  unsigned __int64 v9; // x22
  unsigned __int64 *v10; // x8
  __int64 v11; // x11
  __int64 v12; // x10
  _QWORD *v13; // x9
  __int64 v14; // x13
  __int64 v15; // x15
  unsigned __int64 v16; // t1
  __int64 v17; // x8
  __int64 v18; // x9
  unsigned __int64 v19; // x9
  unsigned __int64 v20; // x10

  if ( !a6 )
    sub_10052C330(a1, a2, __dst);
  v6 = a5;
  if ( *a2 )
  {
    v8 = 0;
    v9 = a5;
    if ( a5 )
      goto LABEL_4;
    goto LABEL_24;
  }
  if ( !*a4 )
    return 0;
  if ( __dst[1] <= a5 )
  {
    *(_OWORD *)a1 = *(_OWORD *)__dst;
    ++*a2;
    v9 = a5 - __dst[1];
    v8 = 1;
    if ( v9 )
    {
LABEL_4:
      v10 = &__dst[2 * v8 + 1];
      while ( v8 < *a4 )
      {
        v11 = *a2;
        v12 = *(v10 - 1);
        v13 = (_QWORD *)(a1 + 16 * *a2);
        v14 = *(v13 - 1);
        v15 = *(v13 - 2) + v14;
        if ( v9 < *v10 )
        {
          if ( v15 == v12 )
          {
            *(v13 - 1) = v14 + v9;
          }
          else
          {
            if ( v11 == a6 )
              break;
            *v13 = v12;
            v13[1] = v9;
            ++*a2;
            v12 = *(v10 - 1);
          }
          v19 = v12 + v9;
          v20 = *v10 - v9;
          *(v10 - 1) = v19;
          *v10 = v20;
          v9 = 0;
          break;
        }
        if ( v15 == v12 )
        {
          *(v13 - 1) = v14 + *v10;
        }
        else
        {
          if ( v11 == a6 )
            break;
          *a2 = v11 + 1;
          *(_OWORD *)v13 = *(_OWORD *)(v10 - 1);
        }
        v16 = *v10;
        v10 += 2;
        ++v8;
        v9 -= v16;
        if ( !v9 )
          break;
      }
    }
LABEL_24:
    memmove(__dst, &__dst[2 * v8], 16 * (*a4 - v8));
    *a4 -= v8;
    v6 -= v9;
    return v6;
  }
  *(_QWORD *)(a1 + 8) = a5;
  v17 = *__dst;
  v18 = __dst[1];
  *(_QWORD *)a1 = *__dst;
  *__dst = v17 + a5;
  __dst[1] = v18 - a5;
  return v6;
}
