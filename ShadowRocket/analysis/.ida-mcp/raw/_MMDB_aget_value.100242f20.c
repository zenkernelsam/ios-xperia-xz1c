// _MMDB_aget_value @ 0x100242f20
double __fastcall MMDB_aget_value(__int64 *a1, __int64 a2, const char **a3)
{
  __int64 v5; // x21
  __int64 v6; // x1
  double result; // d0
  const char *v8; // x22
  __int64 v9; // x25
  int v10; // w8
  unsigned int v11; // w23
  int v12; // w24
  __int64 v13; // x0
  __int64 v14; // x22
  __int128 v15; // q1
  __int64 v16; // x8
  __int64 v17; // x24
  size_t v18; // x23
  int v19; // w26
  __int64 v20; // x24
  int v21; // w0
  __int128 v22; // q1
  char *__endptr[2]; // [xsp+8h] [xbp-98h] BYREF
  __int128 v24; // [xsp+18h] [xbp-88h]
  __int64 v25; // [xsp+28h] [xbp-78h]
  void *__s2[2]; // [xsp+30h] [xbp-70h] BYREF
  __int128 v27; // [xsp+40h] [xbp-60h]
  __int64 v28; // [xsp+50h] [xbp-50h]

  v5 = *a1;
  v6 = *((unsigned int *)a1 + 2);
  *(_QWORD *)(a2 + 32) = 0;
  *(_OWORD *)a2 = 0u;
  *(_OWORD *)(a2 + 16) = 0u;
  if ( (unsigned int)sub_100243194(v5, v6, a2) )
    return result;
  if ( *(_BYTE *)a2 != 1 )
    return result;
  v8 = *a3;
  if ( !*a3 )
    return result;
  v9 = 1;
  while ( 1 )
  {
    v10 = *(_DWORD *)(a2 + 36);
    if ( v10 == 7 )
    {
      v17 = *(unsigned int *)(a2 + 28);
      v18 = strlen(v8);
      v19 = *(_DWORD *)(a2 + 32) + 1;
      while ( 1 )
      {
        if ( !--v19 )
        {
          *(_QWORD *)(a2 + 32) = 0;
          *(_OWORD *)a2 = 0u;
          *(_OWORD *)(a2 + 16) = 0u;
          goto LABEL_36;
        }
        if ( (unsigned int)sub_100243194(v5, v17, __s2) || HIDWORD(v28) != 2 )
          goto LABEL_36;
        v20 = HIDWORD(v27);
        if ( v18 == (unsigned int)v28 && !memcmp(v8, __s2[1], v18) )
          break;
        if ( !(unsigned int)sub_100243A20(v5, v20, __endptr) )
        {
          v21 = sub_100243DD4(v5, __endptr);
          v17 = HIDWORD(v24);
          if ( !v21 )
            continue;
        }
        goto LABEL_36;
      }
      if ( (unsigned int)sub_100243194(v5, v20, __endptr) )
        goto LABEL_36;
      result = *(double *)__endptr;
      v22 = v24;
      *(_OWORD *)a2 = *(_OWORD *)__endptr;
      *(_OWORD *)(a2 + 16) = v22;
      v16 = v25;
      goto LABEL_17;
    }
    if ( v10 != 11 )
      goto LABEL_36;
    v11 = *(_DWORD *)(a2 + 32);
    v12 = *__error();
    *__error() = 0;
    v13 = strtol(v8, __endptr, 10);
    if ( v13 < 0 || (v14 = v13, *__error() == 34) )
    {
      *__error() = v12;
      goto LABEL_36;
    }
    *__error() = v12;
    if ( *__endptr[0] || v11 <= (unsigned int)v14 )
      goto LABEL_36;
    if ( v14 )
      break;
LABEL_15:
    if ( (unsigned int)sub_100243194(v5, *(unsigned int *)(a2 + 28), __s2) )
      goto LABEL_36;
    result = *(double *)__s2;
    v15 = v27;
    *(_OWORD *)a2 = *(_OWORD *)__s2;
    *(_OWORD *)(a2 + 16) = v15;
    v16 = v28;
LABEL_17:
    *(_QWORD *)(a2 + 32) = v16;
    v8 = a3[v9++];
    if ( !v8 )
      return result;
  }
  while ( !(unsigned int)sub_100243A20(v5, *(unsigned int *)(a2 + 28), a2) && !(unsigned int)sub_100243DD4(v5, a2) )
  {
    if ( !--v14 )
      goto LABEL_15;
  }
LABEL_36:
  *(_QWORD *)(a2 + 32) = 0;
  *(_OWORD *)a2 = 0u;
  *(_OWORD *)(a2 + 16) = 0u;
  return 0.0;
}
