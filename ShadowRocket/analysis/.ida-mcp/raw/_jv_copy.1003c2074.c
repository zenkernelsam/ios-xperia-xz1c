// _jv_copy @ 0x1003c2074
__int64 __fastcall jv_copy(__int64 result, _DWORD *a2)
{
  if ( (result & 0x80) != 0 )
    ++*a2;
  return result;
}
