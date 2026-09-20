// _control_get_register_error @ 0x1003953f4
__int64 __fastcall control_get_register_error(__int64 result)
{
  if ( result )
  {
    if ( *(_BYTE *)(result + 1068) )
      result += 1068;
    else
      return 0;
  }
  return result;
}
