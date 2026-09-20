// -[DLWInterfaceManager updateInterfaceWithPath:] @ 0x100037914
void __cdecl -[DLWInterfaceManager updateInterfaceWithPath:](DLWInterfaceManager *self, SEL a2, id a3)
{
  NSObject *v4; // x19
  DLWNetworkPath *v5; // x21
  unsigned int v6; // w22
  _BOOL8 has_ipv6; // x22
  DLWNetworkPath *v8; // x21
  DLWLogger *v9; // x21
  DLWNetworkPath *v10; // x22
  NSString *v11; // x23
  DLWNetworkUsage *v12; // x21
  _QWORD v13[5]; // [xsp+8h] [xbp-58h] BYREF

  v4 = (NSObject *)objc_retain(a3);
  -[DLWInterfaceManager invalidateMergedDNSServers](self, "invalidateMergedDNSServers");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v6 = -[DLWNetworkPath onlyIPv6SupportChanged](v5, "onlyIPv6SupportChanged");
  objc_release(v5);
  if ( v6 )
  {
    has_ipv6 = nw_path_has_ipv6(v4);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
    -[DLWNetworkPath setSupportsIPv6:](v8, "setSupportsIPv6:", has_ipv6);
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
    -[DLWNetworkPath updateWithPath:](v8, "updateWithPath:", v4);
  }
  objc_release(v8);
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath address](v10, "address"));
    -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("network manager primary ip address => %@"), v11);
    objc_release(v11);
    objc_release(v10);
    objc_release(v9);
  }
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_100037ACC;
  v13[3] = &unk_100718448;
  v13[4] = self;
  -[DLWInterfaceManager fetchSSIDWithBlock:](self, "fetchSSIDWithBlock:", v13);
  v12 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage setCellular:](v12, "setCellular:", -[DLWInterfaceManager isCellular](self, "isCellular"));
  objc_release(v12);
  objc_release(v4);
}
