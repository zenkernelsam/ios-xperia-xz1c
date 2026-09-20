// -[DLWScriptHTTPMessage setBody64:] @ 0x1001af3b8
void __cdecl -[DLWScriptHTTPMessage setBody64:](DLWScriptHTTPMessage *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  NSData *v6; // x21
  JSManagedValue *bodyObject; // x0

  v4 = objc_retain(a3);
  if ( v4 )
  {
    if ( -[DLWScriptHTTPMessage requiresBody](self, "requiresBody")
      || (v5 = objc_opt_class(&OBJC_CLASS___DLWScriptHTTPMessage), (objc_opt_isKindOfClass(self, v5) & 1) != 0) )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBase64String:](&OBJC_CLASS___NSData, "dataWithBase64String:", v4));
      -[DLWScriptHTTPMessage setData:](self, "setData:", v6);
      objc_release(v6);
      bodyObject = self->bodyObject;
      self->bodyObject = 0;
      objc_release(bodyObject);
    }
  }
  objc_release(v4);
}
