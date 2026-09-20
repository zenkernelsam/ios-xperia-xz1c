// _jv_parser_set_buf @ 0x1003cc330
__int64 __fastcall jv_parser_set_buf(__int64 result, unsigned __int8 *a2, int a3, int a4)
{
  unsigned int v4; // w8
  int v5; // w13
  int v6; // w14
  int v7; // w15
  bool v8; // zf
  int v9; // w13

  if ( *(_QWORD *)result && *(_DWORD *)(result + 12) != *(_DWORD *)(result + 8) )
    sub_1005245AC();
  if ( a3 >= 1 )
  {
    v4 = *(_DWORD *)(result + 24);
    do
    {
      if ( v4 > 2 )
        break;
      v5 = *a2;
      v6 = byte_10060F4AC[v4];
      v7 = v4 ? 255 : 3;
      v8 = v5 == v6;
      v9 = v5 == v6;
      if ( v8 )
        ++v4;
      else
        v4 = v7;
      if ( v8 )
        ++a2;
      a3 -= v9;
      *(_DWORD *)(result + 24) = v4;
    }
    while ( a3 > 0 );
  }
  *(_QWORD *)result = a2;
  *(_DWORD *)(result + 8) = a3;
  *(_DWORD *)(result + 12) = 0;
  *(_DWORD *)(result + 16) = a4;
  return result;
}
