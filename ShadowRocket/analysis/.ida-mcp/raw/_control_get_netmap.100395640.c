// _control_get_netmap @ 0x100395640
__int64 __fastcall control_get_netmap(__int64 result)
{
  if ( result )
  {
    if ( *(_BYTE *)(result + 128040) )
      result += 1360;
    else
      return 0;
  }
  return result;
}
