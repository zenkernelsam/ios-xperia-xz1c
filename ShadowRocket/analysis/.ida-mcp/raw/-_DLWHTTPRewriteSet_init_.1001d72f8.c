// -[DLWHTTPRewriteSet init] @ 0x1001d72f8
DLWHTTPRewriteSet *__cdecl -[DLWHTTPRewriteSet init](DLWHTTPRewriteSet *self, SEL a2)
{
  DLWHTTPRewriteSet *v2; // x0
  __int64 v3; // x1
  DLWHTTPRewriteSet *v4; // x19
  __int64 v5; // x0
  NSMutableArray *rules; // x8
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWHTTPRewriteSet;
  v2 = -[DLWHTTPRewriteSet init](&v8, "init");
  v4 = v2;
  if ( v2 )
  {
    *(_WORD *)&v2->_requestEnabled = 257;
    v5 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v3);
    rules = v4->_rules;
    v4->_rules = (NSMutableArray *)v5;
    objc_release(rules);
  }
  return v4;
}
