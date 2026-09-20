// _pcre_study @ 0x1004b37b0
char *__fastcall pcre_study(__int64 a1, unsigned int a2, const char **a3)
{
  char *result; // x0
  const char *v6; // x8
  unsigned __int64 v8; // x22
  unsigned int v9; // w3
  _BOOL4 v10; // w23
  __int64 v11; // x8
  int v12; // w0
  int v13; // w0
  int v14; // w21
  int v16; // w8
  __int128 v17; // q1
  int v18; // w8
  _QWORD v19[24]; // [xsp+0h] [xbp-130h] BYREF
  __int64 v20; // [xsp+C0h] [xbp-70h] BYREF
  int v21; // [xsp+CCh] [xbp-64h]
  __int128 v22; // [xsp+D0h] [xbp-60h] BYREF
  __int128 v23; // [xsp+E0h] [xbp-50h]

  v21 = 0;
  *a3 = 0;
  if ( !a1 || *(_DWORD *)a1 != 1346589253 )
  {
    result = 0;
    v6 = "argument is not a compiled regular expression";
    goto LABEL_6;
  }
  if ( (*(_DWORD *)(a1 + 12) & 1) == 0 )
  {
    result = 0;
    v6 = "argument not compiled in 8 bit mode";
LABEL_6:
    *a3 = v6;
    return result;
  }
  if ( a2 >= 0x10 )
  {
    result = 0;
    v6 = "unknown or incorrect option bit(s) set";
    goto LABEL_6;
  }
  v8 = a1
     + *(unsigned __int16 *)(a1 + 34)
     + *(unsigned __int16 *)(a1 + 36) * (unsigned __int64)*(unsigned __int16 *)(a1 + 38);
  v9 = *(_DWORD *)(a1 + 8);
  if ( v9 & 0x10 | *(_DWORD *)(a1 + 12) & 0x110 )
  {
    v10 = 0;
  }
  else
  {
    v11 = *(_QWORD *)(a1 + 48);
    v20 = v11;
    if ( !v11 )
    {
      pcre_fullinfo(a1, 0, 11, &v20);
      v11 = v20;
      v9 = *(_DWORD *)(a1 + 8);
    }
    v19[0] = v11;
    v19[1] = v11 + 256;
    v19[2] = v11 + 512;
    v19[3] = v11 + 832;
    v22 = 0u;
    v23 = 0u;
    v12 = sub_1004B3A04(v8, &v22, (v9 >> 11) & 1, v19);
    if ( v12 == 3 )
      goto LABEL_19;
    v10 = v12 == 1;
  }
  v13 = sub_1004B410C(a1, v8, v8);
  if ( v13 == -3 )
  {
LABEL_19:
    result = 0;
    v6 = "internal error: opcode not recognized";
    goto LABEL_6;
  }
  v14 = v13;
  if ( v13 == -2 )
  {
    result = 0;
    v6 = "internal error: missing capturing bracket";
    goto LABEL_6;
  }
  v16 = a2 > 7 || v13 > 0 || v10;
  if ( v16 != 1 )
    return 0;
  result = (char *)pcre_malloc(0x6Cu);
  if ( !result )
  {
    v6 = "failed to get memory";
    goto LABEL_6;
  }
  *((_QWORD *)result + 8) = 44;
  *(_QWORD *)result = 1;
  *((_QWORD *)result + 1) = result + 64;
  if ( v10 )
  {
    *((_DWORD *)result + 17) = 1;
    v17 = v23;
    *(_OWORD *)(result + 72) = v22;
    *(_OWORD *)(result + 88) = v17;
    v18 = 3;
  }
  else
  {
    *(_OWORD *)(result + 88) = 0u;
    *(_OWORD *)(result + 72) = 0u;
    v18 = 2;
  }
  if ( v14 < 1 )
  {
    *((_DWORD *)result + 26) = 0;
  }
  else
  {
    *((_DWORD *)result + 17) = v18;
    *((_DWORD *)result + 26) = v14;
  }
  return result;
}
