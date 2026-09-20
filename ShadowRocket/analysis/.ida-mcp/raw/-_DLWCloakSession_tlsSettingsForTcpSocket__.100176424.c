// -[DLWCloakSession tlsSettingsForTcpSocket:] @ 0x100176424 size=0x330
id __cdecl -[DLWCloakSession tlsSettingsForTcpSocket:](DLWCloakSession *self, SEL a2, id a3)
{
  DLWCloakObfs *v4; // x19
  unsigned int v5; // w21
  DLWServer *v6; // x21
  NSDictionary *v7; // x22
  NSString *v8; // x19
  DLWServer *v9; // x22
  NSDictionary *v10; // x23
  NSString *v11; // x21
  DLWServer *v13; // x22
  NSString *v14; // x23
  NSUInteger v15; // x19
  DLWServer *v16; // x0
  DLWServer *v17; // x24
  NSString *v18; // x0
  NSNumber *v19; // x21
  NSDictionary *v20; // x20
  DLWServer *v21; // x22
  NSString *v22; // x23
  NSNumber *v23; // x24
  _QWORD v24[2]; // [xsp+8h] [xbp-88h] BYREF
  _QWORD v25[2]; // [xsp+18h] [xbp-78h] BYREF
  _QWORD v26[3]; // [xsp+28h] [xbp-68h] BYREF
  _QWORD v27[3]; // [xsp+40h] [xbp-50h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession obfs](self, "obfs", a3));
  v5 = -[DLWCloakObfs hasTLSLayer](v4, "hasTLSLayer");
  objc_release(v4);
  if ( !v5 )
    return objc_autoreleaseReturnValue(0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v6, "pluginParam"));
  v8 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v7, "objectForKeyedSubscript:", CFSTR("peer")));
  objc_release(v7);
  objc_release(v6);
  if ( !-[NSString length](v8, "length") )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v9, "pluginParam"));
    v11 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", CFSTR("address")));
    objc_release(v8);
    objc_release(v10);
    objc_release(v9);
    if ( -[NSString length](v11, "length") )
    {
      v8 = v11;
    }
    else
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v13, "peer"));
      v15 = -[NSString length](v14, "length");
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v17 = v16;
      if ( v15 )
        v18 = objc_retainAutoreleasedReturnValue(-[DLWServer peer](v16, "peer"));
      else
        v18 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v16, "host"));
      v8 = v18;
      objc_release(v11);
      objc_release(v17);
      objc_release(v14);
      objc_release(v13);
    }
  }
  if ( -[NSString caseInsensitiveCompare:](v8, "caseInsensitiveCompare:", CFSTR("off")) )
  {
    v24[0] = kCFStreamSSLPeerName;
    v24[1] = CFSTR("GCDAsyncSocketSSLAllowInsecure");
    v25[0] = v8;
    v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
    v25[1] = v19;
    v20 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v25,
              v24,
              2));
  }
  else
  {
    v26[0] = CFSTR("GCDAsyncSocketSSLAllowInsecure");
    v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
    v27[0] = v19;
    v26[1] = kCFStreamSSLPeerName;
    v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v21, "host"));
    v27[1] = v22;
    v26[2] = CFSTR("GCDAsyncSocketSSLPeerNameOff");
    v23 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v27[2] = v23;
    v20 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v27,
              v26,
              3));
    objc_release(v23);
    objc_release(v22);
    objc_release(v21);
  }
  objc_release(v19);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v20);
}