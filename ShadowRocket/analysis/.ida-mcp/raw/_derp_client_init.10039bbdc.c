// _derp_client_init @ 0x10039bbdc
__n128 __fastcall derp_client_init(_DWORD *a1, __int64 a2, __int64 a3)
{
  __n128 result; // q0

  bzero(a1, 0x10198u);
  *a1 = 0;
  if ( a2 )
  {
    result = *(__n128 *)a2;
    *(_OWORD *)(a1 + 5) = *(_OWORD *)(a2 + 16);
    *(__n128 *)(a1 + 1) = result;
  }
  if ( a3 )
  {
    result = *(__n128 *)a3;
    *(_OWORD *)(a1 + 13) = *(_OWORD *)(a3 + 16);
    *(__n128 *)(a1 + 9) = result;
  }
  return result;
}
