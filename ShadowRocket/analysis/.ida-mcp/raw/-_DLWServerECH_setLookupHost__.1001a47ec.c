// -[DLWServerECH setLookupHost:] @ 0x1001a47ec
void __cdecl -[DLWServerECH setLookupHost:](DLWServerECH *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x21
  NSCharacterSet *v6; // x22
  void *v7; // x20
  NSString *v8; // x0
  NSString *lookupHost; // x8
  NSString *v10; // x0
  NSString *cacheKey; // x8

  v4 = objc_retain(a3);
  v5 = v4;
  if ( self->_needsHost )
  {
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSCharacterSet whitespaceAndNewlineCharacterSet](
             &OBJC_CLASS___NSCharacterSet,
             "whitespaceAndNewlineCharacterSet"));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByTrimmingCharactersInSet:", v6));
    objc_release(v5);
    objc_release(v6);
    if ( objc_msgSend(v7, "length") )
    {
      self->_needsHost = 0;
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "lowercaseString"));
      lookupHost = self->_lookupHost;
      self->_lookupHost = v8;
      objc_release(lookupHost);
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("ech:%@:%@"),
                self->_resolver,
                self->_lookupHost));
      cacheKey = self->_cacheKey;
      self->_cacheKey = v10;
      objc_release(cacheKey);
      self->_mode = 3;
    }
  }
  else
  {
    v7 = v4;
  }
  objc_release(v7);
}
