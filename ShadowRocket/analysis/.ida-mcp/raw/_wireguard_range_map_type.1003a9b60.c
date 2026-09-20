// _wireguard_range_map_type @ 0x1003a9b60
__int64 __fastcall wireguard_range_map_type(_DWORD *a1)
{
  __int64 result; // x0

  result = (unsigned int)a1[1];
  if ( (_DWORD)result != *a1 )
    return *a1 + arc4random_uniform(result - *a1);
  return result;
}
