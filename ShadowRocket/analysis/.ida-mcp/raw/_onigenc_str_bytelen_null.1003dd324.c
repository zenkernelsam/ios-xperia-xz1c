// _onigenc_str_bytelen_null @ 0x1003dd324
__int64 __fastcall onigenc_str_bytelen_null(__int64 a1, _BYTE *a2)
{
  int v2; // w19
  _BYTE *i; // x20
  int v5; // w8
  unsigned __int8 *v6; // x9
  int v7; // w10

  v2 = (int)a2;
  for ( i = a2; ; i += (*(int (__fastcall **)(_BYTE *))a1)(i) )
  {
    if ( *i )
      continue;
    v5 = *(_DWORD *)(a1 + 20);
    if ( v5 == 1 )
      break;
    if ( v5 >= 2 )
    {
      v6 = i + 1;
      v7 = v5 + 1;
      while ( !*v6++ )
      {
        if ( --v7 <= 2 )
          return (unsigned int)((_DWORD)i - v2);
      }
    }
  }
  return (unsigned int)((_DWORD)i - v2);
}
