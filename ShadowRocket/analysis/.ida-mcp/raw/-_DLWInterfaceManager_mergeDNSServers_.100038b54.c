// -[DLWInterfaceManager mergeDNSServers] @ 0x100038b54
void __cdecl -[DLWInterfaceManager mergeDNSServers](DLWInterfaceManager *self, SEL a2)
{
  DLWNetworkPath *v3; // x21
  id v4; // x19
  DLWRuleManager *v5; // x22
  NSArray *v6; // x21
  DLWRuleManager *v7; // x23
  NSArray *v8; // x22
  DLWRuleManager *v9; // x24
  NSArray *v10; // x23
  DLWNetworkPath *v11; // x24
  unsigned __int8 v12; // w25
  id v13; // x25
  void *v14; // x27
  NSString *v15; // x26
  DLWRuleManager *v16; // x24
  id v17; // x27
  NSArray *v18; // x24
  DLWRuleManager *v19; // x25
  NSArray *v20; // x0
  NSArray *DNSServers; // x8
  NSArray *v22; // x0
  NSArray *directDNSServers; // x8
  NSArray *v24; // x0
  NSArray *fallbackDNSServers; // x8
  NSArray *v26; // x0
  NSArray *proxyDNSServers; // x8

  v3 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath systemDNSServers](v3, "systemDNSServers"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager directDNSServers](v5, "directDNSServers"));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fallbackDNSServers](v7, "fallbackDNSServers"));
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager proxyDNSServers](v9, "proxyDNSServers"));
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager networkPath](self, "networkPath"));
  v12 = -[DLWNetworkPath isCellular](v11, "isCellular");
  objc_release(v11);
  if ( (v12 & 1) != 0 )
    goto LABEL_10;
  v13 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager ssid](self, "ssid"));
  if ( !objc_msgSend(v13, "length") )
  {
    objc_release(v13);
LABEL_10:
    v19 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager DNSServers](v19, "DNSServers"));
    objc_release(v19);
    goto LABEL_11;
  }
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "lowercaseString"));
  v15 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("ssid:%@"), v14));
  objc_release(v14);
  v16 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v17 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupAddrressWithDomain:](v16, "lookupAddrressWithDomain:", v15));
  objc_release(v16);
  if ( v17 && (unsigned int)objc_msgSend(v17, "isServer") )
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "ssidServers"));
  else
    v18 = 0;
  objc_release(v17);
  objc_release(v15);
  objc_release(v13);
  if ( !v18 )
    goto LABEL_10;
LABEL_11:
  v20 = (NSArray *)objc_retainAutoreleasedReturnValue(
                     -[DLWInterfaceManager mergeDNSServers:systemDNSServers:type:](
                       self,
                       "mergeDNSServers:systemDNSServers:type:",
                       v18,
                       v4,
                       0));
  DNSServers = self->_DNSServers;
  self->_DNSServers = v20;
  objc_release(DNSServers);
  v22 = (NSArray *)objc_retainAutoreleasedReturnValue(
                     -[DLWInterfaceManager mergeDNSServers:systemDNSServers:type:](
                       self,
                       "mergeDNSServers:systemDNSServers:type:",
                       v6,
                       v4,
                       1));
  directDNSServers = self->_directDNSServers;
  self->_directDNSServers = v22;
  objc_release(directDNSServers);
  v24 = (NSArray *)objc_retainAutoreleasedReturnValue(
                     -[DLWInterfaceManager mergeDNSServers:systemDNSServers:type:](
                       self,
                       "mergeDNSServers:systemDNSServers:type:",
                       v8,
                       v4,
                       2));
  fallbackDNSServers = self->_fallbackDNSServers;
  self->_fallbackDNSServers = v24;
  objc_release(fallbackDNSServers);
  v26 = (NSArray *)objc_retainAutoreleasedReturnValue(
                     -[DLWInterfaceManager mergeDNSServers:systemDNSServers:type:](
                       self,
                       "mergeDNSServers:systemDNSServers:type:",
                       v10,
                       v4,
                       3));
  proxyDNSServers = self->_proxyDNSServers;
  self->_proxyDNSServers = v26;
  objc_release(proxyDNSServers);
  objc_release(v10);
  objc_release(v8);
  objc_release(v6);
  objc_release(v4);
  objc_release(v18);
}
