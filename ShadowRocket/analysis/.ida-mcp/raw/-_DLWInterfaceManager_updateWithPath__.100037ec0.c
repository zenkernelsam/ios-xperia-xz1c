// -[DLWInterfaceManager updateWithPath:] @ 0x100037ec0
void __cdecl -[DLWInterfaceManager updateWithPath:](DLWInterfaceManager *self, SEL a2, id a3)
{
  NSObject *v4; // x19
  DLWLogger *v5; // x21
  DLWNetworkPath *v6; // x21
  unsigned int v7; // w22
  DLWLogger *v8; // x0
  DLWLogger *v9; // x21
  const __CFString *v10; // x3
  DLWNetworkPath *v11; // x21
  unsigned int v12; // w22
  DLWNetworkPath *v13; // x20
  unsigned int v14; // w21
  DLWDNSTunnel *v15; // x20

  v4 = (NSObject *)objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("network manager network path => %@"), v4);
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v7 = -[DLWNetworkPath compareWithPath:](v6, "compareWithPath:", v4);
  objc_release(v6);
  if ( v7 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = v8;
      v10 = CFSTR("network manager path did change");
LABEL_9:
      -[DLWLogger log:format:](v8, "log:format:", 3, v10);
      objc_release(v9);
      goto LABEL_10;
    }
    goto LABEL_10;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v12 = -[DLWNetworkPath isChanged](v11, "isChanged");
  objc_release(v11);
  if ( v12 )
  {
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v9 = v8;
      v10 = CFSTR("network manager hash did change");
      goto LABEL_9;
    }
LABEL_10:
    -[DLWInterfaceManager updateInterfaceWithPath:](self, "updateInterfaceWithPath:", v4);
    goto LABEL_11;
  }
  if ( nw_path_get_status(v4) == nw_path_status_satisfied )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
    v14 = -[DLWNetworkPath compareIPv6WithPath:](v13, "compareIPv6WithPath:", v4);
    objc_release(v13);
    if ( v14 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
      -[DLWDNSTunnel reload](v15, "reload");
      objc_release(v15);
    }
  }
LABEL_11:
  objc_release(v4);
}
