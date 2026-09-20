// -[DLWServer _backendPluginTlsSettings] @ 0x1000ae42c
id __cdecl -[DLWServer _backendPluginTlsSettings](DLWServer *self, SEL a2)
{
  NSString *v2; // x24
  NSDictionary *v4; // x21
  id v5; // x19
  NSDictionary *v6; // x22
  id v7; // x21
  id v8; // x22
  DLWLogger *v9; // x23
  unsigned __int8 v10; // w25
  NSString *v11; // x26
  unsigned int v12; // w27
  NSString *v13; // x28
  DLWLogger *v14; // x23
  NSString *v15; // x24
  id v16; // x20
  unsigned __int8 v18; // [xsp+1Fh] [xbp-51h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("host")));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("peer")));
  objc_release(v6);
  v18 = 0;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginTLSPeerWithAllowInsecure:](self, "pluginTLSPeerWithAllowInsecure:", &v18));
  if ( objc_msgSend(v7, "length") )
    goto LABEL_22;
  if ( !objc_msgSend(v5, "length") )
    goto LABEL_17;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
  v10 = (unsigned __int8)-[DLWLogger isEqualToString:](v9, "isEqualToString:", CFSTR("Vmess"));
  if ( (v10 & 1) == 0 )
  {
    v2 = objc_retainAutoreleasedReturnValue(-[DLWServer type](self, "type"));
    if ( !-[NSString isEqualToString:](v2, "isEqualToString:", CFSTR("VLESS")) )
      goto LABEL_15;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
  if ( ((unsigned int)objc_msgSend(CFSTR("h2"), "isEqualToString:", v11) & 1) == 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](self, "obfs"));
    if ( ((unsigned int)objc_msgSend(CFSTR("grpc"), "isEqualToString:", v13) & 1) == 0 )
    {
      objc_release(v13);
      objc_release(v11);
      if ( (v10 & 1) != 0 )
      {
LABEL_16:
        objc_release(v9);
        goto LABEL_17;
      }
LABEL_15:
      objc_release(v2);
      goto LABEL_16;
    }
    v12 = (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("www.example.com"));
    objc_release(v13);
    objc_release(v11);
    if ( (v10 & 1) != 0 )
      goto LABEL_7;
LABEL_11:
    objc_release(v2);
    objc_release(v9);
    if ( (v12 & 1) == 0 )
      goto LABEL_17;
    goto LABEL_12;
  }
  v12 = (unsigned int)objc_msgSend(v5, "isEqualToString:", CFSTR("www.example.com"));
  objc_release(v11);
  if ( (v10 & 1) == 0 )
    goto LABEL_11;
LABEL_7:
  objc_release(v9);
  if ( !v12 )
    goto LABEL_17;
LABEL_12:
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v2 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
    -[DLWLogger log:format:](v9, "log:format:", 1, CFSTR("backend <%@> tls peer is www.example.com"), v2);
    goto LABEL_15;
  }
LABEL_17:
  if ( byte_100804E10 == 1 && (v18 & 1) == 0 && (unsigned int)objc_msgSend(v8, "maybeIpAddress") && byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
    -[DLWLogger log:format:](v14, "log:format:", 1, CFSTR("backend <%@> tls peer is ip address ⚠️ => %@"), v15, v8);
    objc_release(v15);
    objc_release(v14);
  }
LABEL_22:
  v16 = objc_retainAutoreleasedReturnValue(
          -[DLWServer tlsSettingsWithPeer:allowInsecure:plugin:](
            self,
            "tlsSettingsWithPeer:allowInsecure:plugin:",
            v8,
            v18,
            1));
  objc_release(v8);
  objc_release(v7);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v16);
}
