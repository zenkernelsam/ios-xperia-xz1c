// _ip6_select_source_address @ 0x10043e398
_DWORD *__fastcall ip6_select_source_address(__int64 a1, unsigned int *a2)
{
  unsigned int v3; // w9
  unsigned int v4; // w10
  int v5; // w12
  bool v6; // w13
  _DWORD *result; // x0
  unsigned __int8 v8; // w14
  _DWORD *v9; // x11
  unsigned __int8 *v10; // x8
  __int64 v11; // x15
  int v12; // w21
  int v13; // t1
  int v14; // w24
  int v15; // w23
  int v16; // w20
  unsigned int v17; // w19
  bool v18; // w20
  int v19; // w22
  int v20; // w23
  unsigned int v21; // w21

  v3 = *a2;
  if ( (*a2 & 0xE0LL) != 0x20 )
  {
    if ( (v3 & 0xC0FF) == 0x80FE )
    {
LABEL_4:
      v4 = 2;
      goto LABEL_17;
    }
    if ( v3 )
    {
      if ( (v3 & 0xFE) == 0xFC )
      {
        v4 = 8;
        goto LABEL_17;
      }
      if ( (_BYTE)v3 == 0xFF )
      {
        v4 = (v3 >> 8) & 0xF;
        goto LABEL_17;
      }
    }
    else if ( !a2[1] && !a2[2] && a2[3] == 0x1000000 )
    {
      goto LABEL_4;
    }
    if ( (v3 & 0xC0FF) == 0xC0FE )
      v4 = 5;
    else
      v4 = 14;
    goto LABEL_17;
  }
  v4 = 14;
LABEL_17:
  v5 = 0;
  v6 = 0;
  result = 0;
  v8 = 0;
  v9 = (_DWORD *)(a1 + 80);
  v10 = (unsigned __int8 *)(a1 + 152);
  v11 = 3;
  while ( 1 )
  {
    v13 = *v10++;
    v12 = v13;
    if ( (v13 & 0x10) != 0 )
      break;
LABEL_43:
    v9 += 6;
    if ( !--v11 )
      return result;
  }
  if ( (*v9 & 0xC0FFLL) == 0xC0FE )
    v14 = 5;
  else
    v14 = 15;
  if ( (*v9 & 0xFELL) == 0xFC )
    v15 = 8;
  else
    v15 = v14;
  if ( (*v9 & 0xC0FFLL) == 0x80FE )
    v16 = 2;
  else
    v16 = v15;
  if ( (*v9 & 0xE0LL) == 0x20 )
    v17 = 14;
  else
    v17 = v16;
  v18 = v12 == 48;
  if ( *v9 != v3 || v9[1] != a2[1] )
  {
    v19 = 0;
    v20 = 0;
    if ( !result )
    {
LABEL_42:
      v8 = v17;
      result = v9;
      v6 = v18;
      v5 = v19;
      goto LABEL_43;
    }
LABEL_38:
    if ( (v17 >= v8 || v4 > v17) && (v17 <= v8 || v4 <= v8) )
    {
      if ( v17 != v8 )
        goto LABEL_43;
      v21 = v12 == 48;
      if ( v21 <= v6 )
      {
        if ( v5 )
          v20 = 0;
        if ( v21 != v6 || !v20 )
          goto LABEL_43;
      }
    }
    goto LABEL_42;
  }
  if ( v9[2] != a2[2] || v9[3] != a2[3] )
  {
    v19 = 1;
    v20 = 1;
    if ( !result )
      goto LABEL_42;
    goto LABEL_38;
  }
  return v9;
}
