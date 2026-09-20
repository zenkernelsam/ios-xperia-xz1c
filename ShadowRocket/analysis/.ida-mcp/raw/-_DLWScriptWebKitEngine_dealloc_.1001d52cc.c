// -[DLWScriptWebKitEngine dealloc] @ 0x1001d52cc
void __cdecl -[DLWScriptWebKitEngine dealloc](DLWScriptWebKitEngine *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  NSString *v5; // x22
  objc_super v6; // [xsp+10h] [xbp-30h] BYREF

  if ( !self->_invalidated )
  {
    -[DLWScriptWebKitEngine invalidate](self, "invalidate");
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine name](self, "name"));
      -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("script webkit <%@> context dealloc => %@"), v4, v5);
      objc_release(v5);
      objc_release(v4);
      objc_release(v3);
    }
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWScriptWebKitEngine;
  -[DLWScriptWebKitEngine dealloc](&v6, "dealloc");
}
