// -[DLWServer _backendTlsSettings] @ 0x1000ae0f0
id __cdecl -[DLWServer _backendTlsSettings](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned __int8 v4; // w21
  NSString *v6; // x20
  DLWLogger *v7; // x21
  NSString *v8; // x22
  NSString *v9; // x23
  unsigned __int8 v10; // w24
  NSString *v11; // x23
  NSString *v12; // x23
  id v13; // x19
  unsigned __int8 v14; // [xsp+1Fh] [xbp-31h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
  if ( -[NSString isEqualToString:](v3, "isEqualToString:", CFSTR("shadow-tls")) )
  {
    v4 = -[DLWServer supportsSelfTLS](self, "supportsSelfTLS");
    objc_release(v3);
    if ( (v4 & 1) == 0 )
      return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(-[DLWServer _backendPluginTlsSettings](self, "_backendPluginTlsSettings")));
  }
  else
  {
    objc_release(v3);
  }
  v14 = 0;
  v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer tlsPeerWithAllowInsecure:](self, "tlsPeerWithAllowInsecure:", &v14));
  if ( -[NSString length](v6, "length") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](self, "peer"));
    if ( -[DLWLogger length](v7, "length") || (v14 & 1) != 0 )
      goto LABEL_18;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    if ( !-[NSString isEqualToString:](v6, "isEqualToString:", v8) )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      v10 = -[NSString maybeIpAddress](v9, "maybeIpAddress");
      objc_release(v9);
      objc_release(v8);
      objc_release(v7);
      if ( (v10 & 1) != 0 || byte_100804E10 != 1 )
        goto LABEL_20;
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        1,
        CFSTR("backend <%@> obfs host is not equal tls peer %@ != %@"),
        v8,
        v11,
        v6);
      objc_release(v11);
    }
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer host](self, "host"));
    objc_release(v6);
    if ( byte_100804E10 != 1
      || (v14 & 1) != 0
      || !-[NSString maybeIpAddress](v12, "maybeIpAddress")
      || byte_100804E10 != 1 )
    {
      v6 = v12;
      goto LABEL_20;
    }
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
    -[DLWLogger log:format:](v7, "log:format:", 1, CFSTR("backend <%@> tls peer is ip address ⚠️ => %@"), v8, v12);
    v6 = v12;
  }
  objc_release(v8);
LABEL_18:
  objc_release(v7);
LABEL_20:
  v13 = objc_retainAutoreleasedReturnValue(
          -[DLWServer tlsSettingsWithPeer:allowInsecure:plugin:](
            self,
            "tlsSettingsWithPeer:allowInsecure:plugin:",
            v6,
            v14,
            0));
  objc_release(v6);
  return objc_autoreleaseReturnValue(v13);
}
