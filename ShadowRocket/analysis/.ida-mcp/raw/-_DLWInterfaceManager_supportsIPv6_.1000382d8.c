// -[DLWInterfaceManager supportsIPv6] @ 0x1000382d8
bool __cdecl -[DLWInterfaceManager supportsIPv6](DLWInterfaceManager *self, SEL a2)
{
  DLWRuleManager *v3; // x20
  unsigned __int8 v4; // w21
  DLWNetworkPath *v5; // x0
  DLWNetworkPath *v6; // x19
  unsigned int v7; // w20

  v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v4 = -[DLWRuleManager isIPv6Enable](v3, "isIPv6Enable");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v6 = v5;
  if ( (v4 & 1) != 0 )
    LOBYTE(v7) = -[DLWNetworkPath supportsIPv6](v5, "supportsIPv6");
  else
    v7 = !-[DLWNetworkPath supportsIPv4](v5, "supportsIPv4");
  objc_release(v6);
  return v7;
}
