// _jvp_utf8_encode @ 0x1003cf08c
__int64 __fastcall jvp_utf8_encode(unsigned int a1, _BYTE *a2)
{
  __int64 result; // x0
  unsigned int v3; // w8
  unsigned int v4; // w9
  _BYTE *v5; // x10
  __int64 v6; // x11
  char v7; // w11

  if ( a1 >= 0x110000 )
    sub_1005248F4();
  if ( a1 >= 0x80 )
  {
    if ( a1 >= 0x800 )
    {
      if ( HIWORD(a1) )
      {
        v3 = (a1 >> 18) | 0xFFFFFFF0;
        v4 = a1 >> 12;
        v7 = a1 & 0x3F | 0x80;
        a1 >>= 6;
        v5 = a2 + 4;
        a2[3] = v7;
        v6 = 4;
      }
      else
      {
        v3 = (a1 >> 12) | 0xFFFFFFE0;
        v4 = a1 >> 6;
        v5 = a2 + 3;
        v6 = 3;
      }
      *a2 = v3;
      a2[1] = v4 & 0x3F | 0x80;
      a2[2] = a1 & 0x3F | 0x80;
      result = v5 - a2;
      if ( v5 - a2 != v6 )
        sub_1005248CC();
    }
    else
    {
      *a2 = (a1 >> 6) | 0xC0;
      a2[1] = a1 & 0x3F | 0x80;
      return 2;
    }
  }
  else
  {
    *a2 = a1;
    return 1;
  }
  return result;
}
