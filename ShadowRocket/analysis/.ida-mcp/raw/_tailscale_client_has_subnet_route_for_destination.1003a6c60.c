// _tailscale_client_has_subnet_route_for_destination @ 0x1003a6c60
__int64 __fastcall tailscale_client_has_subnet_route_for_destination(__int64 a1, __int64 a2, __int64 a3)
{
  if ( a1 && a2 )
    return control_has_subnet_route_for_destination(*(_QWORD *)(a1 + 8), a2, a3);
  else
    return 0;
}
