// _control_tick @ 0x1003977d0
__int64 __fastcall control_tick(__int64 result)
{
  if ( result )
  {
    if ( *(_DWORD *)(result + 40) == 3 )
      *(_BYTE *)(result + 128041) = 1;
  }
  return result;
}
