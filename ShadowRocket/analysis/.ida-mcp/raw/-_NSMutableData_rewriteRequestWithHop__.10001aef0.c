// -[NSMutableData rewriteRequestWithHop:] @ 0x10001aef0
void __cdecl -[NSMutableData rewriteRequestWithHop:](NSMutableData *self, SEL a2, bool a3)
{
  __int64 v4; // x1
  void *v5; // x20

  if ( a3 )
  {
    if ( -[NSMutableData length](self, "length") )
    {
      v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPParserContext, v4);
      objc_msgSend(v5, "setOriginalData:", self);
      objc_msgSend(v5, "parseAndModify");
      objc_release(v5);
    }
  }
}
