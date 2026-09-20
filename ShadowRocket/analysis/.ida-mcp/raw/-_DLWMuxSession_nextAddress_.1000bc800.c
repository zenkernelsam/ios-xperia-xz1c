// -[DLWMuxSession nextAddress] @ 0x1000bc800 size=0x198
id __cdecl -[DLWMuxSession nextAddress](DLWMuxSession *self, SEL a2)
{
  _WORD *v3; // x20
  DLWLogger *v4; // x20
  NSString *v5; // x21
  DLWServer *v6; // x21
  unsigned int v7; // w22
  DLWServer *v8; // x22
  void *v9; // x21
  DLWLogger *v10; // x22
  NSString *v11; // x23
  int v12; // w8

  v3 = -[NSMutableData mutableBytes](self->_address, "mutableBytes");
  if ( *((_BYTE *)v3 + 1) == 2 && -[NSMutableData length](self->_address, "length") >= 0x11 )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("mux session <%@> next port skip ip4p"), v5);
      objc_release(v5);
      objc_release(v4);
    }
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v7 = -[DLWServer hasMultiPort](v6, "hasMultiPort");
    objc_release(v6);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
      v9 = (void *)-[DLWServer finalPort](v8, "finalPort");
      objc_release(v8);
      if ( byte_100804E10 == 1 )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("mux session <%@> next port => %hu"), v11, v9);
        objc_release(v11);
        objc_release(v10);
      }
      v12 = *((unsigned __int8 *)v3 + 1);
      if ( v12 == 30 || v12 == 2 )
        v3[1] = __rev16((unsigned int)v9);
    }
  }
  return objc_retainAutoreleaseReturnValue(self->_address);
}