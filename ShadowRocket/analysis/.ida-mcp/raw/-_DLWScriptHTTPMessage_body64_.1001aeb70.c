// -[DLWScriptHTTPMessage body64] @ 0x1001aeb70
NSString *__cdecl -[DLWScriptHTTPMessage body64](DLWScriptHTTPMessage *self, SEL a2)
{
  NSData *v3; // x20
  NSString *v4; // x19

  if ( -[DLWScriptHTTPMessage requiresBody](self, "requiresBody") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
    v4 = objc_retainAutoreleasedReturnValue(-[NSData base64EncodedStringWithOptions:](v3, "base64EncodedStringWithOptions:", 4));
    objc_release(v3);
  }
  else
  {
    v4 = 0;
  }
  return objc_autoreleaseReturnValue(v4);
}
