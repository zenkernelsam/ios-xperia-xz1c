// _nghttp3_ksl_insert @ 0x1004657b8
__int64 __fastcall nghttp3_ksl_insert(__int64 a1, __int64 *a2, const void *a3, __int64 a4)
{
  __int64 v8; // x23
  __int64 v9; // x0
  __int64 v10; // x0
  __int64 v11; // x0
  __int64 v12; // x24
  __int64 v13; // x25
  unsigned __int64 v14; // x0
  unsigned __int64 v15; // x24
  __int64 v16; // x25
  __int64 result; // x0
  __int64 v18; // x2
  __int64 *v19; // x24
  __int64 v20; // x8
  __int64 v21; // x8
  unsigned int *v22; // x9

  v8 = *(_QWORD *)(a1 + 64);
  if ( !v8 )
  {
    v9 = nghttp3_objalloc_ksl_blk_len_get((_QWORD *)a1, 32LL * *(_QWORD *)(a1 + 120) + 288);
    if ( !v9 )
      return 4294966395LL;
    v8 = v9;
    *(_QWORD *)(v9 + 272) = v9 + 288;
    *(_WORD *)(v9 + 284) = *(_QWORD *)(a1 + 120);
    *(_DWORD *)(v9 + 280) = 0;
    *(_QWORD *)v9 = 0;
    *(_QWORD *)(v9 + 8) = 0;
    *(_BYTE *)(v9 + 286) = 1;
    *(_QWORD *)(a1 + 72) = v9;
    *(_QWORD *)(a1 + 80) = v9;
    *(_QWORD *)(a1 + 64) = v9;
  }
  if ( *(_DWORD *)(v8 + 280) != 32 )
    goto LABEL_8;
  v10 = nghttp3_objalloc_ksl_blk_len_get((_QWORD *)a1, 32LL * *(_QWORD *)(a1 + 120) + 288);
  if ( !v10 )
    return 4294966395LL;
  v8 = v10;
  *(_QWORD *)(v10 + 272) = v10 + 288;
  *(_WORD *)(v10 + 284) = *(_QWORD *)(a1 + 120);
  v11 = sub_10046657C(a1, *(_QWORD *)(a1 + 64));
  if ( !v11 )
  {
    nghttp3_opl_push(a1 + 56, v8);
    return 4294966395LL;
  }
  v12 = v11;
  v13 = *(_QWORD *)(a1 + 64);
  *(_QWORD *)v8 = 0;
  *(_QWORD *)(v8 + 8) = 0;
  *(_DWORD *)(v8 + 280) = 2;
  *(_BYTE *)(v8 + 286) = 0;
  memcpy(
    *(void **)(v8 + 272),
    (const void *)(*(_QWORD *)(v13 + 272)
                 + *(unsigned __int16 *)(v13 + 284) * (unsigned __int64)(unsigned int)(*(_DWORD *)(v13 + 280) - 1)),
    *(_QWORD *)(a1 + 112));
  *(_QWORD *)(v8 + 16) = v13;
  memcpy(
    (void *)(*(_QWORD *)(v8 + 272) + *(_QWORD *)(a1 + 120)),
    (const void *)(*(_QWORD *)(v12 + 272)
                 + *(unsigned __int16 *)(v12 + 284) * (unsigned __int64)(unsigned int)(*(_DWORD *)(v12 + 280) - 1)),
    *(_QWORD *)(a1 + 112));
  *(_QWORD *)(v8 + 24) = v12;
  *(_QWORD *)(a1 + 64) = v8;
LABEL_8:
  while ( 1 )
  {
    v14 = (*(__int64 (__fastcall **)(__int64, __int64, const void *))(a1 + 96))(a1, v8, a3);
    v15 = v14;
    if ( *(_BYTE *)(v8 + 286) )
      break;
    if ( v14 == *(_DWORD *)(v8 + 280) )
    {
      do
      {
        v18 = (unsigned int)(*(_DWORD *)(v8 + 280) - 1);
        v19 = (__int64 *)(v8 + 16 + 8LL * (unsigned int)v18);
        if ( *(_DWORD *)(*v19 + 280) == 32 )
        {
          result = sub_100465B68(a1, v8);
          if ( (_DWORD)result )
            return result;
          v18 = (unsigned int)(*(_DWORD *)(v8 + 280) - 1);
          v19 = (__int64 *)(v8 + 16 + 8LL * (unsigned int)v18);
        }
        memcpy((void *)(*(_QWORD *)(v8 + 272) + *(_QWORD *)(a1 + 120) * v18), a3, *(_QWORD *)(a1 + 112));
        v8 = *v19;
      }
      while ( !*(_BYTE *)(*v19 + 286) );
      sub_100465AB0(a1, *v19, *(unsigned int *)(v8 + 280), a3, a4);
      ++*(_QWORD *)(a1 + 104);
      if ( a2 )
      {
        v20 = (unsigned int)(*(_DWORD *)(v8 + 280) - 1);
        *a2 = v8;
        a2[1] = v20;
        return 0;
      }
      return 0;
    }
    v16 = v8 + 16 + 8 * v14;
    if ( *(_DWORD *)(*(_QWORD *)v16 + 280LL) == 32 )
    {
      result = sub_100465B68(a1, v8);
      if ( (_DWORD)result )
        return result;
      if ( (*(unsigned int (__fastcall **)(unsigned __int64, const void *))(a1 + 88))(
             *(_QWORD *)(v8 + 272) + v15 * *(unsigned __int16 *)(v8 + 284),
             a3) )
      {
        v16 += 8;
      }
    }
    v8 = *(_QWORD *)v16;
  }
  if ( v14 >= *(unsigned int *)(v8 + 280)
    || (*(unsigned int (__fastcall **)(const void *, unsigned __int64))(a1 + 88))(
         a3,
         *(_QWORD *)(v8 + 272) + v14 * *(unsigned __int16 *)(v8 + 284)) )
  {
    sub_100465AB0(a1, v8, v15, a3, a4);
    ++*(_QWORD *)(a1 + 104);
    if ( a2 )
    {
      *a2 = v8;
      a2[1] = v15;
      return 0;
    }
    return 0;
  }
  if ( a2 )
  {
    v21 = *(_QWORD *)(a1 + 64);
    if ( v21 )
    {
      v22 = *(unsigned int **)(a1 + 80);
      v21 = v22[70];
    }
    else
    {
      v22 = (unsigned int *)&unk_100804660;
    }
    *a2 = (__int64)v22;
    a2[1] = v21;
  }
  return 4294967195LL;
}
