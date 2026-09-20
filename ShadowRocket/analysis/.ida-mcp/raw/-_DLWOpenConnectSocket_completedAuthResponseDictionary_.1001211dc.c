// -[DLWOpenConnectSocket completedAuthResponseDictionary] @ 0x1001211dc
id __cdecl -[DLWOpenConnectSocket completedAuthResponseDictionary](DLWOpenConnectSocket *self, SEL a2)
{
  DLWHTTPMessage *v3; // x20
  unsigned int v4; // w21
  DLWHTTPMessage *v5; // x20
  void *v6; // x21
  DLWOpenConnectXMLParser *v7; // x20
  DLWHTTPMessage *v8; // x21
  NSData *v9; // x22
  id v10; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v4 = -[DLWHTTPMessage isComplete](v3, "isComplete");
  objc_release(v3);
  if ( v4 )
  {
    -[DLWOpenConnectSocket updateAuthCookiesFromResponse](self, "updateAuthCookiesFromResponse");
    v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
    v6 = -[DLWHTTPMessage statusCode](v5, "statusCode");
    objc_release(v5);
    if ( v6 == (void *)200 )
    {
      v7 = objc_alloc_init(&OBJC_CLASS___DLWOpenConnectXMLParser);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage body](v8, "body"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectXMLParser parseData:](v7, "parseData:", v9));
      objc_release(v9);
    }
    else
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
      v8 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("http error: %ld"),
               -[DLWOpenConnectXMLParser statusCode](v7, "statusCode")));
      -[DLWOpenConnectSocket closeWithReason:](self, "closeWithReason:", v8);
      v10 = 0;
    }
    objc_release(v8);
    objc_release(v7);
  }
  else
  {
    v10 = 0;
  }
  return objc_autoreleaseReturnValue(v10);
}
