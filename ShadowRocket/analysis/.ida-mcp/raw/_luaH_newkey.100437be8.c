// _luaH_newkey @ 0x100437be8
__int64 *__fastcall luaH_newkey(__int64 a1, __int64 a2, __int64 *a3)
{
  __int64 *v3; // x21
  int v6; // w8
  __int64 v7; // x0
  __int64 v8; // x22
  __int64 v9; // x23
  unsigned __int64 v10; // x8
  __int64 v11; // x24
  __int64 v12; // x9
  __int64 v13; // x0
  _OWORD *v14; // x8
  __int64 v15; // x9
  __int128 v16; // q1
  __int64 v17; // x8
  int v18; // w22
  unsigned int v19; // w12
  unsigned int v20; // w10
  unsigned int v21; // w11
  unsigned int v22; // w13
  int v23; // w14
  unsigned int v24; // w12
  int v25; // w23
  int v26; // w24
  __int64 v27; // x25
  __int64 v28; // x8
  __int64 v29; // x0
  int v30; // w8
  int v31; // w0
  int v32; // w24
  int v33; // w8
  __int64 v34; // x10
  int v35; // w0
  unsigned int v36; // w9
  unsigned int v37; // w12
  unsigned int v38; // w2
  unsigned int v39; // w8
  unsigned int v40; // w10
  int v41; // w13
  int *v42; // x11
  int v43; // w14
  int v44; // t1
  bool v45; // cc
  unsigned int v46; // w12
  unsigned int v47; // w15
  int v48; // w8
  __int64 v49; // x0
  __int64 v50; // x1
  __int64 v52; // [xsp+0h] [xbp-F0h] BYREF
  int v53; // [xsp+8h] [xbp-E8h]
  _OWORD v54[8]; // [xsp+10h] [xbp-E0h] BYREF

  v3 = a3;
  v6 = *((_DWORD *)a3 + 2);
  if ( v6 == 3 )
  {
    if ( (unsigned int)luaV_tointeger(a3, v54, 0) )
    {
      v52 = *(_QWORD *)&v54[0];
      v53 = 19;
      v3 = &v52;
    }
  }
  else if ( !v6 )
  {
    v49 = luaG_runerror(a1, "table index is nil");
    return (__int64 *)sub_100437FF8(v49, v50);
  }
  v7 = sub_100437FF8(a2, v3);
  v8 = v7;
  if ( (_UNKNOWN *)v7 == &unk_1006648F0 || *(_DWORD *)(v7 + 8) )
  {
    v9 = 0;
    v10 = *(_QWORD *)(a2 + 24);
    v11 = *(_QWORD *)(a2 + 32);
    while ( 1 )
    {
      v12 = v11 + v9;
      if ( v11 + v9 <= v10 )
        break;
      *(_QWORD *)(a2 + 32) = v12 - 32;
      v9 -= 32;
      if ( !*(_DWORD *)(v12 - 8) )
      {
        v13 = sub_100437FF8(a2, v7 + 16);
        v14 = (_OWORD *)(v11 + v9);
        if ( v13 == v8 )
        {
          v34 = *(int *)(v8 + 28);
          if ( (_DWORD)v34 )
            *(_DWORD *)(v11 + v9 + 28) = (unsigned __int64)(v8 - v11 + 32 * v34 - v9) >> 5;
          *(_DWORD *)(v8 + 28) = (unsigned __int64)(v11 + v9 - v8) >> 5;
          v8 = v11 + v9;
        }
        else
        {
          do
          {
            v15 = v13;
            v13 += 32LL * *(int *)(v13 + 28);
          }
          while ( v13 != v8 );
          *(_DWORD *)(v15 + 28) = (unsigned __int64)(v11 - v15 + v9) >> 5;
          v16 = *(_OWORD *)(v8 + 16);
          *v14 = *(_OWORD *)v8;
          v14[1] = v16;
          if ( *(_DWORD *)(v8 + 28) )
          {
            *(_DWORD *)(v11 + v9 + 28) += (unsigned __int64)(v8 - v11 - v9) >> 5;
            *(_DWORD *)(v8 + 28) = 0;
          }
          *(_DWORD *)(v8 + 8) = 0;
        }
        goto LABEL_56;
      }
    }
    v17 = 0;
    v18 = 0;
    memset(v54, 0, sizeof(v54));
    v19 = 1;
    v20 = 1;
    v21 = *(_DWORD *)(a2 + 12);
    do
    {
      v22 = v20;
      if ( v20 > v21 )
      {
        v22 = v21;
        if ( v19 > v21 )
          break;
      }
      if ( v19 <= v22 )
      {
        v23 = 0;
        v24 = v19 - 1;
        do
        {
          if ( *(_DWORD *)(*(_QWORD *)(a2 + 16) + 16LL * v24 + 8) )
            ++v23;
          ++v24;
        }
        while ( v22 != v24 );
        v19 = v22 + 1;
      }
      else
      {
        v23 = 0;
      }
      *((_DWORD *)v54 + v17) += v23;
      v18 += v23;
      ++v17;
      v20 *= 2;
    }
    while ( v17 != 32 );
    v25 = 0;
    v26 = 0;
    v27 = 32LL * (unsigned int)~(-1 << *(_BYTE *)(a2 + 11));
    do
    {
      v28 = *(_QWORD *)(a2 + 24);
      if ( *(_DWORD *)(v28 + v27 + 8) )
      {
        if ( *(_DWORD *)(v28 + v27 + 24) == 19
          && (v29 = *(_QWORD *)(v28 + v27 + 16), (unsigned __int64)(v29 - 2147483649LL) >= 0xFFFFFFFF80000000LL) )
        {
          v31 = luaO_ceillog2(v29);
          ++*((_DWORD *)v54 + v31);
          v30 = 1;
        }
        else
        {
          v30 = 0;
        }
        v26 += v30;
        ++v25;
      }
      v27 -= 32;
    }
    while ( v27 != -32 );
    v32 = v26 + v18;
    if ( *((_DWORD *)v3 + 2) == 19 && (unsigned __int64)(*v3 - 2147483649LL) >= 0xFFFFFFFF80000000LL )
    {
      v35 = luaO_ceillog2(*v3);
      ++*((_DWORD *)v54 + v35);
      v33 = 1;
    }
    else
    {
      v33 = 0;
    }
    v36 = v32 + v33;
    if ( v32 + v33 )
    {
      v37 = 0;
      v38 = 0;
      v39 = 0;
      v40 = 0;
      v41 = 1;
      v42 = (int *)v54;
      do
      {
        v44 = *v42++;
        v43 = v44;
        v40 += v44;
        v45 = v40 > v37;
        if ( v40 <= v37 )
          v46 = v39;
        else
          v46 = v40;
        if ( v45 )
          v47 = v41;
        else
          v47 = v38;
        if ( v43 )
        {
          v39 = v46;
          v38 = v47;
        }
        v37 = v41 & 0x7FFFFFFF;
        v41 *= 2;
      }
      while ( v36 > v37 );
    }
    else
    {
      v39 = 0;
      v38 = 0;
    }
    luaH_resize(a1, a2, v38, v18 + v25 - v39 + 1);
    return luaH_set(a1, a2, (__int64)v3);
  }
  else
  {
LABEL_56:
    *(_QWORD *)(v8 + 16) = *v3;
    v48 = *((_DWORD *)v3 + 2);
    *(_DWORD *)(v8 + 24) = v48;
    if ( (v48 & 0x40) != 0 && (*(_BYTE *)(a2 + 9) & 4) != 0 && (*(_BYTE *)(*v3 + 9) & 3) != 0 )
      luaC_barrierback_(a1, a2);
  }
  return (__int64 *)v8;
}
