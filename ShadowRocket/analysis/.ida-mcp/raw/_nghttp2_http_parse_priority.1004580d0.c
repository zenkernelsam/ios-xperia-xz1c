// _nghttp2_http_parse_priority @ 0x1004580d0
__int64 __fastcall nghttp2_http_parse_priority(int *a1)
{
  int v2; // w20
  int v3; // w21
  int v4; // w0
  int v5; // w8
  __int64 result; // x0
  int v7; // [xsp+0h] [xbp-60h] BYREF
  unsigned __int64 v8; // [xsp+8h] [xbp-58h]
  _QWORD v9[2]; // [xsp+18h] [xbp-48h] BYREF
  _BYTE v10[24]; // [xsp+28h] [xbp-38h] BYREF

  v3 = *a1;
  v2 = a1[1];
  sfparse_parser_init(v10);
  while ( 1 )
  {
    v4 = sfparse_parser_dict(v10, v9, &v7);
    if ( v4 )
      break;
    if ( v9[1] == 1 )
    {
      v5 = *(unsigned __int8 *)v9[0];
      if ( v5 == 117 )
      {
        result = 4294966795LL;
        if ( v7 != 1 )
          return result;
        v3 = v8;
        if ( v8 > 7 )
          return result;
      }
      else if ( v5 == 105 )
      {
        if ( v7 )
          return 4294966795LL;
        v2 = v8;
      }
    }
  }
  if ( v4 == -2 )
  {
    *a1 = v3;
    a1[1] = v2;
    return 0;
  }
  return 4294966795LL;
}
