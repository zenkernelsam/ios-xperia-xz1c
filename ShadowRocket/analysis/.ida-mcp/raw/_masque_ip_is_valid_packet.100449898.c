// _masque_ip_is_valid_packet @ 0x100449898
bool __fastcall masque_ip_is_valid_packet(unsigned __int8 *a1, unsigned __int64 a2)
{
  _BOOL8 result; // x0
  unsigned int v4; // w8
  unsigned __int64 v5; // x8

  result = 0;
  if ( a1 && a2 )
  {
    v4 = *a1;
    if ( v4 >> 4 == 6 )
    {
      return a2 > 0x27;
    }
    else if ( v4 >> 4 == 4 && a2 >= 0x14 && (v4 & 0xF0) == 0x40 )
    {
      v5 = 4LL * (v4 & 0xF);
      return (unsigned int)v5 > 0x13 && v5 <= a2;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
