// _jvp_utf8_decode_length @ 0x1003cf058
__int64 __fastcall jvp_utf8_decode_length(int a1)
{
  unsigned int v1; // w8

  if ( (a1 & 0xF0) == 0xE0 )
    v1 = 3;
  else
    v1 = 4;
  if ( (a1 & 0xE0) == 0xC0 )
    v1 = 2;
  if ( a1 < 0 )
    return v1;
  else
    return 1;
}
