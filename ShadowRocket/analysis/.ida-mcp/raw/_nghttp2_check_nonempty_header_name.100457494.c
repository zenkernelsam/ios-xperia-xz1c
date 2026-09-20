// _nghttp2_check_nonempty_header_name @ 0x100457494
__int64 __fastcall nghttp2_check_nonempty_header_name(unsigned __int8 *a1, __int64 a2)
{
  __int64 v2; // x8

  if ( !a2 )
    return 1;
  while ( 1 )
  {
    v2 = byte_100669669[*a1];
    if ( (_DWORD)v2 != 1 )
      break;
    ++a1;
    if ( !--a2 )
      return 1;
  }
  return v2;
}
