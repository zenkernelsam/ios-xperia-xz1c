// -[DLWHTTP2ProxyRequest toScriptMessageWithScript:] @ 0x1000f8cb0
id __cdecl -[DLWHTTP2ProxyRequest toScriptMessageWithScript:](DLWHTTP2ProxyRequest *self, SEL a2, id a3)
{
  id v4; // x19
  NSString *v5; // x22
  NSString *v6; // x0
  NSString *v7; // x23
  const __CFString *v8; // x3
  DLWHTTPRequestMessage *v9; // x21
  void *v10; // x22
  NSData *v11; // x22
  NSUInteger v12; // x23
  NSData *v13; // x0
  NSData *v14; // x22
  NSDictionary *v15; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest fullURL](self, "fullURL"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest method](self, "method"));
  v7 = v6;
  if ( v6 )
    v8 = (const __CFString *)v6;
  else
    v8 = CFSTR("GET");
  v9 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTPRequestMessage messageWithUrlString:method:](
           &OBJC_CLASS___DLWHTTPRequestMessage,
           "messageWithUrlString:method:",
           v5,
           v8));
  objc_release(v7);
  objc_release(v5);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
  -[DLWScriptMessage setName:](v9, "setName:", v10);
  objc_release(v10);
  if ( (unsigned int)objc_msgSend(v4, "isHTTPRequest") )
  {
    -[DLWScriptHTTPMessage setRequiresBody:](v9, "setRequiresBody:", objc_msgSend(v4, "requiresBody"));
    -[DLWScriptHTTPMessage setBinaryBodyMode:](v9, "setBinaryBodyMode:", objc_msgSend(v4, "binaryBodyMode"));
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
  v12 = -[NSData length](v11, "length");
  objc_release(v11);
  if ( v12 )
  {
    if ( -[DLWScriptHTTPMessage requiresBody](v9, "requiresBody") )
      v13 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage unzipBody](self, "unzipBody"));
    else
      v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
    v14 = v13;
    -[DLWScriptHTTPMessage setData:](v9, "setData:", v13);
    objc_release(v14);
    -[DLWHTTP2ProxyMessage setBody:](self, "setBody:", 0);
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage headers](self, "headers"));
  -[DLWScriptHTTPMessage setHeaders:](v9, "setHeaders:", v15);
  objc_release(v15);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v9);
}
