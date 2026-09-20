// -[DLWInterfaceManager supportsIPv4] @ 0x1000381b8
bool __cdecl -[DLWInterfaceManager supportsIPv4](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v3; // x20
  DLWNetworkPath *v4; // x21
  DLWRuleManager *v5; // x22
  unsigned int v6; // w23
  DLWNetworkPath *v7; // x19
  unsigned __int8 v8; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  if ( -[DLWNetworkPath countDNS4](v3, "countDNS4") )
    goto LABEL_7;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  if ( !-[DLWNetworkPath supportsIPv6](v4, "supportsIPv6") )
  {
    objc_release(v4);
LABEL_7:
    objc_release(v3);
    goto LABEL_8;
  }
  v5 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v6 = -[DLWRuleManager allowIPv6Only](v5, "allowIPv6Only");
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  if ( !v6 )
  {
LABEL_8:
    v7 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
    v8 = -[DLWNetworkPath supportsIPv4](v7, "supportsIPv4");
    goto LABEL_9;
  }
  if ( byte_100804E10 != 1 )
    return 0;
  v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
  -[DLWNetworkPath log:format:](v7, "log:format:", 3, CFSTR("network manager interface => ipv6-only-if-no-ipv4-dns"));
  v8 = 0;
LABEL_9:
  objc_release(v7);
  return v8;
}
