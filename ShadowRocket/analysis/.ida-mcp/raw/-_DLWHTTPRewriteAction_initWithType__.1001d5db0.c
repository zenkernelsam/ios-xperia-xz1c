// -[DLWHTTPRewriteAction initWithType:] @ 0x1001d5db0
DLWHTTPRewriteAction *__cdecl -[DLWHTTPRewriteAction initWithType:](
        DLWHTTPRewriteAction *self,
        SEL a2,
        signed __int64 a3)
{
  DLWHTTPRewriteAction *result; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWHTTPRewriteAction;
  result = -[DLWHTTPRewriteAction init](&v5, "init");
  if ( result )
    result->_type = a3;
  return result;
}
