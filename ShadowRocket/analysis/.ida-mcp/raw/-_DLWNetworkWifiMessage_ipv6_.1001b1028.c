// -[DLWNetworkWifiMessage ipv6] @ 0x1001b1028
bool __cdecl -[DLWNetworkWifiMessage ipv6](DLWNetworkWifiMessage *self, SEL a2)
{
  DLWInterfaceManager *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v3 = -[DLWInterfaceManager isIPv6Enabled](v2, "isIPv6Enabled");
  objc_release(v2);
  return v3;
}
