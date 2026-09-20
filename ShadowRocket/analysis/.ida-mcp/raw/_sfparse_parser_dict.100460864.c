// _sfparse_parser_dict @ 0x100460864
__int64 __fastcall sfparse_parser_dict(__int64 a1, __int64 a2, __int64 a3)
{
  int v6; // w8
  __int64 result; // x0
  _BYTE *v8; // x8
  _BYTE *v9; // x9
  _BYTE *v10; // x8
  _BYTE *v11; // x9
  int v12; // w8

  v6 = *(_DWORD *)(a1 + 16);
  if ( v6 <= 10 )
  {
    if ( !v6 )
    {
      v9 = *(_BYTE **)a1;
      v8 = *(_BYTE **)(a1 + 8);
      while ( v9 != v8 )
      {
        if ( *v9 != 32 )
        {
          if ( v9 != v8 )
            goto LABEL_16;
          return 4294967294LL;
        }
        *(_QWORD *)a1 = ++v9;
      }
      return 4294967294LL;
    }
    if ( v6 != 9 )
LABEL_33:
      sub_100525B98();
    goto LABEL_8;
  }
  if ( v6 != 11 )
  {
    if ( v6 != 12 )
      goto LABEL_33;
    if ( (unsigned int)sub_100460148(a1) )
      return 0xFFFFFFFFLL;
LABEL_8:
    if ( (unsigned int)sub_10046081C(a1) )
      return 0xFFFFFFFFLL;
  }
  result = sub_1004609B8(a1);
  if ( (_DWORD)result )
    return result;
LABEL_16:
  if ( (unsigned int)sub_10046018C(a1, a2) )
    return 0xFFFFFFFFLL;
  v10 = *(_BYTE **)a1;
  v11 = *(_BYTE **)(a1 + 8);
  if ( *(_BYTE **)a1 == v11 || *v10 != 61 )
  {
    if ( a3 )
    {
      *(_QWORD *)a3 = 0;
      *(_DWORD *)(a3 + 8) = 1;
    }
    goto LABEL_28;
  }
  *(_QWORD *)a1 = v10 + 1;
  if ( v10 + 1 == v11 )
    return 0xFFFFFFFFLL;
  if ( v10[1] == 40 )
  {
    if ( a3 )
      *(_QWORD *)a3 = 6;
    *(_QWORD *)a1 = v10 + 2;
    v12 = 12;
    goto LABEL_29;
  }
  result = sub_1004601E8(a1, a3);
  if ( !(_DWORD)result )
  {
LABEL_28:
    v12 = 9;
LABEL_29:
    result = 0;
    *(_DWORD *)(a1 + 16) = v12;
  }
  return result;
}
