// -[NSData replaceRequestWithHop:] @ 0x10001b014
id __cdecl -[NSData replaceRequestWithHop:](NSData *self, SEL a2, bool a3)
{
  __int64 v4; // x1
  void *v5; // x20
  NSData *v6; // x19

  if ( a3 && -[NSData length](self, "length") )
  {
    v5 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPParserContext, v4);
    objc_msgSend(v5, "setOriginalData:", self);
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "parseAndCopy"));
    objc_release(v5);
  }
  else
  {
    v6 = objc_retain(self);
  }
  return objc_autoreleaseReturnValue(v6);
}
