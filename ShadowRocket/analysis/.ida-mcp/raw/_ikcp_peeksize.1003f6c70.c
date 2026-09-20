// _ikcp_peeksize @ 0x1003f6c70
__int64 __fastcall ikcp_peeksize(__int64 a1)
{
  __int64 *v1; // x8
  __int64 *v2; // x9
  int v3; // w10
  __int64 result; // x0

  if ( !a1 )
    sub_100524C70();
  v2 = (__int64 *)(a1 + 152);
  v1 = *(__int64 **)(a1 + 152);
  if ( (__int64 *)(a1 + 152) == v1 )
    return 0xFFFFFFFFLL;
  v3 = *((_DWORD *)v1 + 6);
  if ( !v3 )
    return *((unsigned int *)v1 + 11);
  if ( *(_DWORD *)(a1 + 100) < (unsigned int)(v3 + 1) )
    return 0xFFFFFFFFLL;
  LODWORD(result) = 0;
  do
  {
    result = (unsigned int)(*((_DWORD *)v1 + 11) + result);
    if ( !*((_DWORD *)v1 + 6) )
      break;
    v1 = (__int64 *)*v1;
  }
  while ( v1 != v2 );
  return result;
}
