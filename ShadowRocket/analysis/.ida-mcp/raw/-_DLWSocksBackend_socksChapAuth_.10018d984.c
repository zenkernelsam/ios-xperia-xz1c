// -[DLWSocksBackend socksChapAuth] @ 0x10018d984 size=0xf0
void __cdecl -[DLWSocksBackend socksChapAuth](DLWSocksBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x21
  const char *v5; // x22
  NSMutableData *v6; // x23
  _WORD *v7; // x0
  DLWBackendDelegate *v8; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v3, "user"));
  v5 = -[NSString UTF8String](objc_retainAutorelease(v4), "UTF8String");
  objc_release(v4);
  objc_release(v3);
  LOBYTE(v3) = strlen(v5);
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", (unsigned __int8)v3 + 7LL));
  v7 = -[NSMutableData mutableBytes](objc_retainAutorelease(v6), "mutableBytes");
  *(_DWORD *)v7 = 17891841;
  v7[2] = 645;
  *((_BYTE *)v7 + 6) = (_BYTE)v3;
  memcpy((char *)v7 + 7, v5, (unsigned __int8)v3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  -[DLWBackendDelegate writeProxyWithData:startWriting:](v8, "writeProxyWithData:startWriting:", v6, 0);
  objc_release(v8);
  objc_release(v6);
}