// -[DLWNetworkWifiMessage ssid] @ 0x1001b0fbc
NSString *__cdecl -[DLWNetworkWifiMessage ssid](DLWNetworkWifiMessage *self, SEL a2)
{
  DLWInterfaceManager *v2; // x19
  __CFString *v3; // x20
  __CFString *v4; // x19
  __CFString *v5; // x0

  v2 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v3 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager ssid](v2, "ssid"));
  objc_release(v2);
  if ( v3 )
    v4 = v3;
  else
    v4 = &stru_100735290;
  v5 = objc_retainAutoreleaseReturnValue(v4);
  objc_release(v3);
  return &v4->isa;
}
