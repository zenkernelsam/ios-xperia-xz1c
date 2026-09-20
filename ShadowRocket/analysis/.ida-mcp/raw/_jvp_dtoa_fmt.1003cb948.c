// _jvp_dtoa_fmt @ 0x1003cb948
_BYTE *__fastcall jvp_dtoa_fmt(__int64 a1, _BYTE *a2, double a3)
{
  unsigned __int8 *v5; // x0
  _BYTE *v6; // x8
  int v7; // w9
  unsigned __int8 *v8; // x9
  int v9; // t1
  int v10; // w9
  _BYTE *v11; // x8
  unsigned __int8 *v12; // x9
  int v13; // t1
  int v14; // w9
  int v15; // w9
  int v16; // w12
  int v17; // w10
  int v18; // w11
  int v19; // w12
  _BYTE *v20; // x9
  int v21; // w9
  unsigned __int8 *v22; // x10
  int v23; // w12
  _BYTE *v24; // x8
  int v25; // w10
  unsigned __int8 *v26; // x9
  int v27; // t1
  unsigned __int8 *v29; // x0
  int v30; // w8
  int v31; // t1
  __int64 v33; // [xsp+0h] [xbp-20h] BYREF
  int v34; // [xsp+8h] [xbp-18h] BYREF
  int v35; // [xsp+Ch] [xbp-14h] BYREF

  v5 = (unsigned __int8 *)jvp_dtoa(a1, 0, 0, &v35, &v34, &v33, a3);
  v6 = a2;
  if ( v34 )
  {
    *a2 = 45;
    v6 = a2 + 1;
  }
  v7 = v35;
  if ( v35 == 9999 )
  {
    v8 = v5;
    do
    {
      v9 = *v8++;
      *v6++ = v9;
    }
    while ( v9 );
    goto LABEL_42;
  }
  if ( v35 < -3 || v33 - (__int64)v5 + 15 < v35 )
  {
    *v6 = *v5;
    if ( v5[1] )
    {
      v6[1] = 46;
      v10 = v5[1];
      v6[2] = v10;
      v11 = v6 + 2;
      if ( v10 )
      {
        v12 = v5 + 2;
        do
        {
          v13 = *v12++;
          *++v11 = v13;
        }
        while ( v13 );
      }
    }
    else
    {
      v11 = v6 + 1;
    }
    *v11 = 101;
    v14 = v35--;
    if ( v14 <= 0 )
    {
      v11[1] = 45;
      v15 = -v35;
      v35 = -v35;
    }
    else
    {
      v11[1] = 43;
      v15 = v35;
    }
    v16 = 10;
    v17 = 2;
    do
    {
      v18 = v16;
      v16 *= 10;
      ++v17;
    }
    while ( v16 <= v15 );
    v19 = v15 / v18;
    v20 = v11 + 3;
    v11[2] = v19 + 48;
    if ( (unsigned int)(v17 - 1) >= 2 )
    {
      do
      {
        v35 = 10 * (v35 - v19 * v18);
        v19 = v35 / v18;
        *v20++ = v35 / v18 + 48;
        --v17;
      }
      while ( v17 >= 3 );
    }
    goto LABEL_41;
  }
  if ( v35 < 1 )
  {
    *(_WORD *)v6 = 11824;
    v24 = v6 + 2;
    if ( v7 < 0 )
    {
      do
      {
        *v24++ = 48;
        v25 = v35++;
      }
      while ( v25 < -1 );
    }
    v26 = v5;
    do
    {
      v27 = *v26++;
      *v24++ = v27;
    }
    while ( v27 );
    goto LABEL_42;
  }
  v21 = *v5;
  *v6 = v21;
  if ( !v21 )
  {
    v20 = v6;
    goto LABEL_39;
  }
  v22 = v5 + 1;
  while ( 1 )
  {
    v20 = v6 + 1;
    v23 = *v22;
    if ( !--v35 )
      break;
LABEL_29:
    *v20 = v23;
    ++v22;
    v6 = v20;
    if ( !v23 )
      goto LABEL_38;
  }
  if ( v23 )
  {
    v20 = v6 + 2;
    v6[1] = 46;
    v23 = *v22;
    goto LABEL_29;
  }
  *v20 = 0;
LABEL_38:
  if ( v35 >= 1 )
  {
    do
LABEL_39:
      *v20++ = 48;
    while ( v35-- > 1 );
  }
LABEL_41:
  *v20 = 0;
LABEL_42:
  v31 = *((_DWORD *)v5 - 1);
  v29 = v5 - 4;
  v30 = v31;
  *((_DWORD *)v29 + 2) = v31;
  *((_DWORD *)v29 + 3) = 1 << v31;
  if ( v31 < 8 )
  {
    *(_QWORD *)v29 = *(_QWORD *)(a1 + 8LL * v30);
    *(_QWORD *)(a1 + 8LL * v30) = v29;
  }
  else
  {
    jv_mem_free(v29);
  }
  return a2;
}
