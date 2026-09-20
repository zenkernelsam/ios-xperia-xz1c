// -[DLWHTTPRewriteRule initWithPattern:error:] @ 0x1001d77c0
DLWHTTPRewriteRule *__cdecl -[DLWHTTPRewriteRule initWithPattern:error:](
        DLWHTTPRewriteRule *self,
        SEL a2,
        id a3,
        id *a4)
{
  id v6; // x19
  DLWHTTPRewriteRule *v7; // x20
  NSRegularExpression *v8; // x0
  NSRegularExpression *regex; // x8
  __int64 v10; // x1
  __int64 v11; // x0
  NSMutableArray *requestActions; // x8
  __int64 v13; // x1
  __int64 v14; // x0
  NSMutableArray *responseActions; // x8
  DLWHTTPRewriteRule *v16; // x21
  objc_super v18; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWHTTPRewriteRule;
  v7 = -[DLWHTTPRewriteRule init](&v18, "init");
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSRegularExpression regularExpressionWithPattern:options:error:](
             &OBJC_CLASS___NSRegularExpression,
             "regularExpressionWithPattern:options:error:",
             v6,
             1,
             a4));
    regex = v7->_regex;
    v7->_regex = v8;
    objc_release(regex);
    if ( !v7->_regex )
    {
      v16 = 0;
      goto LABEL_6;
    }
    v11 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v10);
    requestActions = v7->_requestActions;
    v7->_requestActions = (NSMutableArray *)v11;
    objc_release(requestActions);
    v14 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v13);
    responseActions = v7->_responseActions;
    v7->_responseActions = (NSMutableArray *)v14;
    objc_release(responseActions);
  }
  v16 = objc_retain(v7);
LABEL_6:
  objc_release(v6);
  objc_release(v7);
  return v16;
}
