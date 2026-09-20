// -[DLWScriptJSCEngine dealloc] @ 0x1001037d8
void __cdecl -[DLWScriptJSCEngine dealloc](DLWScriptJSCEngine *self, SEL a2)
{
  JSContext *v3; // x20
  JSContext *context; // x0
  NSObject *v5; // x21
  JSContext *v6; // x20
  DLWLogger *v7; // x20
  NSString *v8; // x21
  NSString *v9; // x22
  objc_super v10; // [xsp+18h] [xbp-58h] BYREF
  _QWORD block[4]; // [xsp+28h] [xbp-48h] BYREF
  id v12; // [xsp+48h] [xbp-28h]

  if ( self->_context && !+[DLWScriptItem isOnScriptQueue](&OBJC_CLASS___DLWScriptItem, "isOnScriptQueue") )
  {
    v3 = objc_retain(self->_context);
    context = self->_context;
    self->_context = 0;
    objc_release(context);
    v5 = (NSObject *)objc_retainAutoreleasedReturnValue(+[DLWScriptItem scriptQueue](&OBJC_CLASS___DLWScriptItem, "scriptQueue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10010395C;
    block[3] = &unk_100718448;
    v12 = v3;
    v6 = objc_retain(v3);
    dispatch_async(v5, block);
    objc_release(v5);
    objc_release(v12);
    objc_release(v6);
  }
  else
  {
    -[DLWScriptJSCEngine invalidate](self, "invalidate");
  }
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uuid](self, "uuid"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine name](self, "name"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("script <%@> context dealloc => %@"), v8, v9);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
  }
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWScriptJSCEngine;
  -[DLWScriptJSCEngine dealloc](&v10, "dealloc");
}
