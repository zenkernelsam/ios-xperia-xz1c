// -[NSMutableData rewriteRequestWithHost:path:hop:] @ 0x10001ae48
void __cdecl -[NSMutableData rewriteRequestWithHost:path:hop:](NSMutableData *self, SEL a2, id a3, id a4, bool a5)
{
  _BOOL4 v5; // w22
  id v8; // x19
  id v9; // x20
  __int64 v10; // x1
  void *v11; // x22

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( -[NSMutableData length](self, "length") && (v8 || v9 || v5) )
  {
    v11 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPParserContext, v10);
    objc_msgSend(v11, "setOriginalData:", self);
    objc_msgSend(v11, "setHost:", v8);
    objc_msgSend(v11, "setUrl:", v9);
    objc_msgSend(v11, "parseAndModify");
    objc_release(v11);
  }
  objc_release(v9);
  objc_release(v8);
}
