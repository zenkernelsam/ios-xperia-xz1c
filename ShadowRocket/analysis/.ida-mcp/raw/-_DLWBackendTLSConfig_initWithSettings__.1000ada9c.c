// -[DLWBackendTLSConfig initWithSettings:] @ 0x1000ada9c
DLWBackendTLSConfig *__cdecl -[DLWBackendTLSConfig initWithSettings:](DLWBackendTLSConfig *self, SEL a2, id a3)
{
  id v4; // x19
  DLWBackendTLSConfig *v5; // x20
  NSDictionary *v6; // x0
  NSDictionary *dict; // x8
  objc_super v9; // [xsp+0h] [xbp-20h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWBackendTLSConfig;
  v5 = -[DLWBackendTLSConfig init](&v9, "init");
  if ( v5 )
  {
    v6 = (NSDictionary *)objc_msgSend(v4, "copy");
    dict = v5->_dict;
    v5->_dict = v6;
    objc_release(dict);
  }
  objc_release(v4);
  return v5;
}
