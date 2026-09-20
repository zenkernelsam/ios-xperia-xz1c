// -[DLWHTTPBackend backendConnectWithHost:onPort:isConnect:] @ 0x10017c508 size=0x174
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHTTPBackend backendConnectWithHost:onPort:isConnect:](
        DLWHTTPBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL4 v5; // w21
  __int64 v6; // x22
  id v8; // x19
  DLWServer *v9; // x21
  DLWServer *v10; // x22
  NSString *v11; // x23
  __int64 v12; // x2
  DLWServer *v13; // x21
  unsigned int v14; // w22

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  -[DLWBackend setHost:](self, "setHost:", v8);
  -[DLWBackend setPort:](self, "setPort:", v6);
  if ( v5 )
  {
    -[DLWBackend setIsConnect:](self, "setIsConnect:", 1);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    if ( -[DLWServer padding](v9, "padding") )
    {
      -[DLWBackend setIsConnect:](self, "setIsConnect:", 1);
    }
    else
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServer method](v10, "method"));
      if ( -[NSString caseInsensitiveCompare:](v11, "caseInsensitiveCompare:", CFSTR("connect")) )
        v12 = (__int64)objc_msgSend(v8, "maybeIpAddress");
      else
        v12 = 1;
      -[DLWBackend setIsConnect:](self, "setIsConnect:", v12);
      objc_release(v11);
      objc_release(v10);
    }
    objc_release(v9);
  }
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  llhttp_init(&self->parser, 2, &unk_10071D030);
  self->parser.data = self;
  v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v14 = -[DLWServer padding](v13, "padding");
  objc_release(v13);
  if ( v14 )
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x40);
  objc_release(v8);
  return 1;
}