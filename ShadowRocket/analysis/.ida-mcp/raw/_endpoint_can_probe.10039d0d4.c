// _endpoint_can_probe @ 0x10039d0d4
bool __fastcall endpoint_can_probe(_BOOL8 result, unsigned __int64 a2)
{
  if ( result )
  {
    if ( *(_BYTE *)(result + 112) == 1 )
    {
      if ( *(_DWORD *)result == 4 )
        return *(_QWORD *)(result + 72) > a2;
      else
        return (unsigned int)(*(_DWORD *)result - 1) > 1 || *(_QWORD *)(result + 104) <= a2;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
