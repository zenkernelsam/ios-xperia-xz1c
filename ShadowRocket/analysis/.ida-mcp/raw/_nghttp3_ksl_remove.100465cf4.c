// _nghttp3_ksl_remove @ 0x100465cf4
__int64 __fastcall nghttp3_ksl_remove(__int64 a1, __int64 *a2, __int64 a3)
{
  __int64 v3; // x23
  __int64 v6; // x0
  unsigned __int64 v7; // x8
  __int64 v8; // x22
  __int64 v9; // x28
  __int64 v10; // x24
  unsigned int v11; // w9
  __int64 v12; // x19
  unsigned __int64 v13; // x9
  unsigned int v14; // w8
  __int64 v15; // x21
  unsigned __int64 v16; // x25
  __int64 v17; // x19
  unsigned int v18; // w9
  __int64 v19; // x0
  __int64 v20; // x1
  __int64 v21; // x2
  unsigned int *v22; // x21
  unsigned int v23; // w8
  __int64 v24; // x27
  unsigned int v25; // w8
  __int64 *v26; // x9
  unsigned int *v27; // x8
  __int64 result; // x0
  __int64 v29; // [xsp+8h] [xbp-68h]

  v3 = *(_QWORD *)(a1 + 64);
  if ( !v3 )
    return 4294967195LL;
  if ( !*(_BYTE *)(v3 + 286)
    && *(_DWORD *)(v3 + 280) == 2
    && *(_DWORD *)(*(_QWORD *)(v3 + 16) + 280LL) == 16
    && *(_DWORD *)(*(_QWORD *)(v3 + 24) + 280LL) == 16 )
  {
    v3 = sub_100466174(a1, v3, 0);
  }
  v6 = (*(__int64 (__fastcall **)(__int64, __int64, __int64))(a1 + 96))(a1, v3, a3);
  v7 = *(unsigned int *)(v3 + 280);
  if ( v6 == v7 )
  {
LABEL_36:
    v26 = a2;
    if ( a2 )
    {
      if ( *(_QWORD *)(a1 + 64) )
      {
        v27 = *(unsigned int **)(a1 + 80);
        v8 = v27[70];
      }
      else
      {
        v8 = 0;
        v27 = (unsigned int *)&unk_100804660;
      }
      *a2 = (__int64)v27;
      result = 4294967195LL;
      goto LABEL_42;
    }
    return 4294967195LL;
  }
  v8 = v6;
  v29 = a3;
  while ( !*(_BYTE *)(v3 + 286) )
  {
    v9 = v3 + 16;
    v10 = *(_QWORD *)(v3 + 16 + 8 * v8);
    v11 = *(_DWORD *)(v10 + 280);
    if ( v11 <= 0x10 )
    {
      if ( v11 != 16 )
        sub_100526750();
      if ( v8 + 1 >= v7 )
      {
        if ( !v8 )
          sub_100526778();
        v16 = v8 - 1;
        v17 = *(_QWORD *)(v9 + 8 * (v8 - 1));
        v18 = *(_DWORD *)(v17 + 280);
        if ( v18 < 0x11 )
        {
          v19 = a1;
          v20 = v3;
          v21 = v8 - 1;
LABEL_32:
          v10 = sub_100466174(v19, v20, v21);
          goto LABEL_33;
        }
      }
      else
      {
        v12 = *(_QWORD *)(v9 + 8 * (v8 + 1));
        v13 = *(unsigned int *)(v12 + 280);
        if ( (unsigned int)v13 >= 0x11 )
        {
          if ( v8 == -1 )
            sub_1005268B8();
          v14 = (unsigned int)(v13 + 17) >> 1;
          v15 = v14 - 16;
          if ( v14 == 16 )
            sub_100526890();
          if ( (unsigned __int64)(v15 - 17) <= 0xF )
            sub_100526868();
          if ( v15 + 16 > v13 )
            sub_100526840();
          memcpy((void *)(v10 + 144), (const void *)(v12 + 16), 8 * v15);
          memcpy(
            (void *)(*(_QWORD *)(v10 + 272) + *(_QWORD *)(a1 + 120) * *(unsigned int *)(v10 + 280)),
            *(const void **)(v12 + 272),
            *(_QWORD *)(a1 + 120) * v15);
          *(_DWORD *)(v10 + 280) += v15;
          *(_DWORD *)(v12 + 280) -= v15;
          memcpy(
            (void *)(*(_QWORD *)(v3 + 272) + *(_QWORD *)(a1 + 120) * v8),
            (const void *)(*(_QWORD *)(v10 + 272)
                         + *(unsigned __int16 *)(v10 + 284)
                         * (unsigned __int64)(unsigned int)(*(_DWORD *)(v10 + 280) - 1)),
            *(_QWORD *)(a1 + 112));
          memmove((void *)(v12 + 16), (const void *)(v12 + 16 + 8 * v15), 8LL * *(unsigned int *)(v12 + 280));
          memmove(
            *(void **)(v12 + 272),
            (const void *)(*(_QWORD *)(v12 + 272) + *(_QWORD *)(a1 + 120) * v15),
            *(_QWORD *)(a1 + 120) * *(unsigned int *)(v12 + 280));
LABEL_30:
          v10 = *(_QWORD *)(v9 + 8 * v8);
          goto LABEL_33;
        }
        if ( !v8 || (v16 = v8 - 1, v17 = *(_QWORD *)(v9 + 8 * (v8 - 1)), v18 = *(_DWORD *)(v17 + 280), v18 <= 0x10) )
        {
          v19 = a1;
          v20 = v3;
          v21 = v8;
          goto LABEL_32;
        }
      }
      v22 = (unsigned int *)(v17 + 280);
      if ( v16 >= (unsigned int)(v7 - 1) )
        sub_1005267A0();
      v23 = (v18 + 17) >> 1;
      v24 = v23 - 16;
      if ( v23 == 16 )
        sub_100526818();
      if ( v24 + 16 > (unsigned __int64)v18 )
        sub_1005267F0();
      if ( (unsigned __int64)(v24 - 17) <= 0xF )
        sub_1005267C8();
      memmove((void *)(v10 + 16 + 8 * v24), (const void *)(v10 + 16), 0x80u);
      memmove(
        (void *)(*(_QWORD *)(v10 + 272) + *(_QWORD *)(a1 + 120) * v24),
        *(const void **)(v10 + 272),
        *(_QWORD *)(a1 + 120) * *(unsigned int *)(v10 + 280));
      *(_DWORD *)(v10 + 280) += v24;
      v25 = *v22 - v24;
      *v22 = v25;
      a3 = v29;
      memcpy((void *)(v10 + 16), (const void *)(v17 + 8LL * v25 + 16), 8 * v24);
      memcpy(
        *(void **)(v10 + 272),
        (const void *)(*(_QWORD *)(v17 + 272) + *(_QWORD *)(a1 + 120) * *v22),
        *(_QWORD *)(a1 + 120) * v24);
      memcpy(
        (void *)(*(_QWORD *)(v3 + 272) + *(_QWORD *)(a1 + 120) * v16),
        (const void *)(*(_QWORD *)(v17 + 272) + *(unsigned __int16 *)(v17 + 284) * (unsigned __int64)(*v22 - 1)),
        *(_QWORD *)(a1 + 112));
      goto LABEL_30;
    }
LABEL_33:
    v8 = (*(__int64 (__fastcall **)(__int64, __int64, __int64))(a1 + 96))(a1, v10, a3);
    v7 = *(unsigned int *)(v10 + 280);
    v3 = v10;
    if ( v8 == v7 )
      goto LABEL_36;
  }
  if ( (*(unsigned int (__fastcall **)(__int64, __int64))(a1 + 88))(
         a3,
         *(_QWORD *)(v3 + 272) + v8 * *(unsigned __int16 *)(v3 + 284)) )
  {
    goto LABEL_36;
  }
  sub_1004660FC(a1, v3, v8);
  --*(_QWORD *)(a1 + 104);
  v26 = a2;
  if ( !a2 )
    return 0;
  if ( v8 == *(_DWORD *)(v3 + 280) && *(_QWORD *)v3 )
  {
    v8 = 0;
    result = 0;
    *a2 = *(_QWORD *)v3;
  }
  else
  {
    result = 0;
    *a2 = v3;
  }
LABEL_42:
  v26[1] = v8;
  return result;
}
