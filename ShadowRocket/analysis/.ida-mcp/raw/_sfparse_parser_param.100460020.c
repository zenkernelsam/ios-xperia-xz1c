// _sfparse_parser_param @ 0x100460020
__int64 __fastcall sfparse_parser_param(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned int v6; // w8
  __int64 result; // x0
  _BYTE *v8; // x9
  _BYTE *v9; // x10
  _BYTE *i; // x8
  _BYTE *v11; // x8
  _BYTE *v12; // x9
  _BYTE *v13; // x9

  v6 = *(_DWORD *)(a1 + 16);
  if ( (v6 & 3) > 1 )
  {
    if ( (v6 & 3) != 2 )
      sub_100525A08();
  }
  else
  {
    if ( (v6 & 3) == 0 )
    {
      if ( (unsigned int)sub_100460148(a1) )
        return 0xFFFFFFFFLL;
      v6 = *(_DWORD *)(a1 + 16);
    }
    v6 = v6 & 0xFFFFFFFC | 2;
    *(_DWORD *)(a1 + 16) = v6;
  }
  v9 = *(_BYTE **)a1;
  v8 = *(_BYTE **)(a1 + 8);
  if ( *(_BYTE **)a1 != v8 && *v9 == 59 )
  {
    for ( i = v9 + 1; ; ++i )
    {
      *(_QWORD *)a1 = i;
      if ( i == v8 )
        break;
      if ( *i != 32 )
      {
        if ( i == v8 || (unsigned int)sub_10046018C(a1, a2) )
          return 0xFFFFFFFFLL;
        v12 = *(_BYTE **)a1;
        v11 = *(_BYTE **)(a1 + 8);
        if ( *(_BYTE **)a1 == v11 || *v12 != 61 )
        {
          result = 0;
          if ( a3 )
          {
            *(_QWORD *)a3 = 0;
            *(_DWORD *)(a3 + 8) = 1;
          }
        }
        else
        {
          v13 = v12 + 1;
          *(_QWORD *)a1 = v13;
          if ( v13 == v11 )
            return 0xFFFFFFFFLL;
          return sub_1004601E8(a1, a3);
        }
        return result;
      }
    }
    return 0xFFFFFFFFLL;
  }
  *(_DWORD *)(a1 + 16) = v6 | 3;
  return 4294967294LL;
}
