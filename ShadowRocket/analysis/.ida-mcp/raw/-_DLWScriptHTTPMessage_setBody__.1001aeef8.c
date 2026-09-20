// -[DLWScriptHTTPMessage setBody:] @ 0x1001aeef8
void __cdecl -[DLWScriptHTTPMessage setBody:](DLWScriptHTTPMessage *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  DLWScriptEngine *v6; // x0
  DLWScriptEngine *v7; // x21
  DLWScriptEngine *v8; // x22
  unsigned __int8 v9; // w23
  JSManagedValue *v10; // x0
  JSManagedValue *bodyObject; // x8

  v4 = objc_retain(a3);
  if ( -[DLWScriptHTTPMessage requiresBody](self, "requiresBody")
    || (v5 = objc_opt_class(&OBJC_CLASS___DLWScriptHTTPMessage), (objc_opt_isKindOfClass(self, v5) & 1) != 0) )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
    if ( v6 )
    {
      v7 = v6;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
      v9 = -[DLWScriptEngine isWebView](v8, "isWebView");
      objc_release(v8);
      objc_release(v7);
      if ( (v9 & 1) == 0 )
      {
        v10 = objc_retainAutoreleasedReturnValue(
                +[JSManagedValue managedValueWithValue:andOwner:](
                  &OBJC_CLASS___JSManagedValue,
                  "managedValueWithValue:andOwner:",
                  v4,
                  self));
        bodyObject = self->bodyObject;
        self->bodyObject = v10;
        objc_release(bodyObject);
      }
    }
    -[DLWScriptHTTPMessage setData:](self, "setData:", 0);
  }
  objc_release(v4);
}
