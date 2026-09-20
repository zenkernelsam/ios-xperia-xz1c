// _FSE_normalizeCount @ 0x1004d0488
__int64 __fastcall FSE_normalizeCount(
        __int16 *a1,
        unsigned int a2,
        unsigned int *a3,
        unsigned __int64 a4,
        unsigned int a5,
        int a6)
{
  __int64 result; // x0
  unsigned int v8; // w9
  unsigned int v9; // w10
  unsigned __int16 v10; // w15
  int v11; // w13
  unsigned int v12; // w6
  __int16 v13; // w12
  char v14; // w9
  int v15; // w10
  unsigned __int64 v16; // x14
  unsigned __int64 v17; // x11
  __int64 v18; // x7
  __int64 v19; // x5
  unsigned __int64 v20; // x7
  unsigned __int64 v21; // x6
  __int16 *v22; // x13
  __int16 v23; // w15
  int v24; // w15
  unsigned __int64 v25; // x16
  __int64 v26; // x13
  unsigned int *v27; // x1
  __int64 v28; // x5
  __int16 *v29; // x6
  __int64 v30; // x7
  unsigned int v31; // t1
  __int16 *v32; // x12
  __int64 v33; // x14
  unsigned int *v34; // x16
  unsigned __int64 v35; // x17
  __int64 v36; // x1
  __int64 v37; // x9
  unsigned int v38; // w12
  int v39; // w10
  unsigned int v40; // w13
  unsigned __int64 v41; // x12
  unsigned __int64 v42; // x10
  __int64 v43; // x11
  unsigned __int64 v44; // x13
  unsigned __int64 v45; // x12
  unsigned int v46; // w10
  __int64 v47; // x9
  int v48; // w10

  if ( a2 )
    result = a2;
  else
    result = 11;
  if ( (unsigned int)result < 5 )
    return -1;
  if ( (unsigned int)result > 0xC )
    return -44;
  v8 = 32 - __clz(a4);
  v9 = 33 - __clz(a5);
  if ( v8 >= v9 )
    v8 = v9;
  if ( (unsigned int)result < v8 )
    return -1;
  v10 = 0;
  v11 = 0;
  v12 = 0;
  if ( a6 )
    v13 = -1;
  else
    v13 = 1;
  v14 = 62 - result;
  v15 = 1 << result;
  v16 = a4 >> result;
  LODWORD(v17) = 1 << result;
  do
  {
    v18 = a3[v12];
    if ( v18 == a4 )
      return 0;
    v19 = v12;
    if ( (_DWORD)v18 )
    {
      if ( (unsigned int)v18 <= (unsigned int)v16 )
      {
        a1[v12] = v13;
        LODWORD(v17) = v17 - 1;
      }
      else
      {
        v20 = 0x4000000000000000uLL / (unsigned int)a4 * v18;
        v21 = v20 >> v14;
        if ( ((v20 >> v14) & 0xFFF8) == 0
          && v20 - ((unsigned __int64)(unsigned __int16)(v20 >> v14) << v14) > (unsigned __int64)dword_100673C88[(unsigned __int16)(v20 >> v14)] << (42 - (unsigned __int8)result) )
        {
          LOWORD(v21) = v21 + 1;
        }
        if ( (unsigned __int16)v21 > (unsigned int)v10 )
        {
          v11 = v19;
          v10 = v21;
        }
        a1[v19] = v21;
        LODWORD(v17) = v17 - (unsigned __int16)v21;
      }
    }
    else
    {
      a1[v12] = 0;
    }
    v12 = v19 + 1;
  }
  while ( (int)v19 + 1 <= a5 );
  v22 = &a1[v11];
  v23 = *v22;
  if ( -(int)v17 < *v22 >> 1 )
  {
LABEL_52:
    *v22 = v23 + v17;
    return result;
  }
  v24 = 0;
  v25 = (3 * a4) >> ((unsigned __int8)result + 1);
  v26 = a5 + 1;
  v27 = a3;
  v28 = v26;
  v29 = a1;
  do
  {
    v31 = *v27++;
    v30 = v31;
    if ( v31 )
    {
      if ( (unsigned int)v30 <= (unsigned int)v16 )
      {
        *v29 = v13;
      }
      else
      {
        if ( (unsigned int)v30 > (unsigned int)v25 )
        {
          *v29 = -2;
          goto LABEL_37;
        }
        *v29 = 1;
      }
      ++v24;
      a4 -= v30;
    }
    else
    {
      *v29 = 0;
    }
LABEL_37:
    ++v29;
    --v28;
  }
  while ( v28 );
  v17 = (unsigned int)(v15 - v24);
  if ( v15 != v24 )
  {
    if ( a4 / v17 > (unsigned int)v25 )
    {
      v32 = a1;
      v33 = a5 + 1;
      v34 = a3;
      v35 = 3 * a4 / (unsigned int)(2 * v17);
      do
      {
        if ( *v32 == -2 )
        {
          v36 = *v34;
          if ( (unsigned int)v36 <= (unsigned int)v35 )
          {
            *v32 = 1;
            ++v24;
            a4 -= v36;
          }
        }
        ++v34;
        ++v32;
        --v33;
      }
      while ( v33 );
      LODWORD(v17) = v15 - v24;
    }
    if ( v24 == (_DWORD)v26 )
    {
      v37 = 0;
      v38 = 0;
      v39 = 0;
      do
      {
        if ( a3[v37] > v38 )
        {
          v39 = v37;
          v38 = a3[v37];
        }
        ++v37;
      }
      while ( v26 != v37 );
      v22 = &a1[v39];
      v23 = *v22;
      goto LABEL_52;
    }
    if ( a4 )
    {
      v40 = 0;
      v41 = ~(-1LL << (61 - (unsigned __int8)result));
      v42 = (((unsigned __int64)(unsigned int)v17 << v14) + v41) / (unsigned int)a4;
      while ( 1 )
      {
        v43 = v40;
        if ( a1[v40] == -2 )
        {
          v44 = v41 + v42 * a3[v40];
          v45 = v41 >> v14;
          if ( v44 >> v14 == v45 )
            return -1;
          a1[v43] = (v44 >> v14) - v45;
          v41 = v44;
        }
        v40 = v43 + 1;
        if ( (int)v43 + 1 > a5 )
          return result;
      }
    }
    if ( (_DWORD)v17 )
    {
      v46 = 0;
      do
      {
        v47 = v46;
        v48 = a1[v46];
        if ( v48 >= 1 )
        {
          LODWORD(v17) = v17 - 1;
          a1[v47] = v48 + 1;
        }
        if ( (_DWORD)v47 == a5 )
          v46 = 0;
        else
          v46 = v47 + 1;
      }
      while ( (_DWORD)v17 );
    }
  }
  return result;
}
