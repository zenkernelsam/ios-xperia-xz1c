// -[NSData replaceRequestWithHost:path:hop:] @ 0x10001af48
id __cdecl -[NSData replaceRequestWithHost:path:hop:](NSData *self, SEL a2, id a3, id a4, bool a5)
{
  id v8; // x19
  id v9; // x20
  __int64 v10; // x1
  NSData *v11; // x21
  void *v12; // x22

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( -[NSData length](self, "length") && (v8 || v9 || a5) )
  {
    v12 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPParserContext, v10);
    objc_msgSend(v12, "setOriginalData:", self);
    objc_msgSend(v12, "setHost:", v8);
    objc_msgSend(v12, "setUrl:", v9);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "parseAndCopy"));
    objc_release(v12);
  }
  else
  {
    v11 = objc_retain(self);
  }
  objc_release(v9);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v11);
}
