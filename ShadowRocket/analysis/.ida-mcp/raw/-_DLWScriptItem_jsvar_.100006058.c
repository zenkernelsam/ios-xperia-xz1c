// -[DLWScriptItem jsvar] @ 0x100006058
NSString *__cdecl -[DLWScriptItem jsvar](DLWScriptItem *self, SEL a2)
{
  NSString *jsvar; // x0
  id v4; // x20
  unsigned int v5; // w21
  NSString *v6; // x0
  NSString *v7; // x20
  NSString *v8; // x0
  NSString *v9; // x8
  unsigned int v10; // w21
  NSString *v11; // x0

  jsvar = self->_jsvar;
  if ( !jsvar )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem type](self, "type"));
    v5 = (unsigned int)objc_msgSend(v4, "hasPrefix:", CFSTR("http-"));
    objc_release(v4);
    v6 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWScriptItem type](self, "type"));
    v7 = v6;
    if ( v5 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v6, "substringFromIndex:", 5));
      v9 = self->_jsvar;
      self->_jsvar = v8;
      objc_release(v9);
    }
    else
    {
      v10 = -[NSString hasPrefix:](v6, "hasPrefix:", CFSTR("rule"));
      objc_release(v7);
      if ( v10 )
      {
        v7 = self->_jsvar;
        self->_jsvar = (NSString *)CFSTR("request");
      }
      else
      {
        v11 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWScriptItem type](self, "type"));
        v7 = self->_jsvar;
        self->_jsvar = v11;
      }
    }
    objc_release(v7);
    jsvar = self->_jsvar;
  }
  return objc_autoreleaseReturnValue(objc_retain(jsvar));
}
