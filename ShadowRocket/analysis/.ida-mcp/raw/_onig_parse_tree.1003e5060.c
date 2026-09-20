// _onig_parse_tree @ 0x1003e5060
__int64 __fastcall onig_parse_tree(__int64 *a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  __int64 v10; // x0
  int v11; // w9
  __int64 v12; // x9
  __int64 result; // x0
  int v14; // w8
  __int64 v15; // x23
  char *v16; // x0
  void *v17; // x22
  _QWORD *v18; // x9
  __int64 v19; // x20
  int v20; // w8
  __int64 v21; // x0
  __int64 v22; // x21
  __int64 v23; // x22
  __int64 v24; // x23
  __int64 v25; // x10
  __int64 v26; // x25
  int v27; // w9
  __int64 v28; // x26
  __int64 *v29; // x27
  __int64 v30; // x28
  __int64 v31; // [xsp+0h] [xbp-90h] BYREF
  _BYTE v32[4]; // [xsp+8h] [xbp-88h] BYREF
  int v33; // [xsp+Ch] [xbp-84h]

  *(_DWORD *)(a4 + 80) = 0;
  *(_QWORD *)(a4 + 88) = 0;
  *(_QWORD *)(a4 + 40) = 0;
  *(_QWORD *)(a4 + 48) = 0;
  *(_QWORD *)(a4 + 32) = 0;
  *(_DWORD *)(a4 + 56) = 0;
  v10 = *(_QWORD *)(a4 + 128);
  if ( v10 )
    onig_st_foreach(v10, sub_1003E5300, 0);
  *(_QWORD *)(a5 + 24) = 0;
  *(_DWORD *)(a5 + 32) = 0;
  *(_OWORD *)(a5 + 96) = 0u;
  *(_QWORD *)(a5 + 56) = 0;
  *(_QWORD *)(a5 + 64) = 0;
  *(_OWORD *)(a5 + 80) = 0u;
  *(_OWORD *)(a5 + 112) = 0u;
  *(_OWORD *)(a5 + 128) = 0u;
  *(_OWORD *)(a5 + 144) = 0u;
  *(_OWORD *)(a5 + 160) = 0u;
  *(_OWORD *)(a5 + 176) = 0u;
  *(_OWORD *)(a5 + 192) = 0u;
  *(_OWORD *)(a5 + 208) = 0u;
  *(_QWORD *)(a5 + 264) = 0;
  *(_QWORD *)(a5 + 224) = 0;
  *(_QWORD *)(a5 + 232) = 0;
  *(_QWORD *)(a5 + 248) = 0;
  *(_QWORD *)(a5 + 256) = 0;
  *(_QWORD *)(a5 + 240) = 0;
  v11 = *(_DWORD *)(a4 + 120);
  *(_DWORD *)a5 = *(_DWORD *)(a4 + 104);
  *(_DWORD *)(a5 + 4) = v11;
  v12 = *(_QWORD *)(a4 + 112);
  *(_QWORD *)(a5 + 8) = *(_QWORD *)(a4 + 96);
  *(_QWORD *)(a5 + 16) = v12;
  *(_QWORD *)(a5 + 40) = a2;
  *(_QWORD *)(a5 + 48) = a3;
  *(_QWORD *)(a5 + 72) = a4;
  *a1 = 0;
  if ( !(*(unsigned int (__fastcall **)(__int64, __int64))(*(_QWORD *)(a5 + 8) + 136LL))(a2, a3) )
    return 4294966896LL;
  v31 = a2;
  v33 = 0;
  result = sub_1003E543C(v32, &v31, a3, a5);
  if ( (result & 0x80000000) == 0 )
  {
    result = sub_1003E6744(a1, v32, 0, &v31, a3, a5, 0);
    if ( (result & 0x80000000) == 0 )
    {
      if ( (*(_BYTE *)(a5 + 268) & 1) != 0 )
      {
        v15 = *a1;
        v16 = (char *)calloc(1u, 0x48u);
        if ( !v16 )
          return 4294967291LL;
        v17 = v16;
        *(_DWORD *)v16 = 5;
        *(_QWORD *)(v16 + 36) = 0x1FFFFFFFFLL;
        *((_QWORD *)v16 + 2) = v15;
        v14 = *(_DWORD *)(a5 + 84);
        if ( v14 < 0 )
        {
          sub_1003E4348(v16);
          free(v17);
          return 4294967285LL;
        }
        v18 = *(_QWORD **)(a5 + 224);
        if ( !v18 )
          v18 = (_QWORD *)(a5 + 96);
        *v18 = v16;
        *a1 = (__int64)v16;
      }
      else
      {
        v14 = *(_DWORD *)(a5 + 84);
      }
      *(_DWORD *)(a4 + 48) = v14;
      v19 = *(_QWORD *)(a4 + 448);
      if ( !v19 )
        return 0;
      v20 = *(_DWORD *)(v19 + 24);
      if ( v20 < 1 )
        return 0;
      v21 = *(_QWORD *)(v19 + 16);
      if ( v21 && (onig_st_foreach(v21, sub_1003EEFB4, *(_QWORD *)(a4 + 448)), v20 = *(_DWORD *)(v19 + 24), v20 < 1) )
      {
        return 0;
      }
      else
      {
        v22 = 0;
        v23 = 80;
        v24 = 64;
        do
        {
          v25 = *(_QWORD *)(v19 + 32);
          v26 = v25 + 144 * v22;
          if ( *(_DWORD *)(v26 + 4) == 1 )
          {
            v27 = *(_DWORD *)(v26 + 56);
            if ( v27 >= 1 )
            {
              v28 = 0;
              v29 = (__int64 *)(v25 + v23);
              v30 = v25 + v24;
              do
              {
                if ( *(_DWORD *)(v30 + 4 * v28) == 16 )
                {
                  result = onig_get_callout_num_by_tag(a4, *v29, v29[1]);
                  if ( (result & 0x80000000) != 0 )
                    return result;
                  *(_DWORD *)v29 = result;
                  v27 = *(_DWORD *)(v26 + 56);
                }
                ++v28;
                v29 += 2;
              }
              while ( v28 < v27 );
              v20 = *(_DWORD *)(v19 + 24);
            }
          }
          result = 0;
          ++v22;
          v23 += 144;
          v24 += 144;
        }
        while ( v22 < v20 );
      }
    }
  }
  return result;
}
