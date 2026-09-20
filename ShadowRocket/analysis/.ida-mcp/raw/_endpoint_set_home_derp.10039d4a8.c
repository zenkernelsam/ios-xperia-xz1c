// _endpoint_set_home_derp @ 0x10039d4a8
__int64 __fastcall endpoint_set_home_derp(__int64 result, int a2)
{
  __int64 v2; // x19

  if ( result )
  {
    v2 = result;
    *(_WORD *)(result + 4114) = a2;
    if ( a2 )
    {
      result = endpoint_add_derp(result, a2, 0);
      *(_DWORD *)(v2 + 3948) = -1;
    }
  }
  return result;
}
