// -[DLWScriptHTTPMessage rawBody] @ 0x1001aeae8
id __cdecl -[DLWScriptHTTPMessage rawBody](DLWScriptHTTPMessage *self, SEL a2)
{
  DLWScriptEngine *v3; // x20
  NSData *v4; // x21
  void *v5; // x19

  if ( -[DLWScriptHTTPMessage requiresBody](self, "requiresBody") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uint8ArrayWithData:](v3, "uint8ArrayWithData:", v4));
    objc_release(v4);
    objc_release(v3);
  }
  else
  {
    v5 = 0;
  }
  return objc_autoreleaseReturnValue(v5);
}
