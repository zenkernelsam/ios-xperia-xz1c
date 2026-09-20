// -[DLWHTTPRewriteManager init] @ 0x1001d8544
DLWHTTPRewriteManager *__cdecl -[DLWHTTPRewriteManager init](DLWHTTPRewriteManager *self, SEL a2)
{
  DLWHTTPRewriteManager *v2; // x0
  DLWHTTPRewriteManager *v3; // x19
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTPRewriteManager;
  v2 = -[DLWHTTPRewriteManager init](&v5, "init");
  v3 = v2;
  if ( v2 )
    -[DLWHTTPRewriteManager reset](v2, "reset");
  return v3;
}
