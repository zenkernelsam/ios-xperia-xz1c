// _sfparse_parser_inner_list @ 0x100460708
__int64 __fastcall sfparse_parser_inner_list(__int64 a1, __int64 a2)
{
  unsigned int v4; // w8
  unsigned __int8 *v5; // x8
  unsigned __int8 *v6; // x9
  unsigned __int8 *v7; // x9
  int v8; // w10
  unsigned __int8 *v9; // x8
  unsigned __int8 *v10; // x10
  int v11; // t1
  __int64 result; // x0
  int v13; // w8

  v4 = *(_DWORD *)(a1 + 16) & 3;
  if ( v4 > 1 )
  {
    if ( v4 != 3 )
      sub_100525B48();
    goto LABEL_10;
  }
  if ( v4 )
  {
    if ( (unsigned int)sub_10046081C(a1) )
      return 0xFFFFFFFFLL;
LABEL_10:
    v5 = *(unsigned __int8 **)a1;
    v7 = *(unsigned __int8 **)(a1 + 8);
    if ( *(unsigned __int8 **)a1 != v7 )
    {
      v8 = *v5;
      if ( v8 == 41 )
      {
LABEL_20:
        *(_QWORD *)a1 = v5 + 1;
        result = 4294967294LL;
        v13 = -8;
LABEL_21:
        *(_DWORD *)(a1 + 16) = *(_DWORD *)(a1 + 16) & v13 | 1;
        return result;
      }
      if ( v8 == 32 )
      {
        v9 = v5 + 1;
        while ( 1 )
        {
          *(_QWORD *)a1 = v9;
          if ( v9 == v7 )
            break;
          v10 = v9;
          v11 = *v9++;
          if ( v11 != 32 )
          {
            if ( v10 == v7 )
              return 0xFFFFFFFFLL;
            v5 = v9 - 1;
            goto LABEL_19;
          }
        }
      }
    }
    return 0xFFFFFFFFLL;
  }
  v5 = *(unsigned __int8 **)a1;
  v6 = *(unsigned __int8 **)(a1 + 8);
  while ( v5 != v6 && *v5 == 32 )
    *(_QWORD *)a1 = ++v5;
  if ( v5 == v6 )
    return 0xFFFFFFFFLL;
LABEL_19:
  if ( *v5 == 41 )
    goto LABEL_20;
  result = sub_1004601E8(a1, a2);
  if ( !(_DWORD)result )
  {
    v13 = -4;
    goto LABEL_21;
  }
  return result;
}
