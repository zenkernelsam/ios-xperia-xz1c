// -[DLWScriptHTTPMessage bodyUsingCharset:] @ 0x1001af52c
id __cdecl -[DLWScriptHTTPMessage bodyUsingCharset:](DLWScriptHTTPMessage *self, SEL a2, id a3)
{
  const __CFString *v4; // x0
  __CFString *v5; // x19
  CFStringEncoding v6; // w0
  unsigned __int64 v7; // x21
  id v8; // x22
  NSData *v9; // x20
  void *v10; // x21

  v4 = (const __CFString *)objc_retain(a3);
  v5 = (__CFString *)v4;
  if ( !v4 || (v6 = CFStringConvertIANACharSetNameToEncoding(v4), v6 == -1) )
    v7 = 4;
  else
    v7 = CFStringConvertEncodingToNSStringEncoding(v6);
  v8 = objc_alloc((Class)&OBJC_CLASS___NSString);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
  v10 = objc_msgSend(v8, "initWithData:encoding:", v9, v7);
  objc_release(v9);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v10);
}
