// _onigenc_unicode_mbc_case_fold @ 0x1003ef528
__int64 __fastcall onigenc_unicode_mbc_case_fold(__int64 a1, char a2, _QWORD *a3, __int64 a4, __int64 a5)
{
  __int64 v9; // x21
  __int64 v10; // x23
  int v11; // w24
  __int64 v12; // x0
  __int64 v13; // x23
  int v14; // w8
  __int64 v15; // x0
  __int64 v16; // x22
  __int64 v17; // x8
  char *v18; // x8
  __int64 v19; // x21
  char *v20; // x24
  int v21; // w0

  v9 = *a3;
  v10 = (*(__int64 (__fastcall **)(_QWORD, __int64))(a1 + 32))(*a3, a4);
  v11 = (*(__int64 (__fastcall **)(__int64))a1)(v9);
  *a3 += v11;
  if ( (a2 & 1) != 0 && (unsigned int)v10 > 0x7F )
    goto LABEL_9;
  v12 = onigenc_unicode_unfold_key(v10);
  if ( !v12 )
    goto LABEL_9;
  v13 = v12;
  v14 = *(unsigned __int16 *)(v12 + 6);
  if ( v14 == 3 )
  {
    v18 = (char *)&OnigUnicodeFolds3;
LABEL_15:
    v19 = 0;
    LODWORD(v16) = 0;
    v20 = &v18[4 * *(__int16 *)(v12 + 4)];
    do
    {
      v21 = (*(__int64 (__fastcall **)(_QWORD, __int64))(a1 + 48))(*(unsigned int *)&v20[4 * v19], a5);
      a5 += v21;
      v16 = (unsigned int)(v21 + v16);
      ++v19;
    }
    while ( v19 < *(__int16 *)(v13 + 6) );
    return v16;
  }
  if ( v14 == 2 )
  {
    v18 = (char *)&OnigUnicodeFolds2;
    goto LABEL_15;
  }
  if ( v14 != 1 )
    return 4294966896LL;
  v15 = OnigUnicodeFolds1[*(__int16 *)(v12 + 4)];
  if ( (a2 & 1) != 0 && (unsigned int)v15 > 0x7F )
  {
LABEL_9:
    v16 = (unsigned int)v11;
    if ( v11 > 0 )
    {
      v17 = 0;
      do
      {
        *(_BYTE *)(a5 + v17) = *(_BYTE *)(v9 + v17);
        ++v17;
      }
      while ( v11 != (_DWORD)v17 );
    }
    return v16;
  }
  return (*(__int64 (__fastcall **)(__int64, __int64))(a1 + 48))(v15, a5);
}
