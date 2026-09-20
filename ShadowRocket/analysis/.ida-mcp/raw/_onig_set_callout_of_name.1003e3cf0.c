// _onig_set_callout_of_name @ 0x1003e3cf0
__int64 __fastcall onig_set_callout_of_name(
        __int64 a1,
        int a2,
        __int64 a3,
        __int64 a4,
        int a5,
        __int64 a6,
        __int64 a7,
        unsigned int a8,
        int *a9,
        int a10,
        __int64 a11)
{
  __int64 v11; // x29
  __int64 v12; // x30
  __int64 result; // x0
  int *v21; // x28
  __int64 v22; // x8
  unsigned int v23; // w13
  bool v24; // cc
  int v25; // w13
  __int64 v27; // x21
  __int64 v28; // x25
  int v29; // w8
  __int128 v30; // q0
  __int64 v31; // x27
  char *v32; // x0
  char *v33; // x8
  __int64 v34; // x8
  __int64 v35; // x9
  _DWORD *v36; // x10
  __int64 v37; // x11
  int v38; // t1
  __int64 v39; // x22
  __int64 v40; // x23
  __int64 v41; // x24
  __int64 v42; // x25
  char **v43; // x20
  char *v44; // x0
  _QWORD v45[13]; // [xsp+8h] [xbp-68h] BYREF

  if ( a2 )
    return 4294967266LL;
  v45[11] = v11;
  v45[12] = v12;
  result = 4294967064LL;
  if ( a8 <= 4 && a8 >= a10 && (a5 & 3) != 0 && a6 | a7 )
  {
    v21 = a9;
    if ( a8 )
    {
      v22 = 0;
      do
      {
        v23 = a9[v22];
        if ( !v23 )
          return 4294967064LL;
        if ( v22 >= (int)(a8 - a10) )
        {
          v24 = v23 > 0x10;
          v25 = (1 << v23) & 0x10016;
          if ( v24 || v25 == 0 )
            return 4294967064LL;
        }
        else if ( v23 - 1 >= 5 && v23 - 16 > 1 )
        {
          return 4294967064LL;
        }
      }
      while ( a8 != ++v22 );
    }
    if ( !(unsigned int)sub_1003E3FC4(a1, a3, a4) )
      return 4294967068LL;
    v27 = sub_1003E4068(v45, a1, a3, a4);
    if ( (v27 & 0x80000000) != 0 )
      return v27;
    v28 = qword_100803140;
    if ( !qword_100803140 )
    {
      result = sub_1003E41A0();
      if ( (_DWORD)result )
        return result;
      v28 = qword_100803140;
    }
    v29 = *(_DWORD *)v28;
    if ( (int)v27 >= *(_DWORD *)v28 )
    {
      v30 = 0u;
      do
      {
        v31 = *(int *)(v28 + 4);
        if ( v29 >= (int)v31 )
        {
          v32 = (char *)realloc(*(void **)(v28 + 8), 240 * v31);
          if ( !v32 )
            return 4294967291LL;
          *(_DWORD *)(v28 + 4) = 2 * v31;
          *(_QWORD *)(v28 + 8) = v32;
          v29 = *(_DWORD *)v28;
          v30 = 0u;
        }
        else
        {
          v32 = *(char **)(v28 + 8);
        }
        v33 = &v32[120 * v29];
        *((_QWORD *)v33 + 14) = 0;
        *((_OWORD *)v33 + 5) = v30;
        *((_OWORD *)v33 + 6) = v30;
        *((_OWORD *)v33 + 3) = v30;
        *((_OWORD *)v33 + 4) = v30;
        *((_OWORD *)v33 + 1) = v30;
        *((_OWORD *)v33 + 2) = v30;
        *(_OWORD *)v33 = v30;
        ++*(_DWORD *)v28;
        v28 = qword_100803140;
        v29 = *(_DWORD *)qword_100803140;
      }
      while ( (int)v27 >= *(_DWORD *)qword_100803140 );
    }
    v34 = *(_QWORD *)(v28 + 8);
    v35 = v34 + 120LL * (unsigned int)v27;
    *(_DWORD *)v35 = 0;
    *(_DWORD *)(v35 + 4) = a5;
    *(_QWORD *)(v35 + 8) = a6;
    *(_QWORD *)(v35 + 16) = a7;
    *(_DWORD *)(v35 + 24) = a8;
    *(_DWORD *)(v35 + 28) = a10;
    *(_QWORD *)(v35 + 112) = *(_QWORD *)v45[0];
    if ( a8 )
    {
      v36 = (_DWORD *)(v35 + 32);
      v37 = a8;
      do
      {
        v38 = *v21++;
        *v36++ = v38;
        --v37;
      }
      while ( v37 );
    }
    if ( a10 < 1 )
      return v27;
    v39 = a11;
    if ( a11 )
    {
      v40 = v35 + 32;
      v41 = (int)(a8 - a10);
      v42 = a8;
      v43 = (char **)(120LL * (unsigned int)v27 + 16LL * (int)a8 - 16LL * a10 + v34 + 48);
      do
      {
        if ( *(_DWORD *)(v40 + 4 * v41) == 4 )
        {
          v44 = onigenc_strdup(a1, *(const void **)v39, *(_QWORD *)(v39 + 8));
          if ( !v44 )
            return 4294967291LL;
          *v43 = v44;
          v43[1] = &v44[*(_QWORD *)(v39 + 8) - *(_QWORD *)v39];
        }
        else
        {
          *(_OWORD *)v43 = *(_OWORD *)v39;
        }
        ++v41;
        v39 += 16;
        v43 += 2;
      }
      while ( v41 < v42 );
      return v27;
    }
    return 4294967266LL;
  }
  return result;
}
