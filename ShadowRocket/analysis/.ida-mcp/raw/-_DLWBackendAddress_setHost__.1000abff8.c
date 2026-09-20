// -[DLWBackendAddress setHost:] @ 0x1000abff8
void __cdecl -[DLWBackendAddress setHost:](DLWBackendAddress *self, SEL a2, id a3)
{
  NSString *v4; // x0
  NSString *v5; // x20
  NSString *v6; // x0
  NSString *host; // x8

  v4 = (NSString *)objc_retain(a3);
  v5 = v4;
  if ( self->_host != v4 && !-[NSString isEqualToString:](v4, "isEqualToString:") )
  {
    v6 = (NSString *)-[NSString copy](v5, "copy");
    host = self->_host;
    self->_host = v6;
    objc_release(host);
    if ( self->_address )
      -[DLWBackendAddress parse](self, "parse");
  }
  objc_release(v5);
}
