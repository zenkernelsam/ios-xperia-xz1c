// -[DLWURLProtocol handleResponseHeader] @ 0x1000ca6c8
void __cdecl -[DLWURLProtocol handleResponseHeader](DLWURLProtocol *self, SEL a2)
{
  id v3; // x20
  void *v4; // x21
  void *v5; // x22
  void *v6; // x20
  NSString *location; // x21
  void *v8; // x23
  void *v9; // x24
  NSURL *v10; // x21
  void *v11; // x23
  void *v12; // x22
  NSString *v13; // x23
  void *v14; // x24
  void *v15; // x25
  void *v16; // x26
  unsigned __int8 v17; // w27
  void *v18; // x23
  void *v19; // x24
  unsigned __int8 v20; // w25
  void *v21; // x23

  -[NSMutableDictionary removeObjectForKey:](self->_headerFields, "removeObjectForKey:", CFSTR("Transfer-Encoding"));
  v3 = objc_alloc((Class)&OBJC_CLASS___NSHTTPURLResponse);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "URL"));
  v6 = objc_msgSend(
         v3,
         "initWithURL:statusCode:HTTPVersion:headerFields:",
         v5,
         self->_statusCode,
         self->_version,
         self->_headerFields);
  objc_release(v5);
  objc_release(v4);
  location = self->_location;
  if ( location )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
    v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "URL"));
    v10 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:relativeToURL:](&OBJC_CLASS___NSURL, "URLWithString:relativeToURL:", location, v9));
    objc_release(v9);
    objc_release(v8);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
      v12 = objc_msgSend(v11, "mutableCopy");
      objc_release(v11);
      objc_msgSend(v12, "setURL:", v10);
      v13 = objc_retainAutoreleasedReturnValue(-[NSURL host](v10, "host"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol request](self, "request"));
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "URL"));
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "host"));
      v17 = -[NSString isEqualToString:](v13, "isEqualToString:", v16);
      objc_release(v16);
      objc_release(v15);
      objc_release(v14);
      objc_release(v13);
      if ( (v17 & 1) == 0 )
        +[NSURLProtocol removePropertyForKey:inRequest:](
          &OBJC_CLASS___NSURLProtocol,
          "removePropertyForKey:inRequest:",
          CFSTR("kDLWURLProtocolResolvedIPKey"),
          v12);
      +[NSURLProtocol removePropertyForKey:inRequest:](
        &OBJC_CLASS___NSURLProtocol,
        "removePropertyForKey:inRequest:",
        CFSTR("kDLWURLProtocolHandledKey"),
        v12);
      if ( (unsigned __int64)(self->_statusCode - 301) <= 2 )
      {
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "HTTPMethod"));
        if ( (unsigned int)objc_msgSend(v18, "isEqualToString:", CFSTR("GET")) )
        {
          objc_release(v18);
        }
        else
        {
          v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "HTTPMethod"));
          v20 = (unsigned __int8)objc_msgSend(v19, "isEqualToString:", CFSTR("HEAD"));
          objc_release(v19);
          objc_release(v18);
          if ( (v20 & 1) == 0 )
          {
            objc_msgSend(v12, "setHTTPMethod:", CFSTR("GET"));
            objc_msgSend(v12, "setHTTPBody:", 0);
            objc_msgSend(v12, "setHTTPBodyStream:", 0);
          }
        }
      }
      self->_isRedirecting = 1;
      v21 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol client](self, "client"));
      objc_msgSend(v21, "URLProtocol:wasRedirectedToRequest:redirectResponse:", self, v12, v6);
      objc_release(v21);
      -[DLWURLProtocol stopLoading](self, "stopLoading");
      objc_release(v12);
      goto LABEL_13;
    }
  }
  if ( !self->_isRedirecting )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWURLProtocol client](self, "client"));
    -[NSURL URLProtocol:didReceiveResponse:cacheStoragePolicy:](
      v10,
      "URLProtocol:didReceiveResponse:cacheStoragePolicy:",
      self,
      v6,
      2);
LABEL_13:
    objc_release(v10);
  }
  objc_release(v6);
}
