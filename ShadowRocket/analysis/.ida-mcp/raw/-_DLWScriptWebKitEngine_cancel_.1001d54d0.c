// -[DLWScriptWebKitEngine cancel] @ 0x1001d54d0
void __cdecl -[DLWScriptWebKitEngine cancel](DLWScriptWebKitEngine *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  NSString *v5; // x22

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine name](self, "name"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script webkit <%@> context cancel => %@"), v4, v5);
    objc_release(v5);
    objc_release(v4);
    objc_release(v3);
  }
  -[DLWScriptWebKitEngine invalidate](self, "invalidate");
}
