// _netif_set_addr @ 0x100441968
__int64 __fastcall netif_set_addr(__int64 a1, _DWORD *a2, _DWORD *a3, _DWORD *a4)
{
  _DWORD *v5; // x21
  _DWORD *v6; // x20
  __int64 result; // x0

  if ( !a2 )
    a2 = &ip_addr_any;
  if ( a3 )
    v5 = a3;
  else
    v5 = &ip_addr_any;
  if ( a4 )
    v6 = a4;
  else
    v6 = &ip_addr_any;
  if ( *a2 )
  {
    if ( *v5 != *(_DWORD *)(a1 + 32) )
    {
      *(_DWORD *)(a1 + 32) = *v5;
      *(_BYTE *)(a1 + 52) = 0;
    }
    if ( *v6 != *(_DWORD *)(a1 + 56) )
    {
      *(_DWORD *)(a1 + 56) = *v6;
      *(_BYTE *)(a1 + 76) = 0;
    }
    return sub_100441A38(a1);
  }
  else
  {
    result = sub_100441A38(a1);
    if ( *v5 != *(_DWORD *)(a1 + 32) )
    {
      *(_DWORD *)(a1 + 32) = *v5;
      *(_BYTE *)(a1 + 52) = 0;
    }
    if ( *v6 != *(_DWORD *)(a1 + 56) )
    {
      *(_DWORD *)(a1 + 56) = *v6;
      *(_BYTE *)(a1 + 76) = 0;
    }
  }
  return result;
}
