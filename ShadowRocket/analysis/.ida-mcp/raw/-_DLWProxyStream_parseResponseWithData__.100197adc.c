// -[DLWProxyStream parseResponseWithData:] @ 0x100197adc
id __cdecl -[DLWProxyStream parseResponseWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x20
  DLWHTTPParser *v5; // x21
  unsigned int v6; // w22
  DLWHTTPParser *v7; // x21
  void *v8; // x0
  void *v9; // x21
  DLWHTTPParser *v10; // x22
  void *v11; // x23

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
    if ( (-[DLWBaseStream flags](self, "flags") & 0x1800) != 0 && (-[DLWBaseStream flags](self, "flags") & 0x10) == 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
      v11 = -[DLWHTTPParser parseData:](v10, "parseData:", v4);
      objc_release(v10);
      if ( v11 != v9 )
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x10);
    }
  }
  return objc_autoreleaseReturnValue(v4);
}
