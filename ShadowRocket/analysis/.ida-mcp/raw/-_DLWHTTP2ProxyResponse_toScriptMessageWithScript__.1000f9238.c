// -[DLWHTTP2ProxyResponse toScriptMessageWithScript:] @ 0x1000f9238
id __cdecl -[DLWHTTP2ProxyResponse toScriptMessageWithScript:](DLWHTTP2ProxyResponse *self, SEL a2, id a3)
{
  id v4; // x21
  __int64 v5; // x1
  void *v6; // x19
  void *v7; // x22
  void *v8; // x22
  NSData *v9; // x21
  NSUInteger v10; // x22
  NSData *v11; // x0
  NSData *v12; // x21
  NSDictionary *v13; // x20

  v4 = objc_retain(a3);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPResponseMessage, v5);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "name"));
  objc_msgSend(v6, "setName:", v7);
  objc_release(v7);
  objc_msgSend(v6, "setStatus:", (unsigned __int16)-[DLWHTTP2ProxyResponse statusCode](self, "statusCode"));
  objc_msgSend(v6, "setRequiresBody:", objc_msgSend(v4, "requiresBody"));
  v8 = objc_msgSend(v4, "binaryBodyMode");
  objc_release(v4);
  objc_msgSend(v6, "setBinaryBodyMode:", v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
  v10 = -[NSData length](v9, "length");
  objc_release(v9);
  if ( v10 )
  {
    if ( (unsigned int)objc_msgSend(v6, "requiresBody") )
      v11 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage unzipBody](self, "unzipBody"));
    else
      v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
    v12 = v11;
    objc_msgSend(v6, "setData:", v11);
    objc_release(v12);
    -[DLWHTTP2ProxyMessage setBody:](self, "setBody:", 0);
  }
  v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage headers](self, "headers"));
  objc_msgSend(v6, "setHeaders:", v13);
  objc_release(v13);
  return objc_autoreleaseReturnValue(v6);
}
