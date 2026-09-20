// -[DLWNetworkPath compareIPv6WithPath:] @ 0x100035c90
bool __cdecl -[DLWNetworkPath compareIPv6WithPath:](DLWNetworkPath *self, SEL a2, id a3)
{
  NSObject *v4; // x19
  _BOOL8 has_ipv6; // x21
  bool v6; // w20

  v4 = (NSObject *)objc_retain(a3);
  if ( nw_path_get_status(v4) != nw_path_status_satisfied
    || (has_ipv6 = nw_path_has_ipv6(v4), has_ipv6 == -[DLWNetworkPath supportsIPv6](self, "supportsIPv6")) )
  {
    v6 = 0;
  }
  else
  {
    -[DLWNetworkPath setSupportsIPv6:](self, "setSupportsIPv6:", has_ipv6);
    v6 = 1;
  }
  objc_release(v4);
  return v6;
}
