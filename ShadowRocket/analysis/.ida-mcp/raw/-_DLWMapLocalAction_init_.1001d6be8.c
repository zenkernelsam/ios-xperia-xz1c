// -[DLWMapLocalAction init] @ 0x1001d6be8
DLWMapLocalAction *__cdecl -[DLWMapLocalAction init](DLWMapLocalAction *self, SEL a2)
{
  DLWMapLocalAction *v2; // x0
  DLWMapLocalAction *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMapLocalAction;
  v2 = -[DLWMapLocalAction init](&v5, "init");
  v3 = v2;
  if ( v2 )
  {
    -[DLWHTTPRewriteAction setType:](v2, "setType:", 1);
    -[DLWHTTPRewriteAction setActionType:](v3, "setActionType:", 2);
    v3->_statusCode = 200;
  }
  return v3;
}
