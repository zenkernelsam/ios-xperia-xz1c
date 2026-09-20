// -[DLWNetworkPath updateWithPath:] @ 0x100035e24
void __cdecl -[DLWNetworkPath updateWithPath:](DLWNetworkPath *self, SEL a2, id a3)
{
  NSObject *v4; // x19
  unsigned int v5; // w22
  NSString *v6; // x21
  const __CFString *v7; // x23
  DLWLogger *v8; // x24
  DLWLogger *v9; // x23
  DLWLogger *v10; // x23
  DLWLogger *v11; // x23
  NSString *v12; // x24
  DLWLogger *v13; // x23
  NSString *v14; // x22
  _QWORD enumerate_block[5]; // [xsp+8h] [xbp-68h] BYREF

  v4 = (NSObject *)objc_retain(a3);
  v5 = -[DLWNetworkPath supportsIPv6](self, "supportsIPv6");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath interfaceName](self, "interfaceName"));
  -[DLWNetworkPath setStatus:](self, "setStatus:", (unsigned __int8)nw_path_get_status(v4));
  -[DLWNetworkPath setExpensive:](self, "setExpensive:", nw_path_is_expensive(v4));
  -[DLWNetworkPath setSupportsIPv6:](self, "setSupportsIPv6:", nw_path_has_ipv6(v4));
  -[DLWNetworkPath setSupportsIPv4:](self, "setSupportsIPv4:", nw_path_has_ipv4(v4));
  -[DLWNetworkPath setSupportsDNS:](self, "setSupportsDNS:", nw_path_has_dns(v4));
  if ( nw_path_uses_interface_type(v4, nw_interface_type_wifi) )
  {
    -[DLWNetworkPath setType:](self, "setType:", 1);
    if ( (byte_100804E10 & 1) != 0 )
    {
      v7 = CFSTR("network manager interface type => wifi");
LABEL_15:
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v8, "log:format:", 3, v7);
      objc_release(v8);
    }
  }
  else if ( nw_path_uses_interface_type(v4, nw_interface_type_cellular) )
  {
    -[DLWNetworkPath setType:](self, "setType:", 2);
    if ( (byte_100804E10 & 1) != 0 )
    {
      v7 = CFSTR("network manager interface type => cellular");
      goto LABEL_15;
    }
  }
  else if ( nw_path_uses_interface_type(v4, nw_interface_type_wired) )
  {
    -[DLWNetworkPath setType:](self, "setType:", 3);
    if ( (byte_100804E10 & 1) != 0 )
    {
      v7 = CFSTR("network manager interface type => wired");
      goto LABEL_15;
    }
  }
  else if ( nw_path_uses_interface_type(v4, nw_interface_type_loopback) )
  {
    -[DLWNetworkPath setType:](self, "setType:", 4);
    if ( (byte_100804E10 & 1) != 0 )
    {
      v7 = CFSTR("network manager interface type => loopback");
      goto LABEL_15;
    }
  }
  else
  {
    -[DLWNetworkPath setType:](self, "setType:", 0);
    if ( byte_100804E10 == 1 )
    {
      v7 = CFSTR("network manager interface type => other");
      goto LABEL_15;
    }
  }
  enumerate_block[0] = _NSConcreteStackBlock;
  enumerate_block[1] = 3254779904LL;
  enumerate_block[2] = sub_100036214;
  enumerate_block[3] = &unk_100719298;
  enumerate_block[4] = self;
  nw_path_enumerate_interfaces(v4, enumerate_block);
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v9,
      "log:format:",
      3,
      CFSTR("network manager supports ipv6 => %d"),
      -[DLWNetworkPath supportsIPv6](self, "supportsIPv6"));
    objc_release(v9);
    if ( (byte_100804E10 & 1) != 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v10,
        "log:format:",
        3,
        CFSTR("network manager supports ipv4 => %d"),
        -[DLWNetworkPath supportsIPv4](self, "supportsIPv4"));
      objc_release(v10);
      if ( (byte_100804E10 & 1) != 0 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath interfaceName](self, "interfaceName"));
        -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("network manager interface name => %@"), v12);
        objc_release(v12);
        objc_release(v11);
        if ( (byte_100804E10 & 1) != 0 )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v13,
            "log:format:",
            3,
            CFSTR("network manager interface index => %u"),
            -[DLWNetworkPath interfaceIndex](self, "interfaceIndex"));
          objc_release(v13);
        }
      }
    }
  }
  if ( -[DLWNetworkPath status](self, "status") == 1 )
  {
    -[DLWNetworkPath lookupAddress](self, "lookupAddress");
  }
  else
  {
    -[DLWNetworkPath setInterfaceName:](self, "setInterfaceName:", &stru_100735290);
    -[DLWNetworkPath setDnsServers:](self, "setDnsServers:", __NSArray0__);
    -[DLWNetworkPath setAddress:](self, "setAddress:", &stru_100735290);
  }
  if ( v5 == -[DLWNetworkPath supportsIPv6](self, "supportsIPv6") )
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath interfaceName](self, "interfaceName"));
    -[DLWNetworkPath setNeedsReassert:](
      self,
      "setNeedsReassert:",
      (unsigned int)-[NSString isEqualToString:](v14, "isEqualToString:", v6) ^ 1);
    objc_release(v14);
  }
  else
  {
    -[DLWNetworkPath setNeedsReassert:](self, "setNeedsReassert:", 1);
  }
  objc_release(v6);
  objc_release(v4);
}
