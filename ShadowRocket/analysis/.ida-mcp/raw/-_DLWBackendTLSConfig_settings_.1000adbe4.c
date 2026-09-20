// -[DLWBackendTLSConfig settings] @ 0x1000adbe4
id __cdecl -[DLWBackendTLSConfig settings](DLWBackendTLSConfig *self, SEL a2)
{
  id v3; // x0
  void *v4; // x20
  CFAbsoluteTime v5; // d0
  id v6; // x21
  DLWDNSContext *v7; // x23
  id v8; // x22
  void *v9; // x23
  void *v10; // x23
  void *v11; // x24
  NSNumber *v12; // x24
  NSDictionary *v13; // x0
  NSDictionary *dict; // x8
  NSDictionary *v15; // x19
  NSDictionary *v16; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKey:](self->_dict, "objectForKey:", CFSTR("GCDAsyncSocketSSLECHConfigTTL")));
  v4 = v3;
  if ( v3 )
  {
    objc_msgSend(v3, "doubleValue");
    if ( v5 < CFAbsoluteTimeGetCurrent() )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKey:](self->_dict, "objectForKey:", CFSTR("GCDAsyncSocketSSLECHLookupKey")));
      v7 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:](v7, "resultForDomain:", v6));
      objc_release(v7);
      if ( v8 )
      {
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "ech"));
        objc_release(v9);
        if ( v9 )
        {
          v10 = -[NSDictionary mutableCopy](self->_dict, "mutableCopy");
          v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "ech"));
          objc_msgSend(v10, "setObject:forKey:", v11, CFSTR("GCDAsyncSocketSSLECHConfig"));
          objc_release(v11);
          objc_msgSend(v8, "expire");
          v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithDouble:](&OBJC_CLASS___NSNumber, "numberWithDouble:"));
          objc_msgSend(v10, "setObject:forKey:", v12, CFSTR("GCDAsyncSocketSSLECHConfigTTL"));
          objc_release(v12);
          v13 = (NSDictionary *)objc_msgSend(v10, "copy");
          dict = self->_dict;
          self->_dict = v13;
          objc_release(dict);
          objc_release(v10);
        }
      }
      objc_release(v8);
      objc_release(v6);
    }
  }
  v15 = self->_dict;
  v16 = objc_retainAutoreleaseReturnValue(v15);
  objc_release(v4);
  return v15;
}
