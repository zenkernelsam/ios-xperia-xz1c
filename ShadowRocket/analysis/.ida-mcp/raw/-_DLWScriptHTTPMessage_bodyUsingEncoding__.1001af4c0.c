// -[DLWScriptHTTPMessage bodyUsingEncoding:] @ 0x1001af4c0
id __cdecl -[DLWScriptHTTPMessage bodyUsingEncoding:](DLWScriptHTTPMessage *self, SEL a2, unsigned __int64 a3)
{
  id v5; // x21
  NSData *v6; // x20
  void *v7; // x19

  v5 = objc_alloc((Class)&OBJC_CLASS___NSString);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
  v7 = objc_msgSend(v5, "initWithData:encoding:", v6, a3);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}
