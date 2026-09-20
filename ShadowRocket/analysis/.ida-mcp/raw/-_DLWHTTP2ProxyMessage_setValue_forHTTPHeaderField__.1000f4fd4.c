// -[DLWHTTP2ProxyMessage setValue:forHTTPHeaderField:] @ 0x1000f4fd4
void __cdecl -[DLWHTTP2ProxyMessage setValue:forHTTPHeaderField:](DLWHTTP2ProxyMessage *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void *v7; // x21
  NSMutableDictionary *headers; // x0
  NSMutableArray *rawHeaders; // x0

  v6 = objc_retain(a3);
  if ( a4 )
  {
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(a4, "lowercaseString"));
    headers = self->_headers;
    if ( v6 )
      -[NSMutableDictionary setObject:forKeyedSubscript:](headers, "setObject:forKeyedSubscript:", v6, v7);
    else
      -[NSMutableDictionary removeObjectForKey:](headers, "removeObjectForKey:", v7);
    rawHeaders = self->_rawHeaders;
    self->_rawHeaders = 0;
    objc_release(rawHeaders);
    objc_release(v7);
  }
  objc_release(v6);
}
