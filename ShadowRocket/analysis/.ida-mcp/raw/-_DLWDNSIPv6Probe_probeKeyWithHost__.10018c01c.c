// -[DLWDNSIPv6Probe probeKeyWithHost:] @ 0x10018c01c
id __cdecl -[DLWDNSIPv6Probe probeKeyWithHost:](DLWDNSIPv6Probe *self, SEL a2, id a3)
{
  __CFString *v3; // x20
  DLWInterfaceManager *v4; // x0
  DLWInterfaceManager *v5; // x19
  const __CFString *v6; // x26
  const __CFString *v7; // x0
  __CFString *v8; // x22
  const __CFString *v9; // x27
  NSString *v10; // x21

  v3 = (__CFString *)objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v5 = v4;
  if ( v3 )
    v6 = v3;
  else
    v6 = &stru_100735290;
  v7 = (const __CFString *)objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager interfaceName](v4, "interfaceName"));
  v8 = (__CFString *)v7;
  if ( v7 )
    v9 = v7;
  else
    v9 = &stru_100735290;
  v10 = objc_retainAutoreleasedReturnValue(
          +[NSString stringWithFormat:](
            &OBJC_CLASS___NSString,
            "stringWithFormat:",
            CFSTR("%@|%@|%u|%d|%d|%d"),
            v6,
            v9,
            -[DLWInterfaceManager interfaceIndex](v5, "interfaceIndex"),
            -[DLWInterfaceManager supportsIPv4](v5, "supportsIPv4"),
            -[DLWInterfaceManager supportsIPv6](v5, "supportsIPv6"),
            -[DLWInterfaceManager isIPv6Enabled](v5, "isIPv6Enabled")));
  objc_release(v3);
  objc_release(v8);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v10);
}
