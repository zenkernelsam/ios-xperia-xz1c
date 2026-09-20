// -[DLWInterfaceManager isIPv6Enabled] @ 0x10003835c
bool __cdecl -[DLWInterfaceManager isIPv6Enabled](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v3 = -[DLWNetworkPath supportsIPv6](v2, "supportsIPv6");
  objc_release(v2);
  return v3;
}
