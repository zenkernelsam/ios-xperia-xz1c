// _nghttp2_iv_check @ 0x1004545c8
__int64 __fastcall nghttp2_iv_check(__int64 a1, __int64 a2)
{
  _DWORD *i; // x8
  int v3; // w10

  if ( !a2 )
    return 1;
  for ( i = (_DWORD *)(a1 + 4); ; i += 2 )
  {
    v3 = *(i - 1);
    if ( v3 <= 4 )
      break;
    if ( v3 == 5 )
    {
      if ( (unsigned int)(*i - 0x1000000) < 0xFF004000 )
        return 0;
    }
    else
    {
      if ( v3 == 8 )
        goto LABEL_13;
      if ( v3 == 9 && *i > 1u )
        return 0;
    }
LABEL_16:
    if ( !--a2 )
      return 1;
  }
  if ( v3 == 2 )
  {
LABEL_13:
    if ( *i >= 2u )
      return 0;
    goto LABEL_16;
  }
  if ( v3 != 4 || (*i & 0x80000000) == 0 )
    goto LABEL_16;
  return 0;
}
