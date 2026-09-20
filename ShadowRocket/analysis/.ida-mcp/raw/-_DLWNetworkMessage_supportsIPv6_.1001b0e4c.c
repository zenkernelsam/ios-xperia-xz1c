// -[DLWNetworkMessage supportsIPv6] @ 0x1001b0e4c
bool __cdecl -[DLWNetworkMessage supportsIPv6](DLWNetworkMessage *self, SEL a2)
{
  DLWInterfaceManager *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v3 = -[DLWInterfaceManager isIPv6Enabled](v2, "isIPv6Enabled");
  objc_release(v2);
  return v3;
}
