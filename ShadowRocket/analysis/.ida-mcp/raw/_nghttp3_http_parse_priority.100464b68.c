// _nghttp3_http_parse_priority @ 0x100464b68
__int64 __fastcall nghttp3_http_parse_priority(int *a1, __int64 a2, __int64 a3)
{
  int v4; // w22
  char v5; // w21
  __int64 v6; // x20
  int v7; // w0
  int v8; // w8
  __int64 result; // x0
  int v10; // [xsp+8h] [xbp-68h] BYREF
  unsigned __int64 v11; // [xsp+10h] [xbp-60h]
  _QWORD v12[2]; // [xsp+20h] [xbp-50h] BYREF
  _BYTE v13[28]; // [xsp+30h] [xbp-40h] BYREF
  __int16 v14; // [xsp+4Ch] [xbp-24h]
  char v15; // [xsp+4Eh] [xbp-22h]

  v4 = *a1;
  v5 = *((_BYTE *)a1 + 4);
  v6 = (__int64)a1 + 5;
  v14 = *(_WORD *)((char *)a1 + 5);
  v15 = *((_BYTE *)a1 + 7);
  sfparse_parser_init((__int64)v13, a2, a3);
  while ( 1 )
  {
    v7 = sfparse_parser_dict((__int64)v13, (__int64)v12, (__int64)&v10);
    if ( v7 )
      break;
    if ( v12[1] == 1 )
    {
      v8 = *(unsigned __int8 *)v12[0];
      if ( v8 == 117 )
      {
        result = 4294967195LL;
        if ( v10 != 1 )
          return result;
        v4 = v11;
        if ( v11 > 7 )
          return result;
      }
      else if ( v8 == 105 )
      {
        if ( v10 )
          return 4294967195LL;
        v5 = v11;
      }
    }
  }
  if ( v7 == -2 )
  {
    *a1 = v4;
    *((_BYTE *)a1 + 4) = v5;
    *(_WORD *)v6 = v14;
    *(_BYTE *)(v6 + 2) = v15;
    return 0;
  }
  return 4294967195LL;
}
