// -[DLWTestStream takeProxyDataWithBytes:length:] @ 0x100054860
unsigned __int64 __cdecl -[DLWTestStream takeProxyDataWithBytes:length:](
        DLWTestStream *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  size_t v4; // x21
  NSUInteger v7; // x0
  NSUInteger v8; // x0
  NSData *pendingData; // x22
  NSData *v10; // x0
  NSData *v11; // x8
  DLWLogger *v12; // x22
  NSString *v13; // x20

  v4 = a4;
  if ( a4 )
  {
    if ( -[NSData length](self->_pendingData, "length") )
    {
      v7 = -[NSData length](self->_pendingData, "length");
      if ( v7 < v4 )
        v4 = v7;
      memcpy(a3, -[NSData bytes](self->_pendingData, "bytes"), v4);
      v8 = -[NSData length](self->_pendingData, "length");
      pendingData = self->_pendingData;
      if ( v4 == v8 )
      {
        self->_pendingData = 0;
        objc_release(pendingData);
        self->_peeked = 1;
      }
      else
      {
        v10 = objc_retainAutoreleasedReturnValue(
                -[NSData subdataWithRange:](
                  pendingData,
                  "subdataWithRange:",
                  v4,
                  (char *)-[NSData length](self->_pendingData, "length") - v4));
        v11 = self->_pendingData;
        self->_pendingData = v10;
        objc_release(v11);
      }
      -[DLWTestStream setPendingRequestWrite:](self, "setPendingRequestWrite:", 1);
    }
    else
    {
      v4 = 0;
    }
  }
  if ( byte_100804E10 == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
    -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("%@ http request => %.*s"), v13, v4, a3);
    objc_release(v13);
    objc_release(v12);
  }
  return v4;
}
