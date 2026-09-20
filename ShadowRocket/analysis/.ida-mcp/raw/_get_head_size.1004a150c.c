// _get_head_size @ 0x1004a150c
__int64 __fastcall get_head_size(_BYTE *a1, int a2, __int64 a3)
{
  int v3; // w8

  if ( a1 && a2 >= 2 )
  {
    v3 = *a1 & 7;
    switch ( v3 )
    {
      case 1:
        return 7;
      case 3:
        return (unsigned int)((char)a1[1] + 4);
      case 4:
        return 19;
      default:
        return (unsigned int)a3;
    }
  }
  return a3;
}
