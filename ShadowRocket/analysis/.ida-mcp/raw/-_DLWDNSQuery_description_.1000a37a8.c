// -[DLWDNSQuery description] @ 0x1000a37a8
id __cdecl -[DLWDNSQuery description](DLWDNSQuery *self, SEL a2)
{
  __int64 v3; // x21
  NSString *v4; // x0
  NSString *v5; // x19
  NSString *v6; // x20
  NSData *v7; // x22

  v3 = -[DLWDNSQuery queryId](self, "queryId");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
  v5 = v4;
  if ( v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%hu#%@"), v3, v4));
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
    v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%hu#%@"), v3, v7));
    objc_release(v7);
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
