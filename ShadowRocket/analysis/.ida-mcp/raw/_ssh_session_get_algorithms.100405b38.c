// _ssh_session_get_algorithms @ 0x100405b38 size=0x80
__n128 __fastcall ssh_session_get_algorithms(__int64 a1, __int64 a2)
{
  unsigned int v2; // w9
  __int64 v4; // x9
  __n128 result; // q0

  if ( a1 && a2 && !*(_DWORD *)(a1 + 198912) )
  {
    v2 = *(_DWORD *)(a1 + 176);
    if ( v2 != 15 && v2 >= 9 )
    {
      *(_OWORD *)(a2 + 32) = 0u;
      *(_OWORD *)(a2 + 48) = 0u;
      *(_OWORD *)a2 = 0u;
      *(_OWORD *)(a2 + 16) = 0u;
      *(_QWORD *)a2 = *(_QWORD *)(a1 + 904);
      v4 = a1 + 1012;
      if ( !*(_BYTE *)(a1 + 1012) )
        v4 = 0;
      *(_QWORD *)(a2 + 8) = v4;
      *(_OWORD *)(a2 + 16) = *(_OWORD *)(a1 + 912);
      *(_OWORD *)(a2 + 32) = *(_OWORD *)(a1 + 928);
      result = *(__n128 *)(a1 + 944);
      *(__n128 *)(a2 + 48) = result;
    }
  }
  return result;
}