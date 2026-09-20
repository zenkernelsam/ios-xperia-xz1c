// -[DLWSocksBackend backendHandshake] @ 0x10018d068 size=0xd4
bool __cdecl -[DLWSocksBackend backendHandshake](DLWSocksBackend *self, SEL a2)
{
  unsigned __int8 v3; // w19
  DLWLogger *v4; // x21
  DLWServer *v5; // x20
  NSString *v6; // x22

  v3 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v3 & 1) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v5, "uuid"));
      -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("backend socks5 <%@> handshake ok"), v6);
      objc_release(v6);
      objc_release(v5);
      objc_release(v4);
    }
  }
  else if ( (-[DLWBackend flags](self, "flags") & 2) == 0 )
  {
    -[DLWSocksBackend socksOpen](self, "socksOpen");
  }
  return v3 & 1;
}