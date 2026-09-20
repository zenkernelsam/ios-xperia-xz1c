// -[DLWXHTTP2Socket initWithSession:] @ 0x1000bdb40 size=0x6c
DLWXHTTP2Socket *__cdecl -[DLWXHTTP2Socket initWithSession:](DLWXHTTP2Socket *self, SEL a2, id a3)
{
  __int64 v3; // x1
  DLWXHTTP2Socket *v4; // x19
  void *v5; // x20
  objc_super v7; // [xsp+0h] [xbp-20h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWXHTTP2Socket;
  v4 = -[DLWXHTTPSocket initWithSession:](&v7, "initWithSession:", a3);
  if ( v4 )
  {
    v5 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v3);
    -[DLWXHTTP2Socket setMap:](v4, "setMap:", v5);
    objc_release(v5);
  }
  return v4;
}