// -[DLWScriptWebKitEngine invalidate] @ 0x1001d53c0
void __cdecl -[DLWScriptWebKitEngine invalidate](DLWScriptWebKitEngine *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  NSString *v5; // x22
  id v6; // x20
  NSString *v7; // x19

  if ( !self->_invalidated )
  {
    self->_invalidated = 1;
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine name](self, "name"));
      -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script webkit <%@> context recycle => %@"), v4, v5);
      objc_release(v5);
      objc_release(v4);
      objc_release(v3);
    }
    v6 = objc_retainAutoreleasedReturnValue(+[DLWWebKitRuntimePool sharedPool](&OBJC_CLASS___DLWWebKitRuntimePool, "sharedPool"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
    objc_msgSend(v6, "releaseRuntimeWithUUID:", v7);
    objc_release(v7);
    objc_release(v6);
  }
}
