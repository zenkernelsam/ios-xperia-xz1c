// -[DLWTUICBackend backendConnectWithHost:onPort:isConnect:] @ 0x1000c2984 size=0x154
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWTUICBackend backendConnectWithHost:onPort:isConnect:](
        DLWTUICBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  DLWServer *v8; // x20
  NSString *v9; // x21
  unsigned int v10; // w22
  DLWServer *v11; // x20
  NSString *v12; // x21
  unsigned __int8 v13; // w8
  int version; // w9
  unsigned int v15; // w8
  unsigned int v16; // w8

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v8, "type"));
  v10 = -[NSString isEqualToString:](v9, "isEqualToString:", CFSTR("Juicity"));
  objc_release(v9);
  objc_release(v8);
  if ( v10 )
  {
    self->version = 0;
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v11, "user"));
    if ( (void *)-[NSString length](v12, "length") == (void *)36 )
      v13 = 5;
    else
      v13 = 4;
    self->version = v13;
    objc_release(v12);
    objc_release(v11);
    if ( -[DLWBackend isDatagram](self, "isDatagram") )
    {
      version = self->version;
      do
        v15 = __ldxr((unsigned int *)&dword_1008015B8);
      while ( __stxr(v15 + 1, (unsigned int *)&dword_1008015B8) );
      v16 = v15 + 1;
      if ( version == 4 )
        self->spec.v4.assoc_id = v16;
      else
        self->spec.v5.assoc_id = v16;
    }
  }
  return 1;
}