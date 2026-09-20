// -[DLWTcpStream parseResponseWithData:] @ 0x1001825f8
id __cdecl -[DLWTcpStream parseResponseWithData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPParser *v5; // x21
  unsigned int v6; // w22
  DLWHTTPParser *v7; // x21
  void *v8; // x0
  void *v9; // x21
  DLWHTTPParser *v10; // x22
  void *v11; // x23
  unsigned int v12; // w0

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  v6 = -[DLWHTTPParser type](v5, "type");
  objc_release(v5);
  if ( v6 == 1 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFEF);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
    -[DLWHTTPParser setType:](v7, "setType:", 2);
    objc_release(v7);
  }
  v8 = objc_msgSend(v4, "length");
  if ( v8 )
  {
    v9 = v8;
    if ( (-[DLWBaseStream flags](self, "flags") & 0x10) == 0 && (-[DLWBaseStream flags](self, "flags") & 0x11800) != 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
      v11 = -[DLWHTTPParser parseData:](v10, "parseData:", v4);
      objc_release(v10);
      v12 = -[DLWBaseStream flags](self, "flags");
      if ( v11 == v9 )
      {
        if ( (v12 & 8) != 0 )
          -[DLWTcpStream updateRequestInfo](self, "updateRequestInfo");
      }
      else
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", v12 | 0x10);
      }
    }
  }
  return objc_autoreleaseReturnValue(v4);
}
