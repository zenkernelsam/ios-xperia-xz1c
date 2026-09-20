// -[DLWScriptHTTPMessage headers] @ 0x1001ae8ec
id __cdecl -[DLWScriptHTTPMessage headers](DLWScriptHTTPMessage *self, SEL a2)
{
  DLWScriptEngine *v3; // x0
  DLWScriptEngine *v4; // x20
  DLWScriptEngine *v5; // x21
  unsigned int v6; // w22
  NSDictionary *v7; // x0
  JSValue *v8; // x0
  JSManagedValue *headersValue; // x0
  DLWScriptEngine *v10; // x20
  void *v11; // x21
  JSManagedValue *v12; // x0
  JSManagedValue *v13; // x8
  NSDictionary *headersObject; // x0

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
  if ( v3
    && (v4 = v3,
        v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine")),
        v6 = -[DLWScriptEngine isWebView](v5, "isWebView"),
        objc_release(v5),
        objc_release(v4),
        !v6) )
  {
    headersValue = self->headersValue;
    if ( !headersValue )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine valueWithObject:](v10, "valueWithObject:", self->headersObject));
      objc_release(v10);
      v12 = objc_retainAutoreleasedReturnValue(
              +[JSManagedValue managedValueWithValue:andOwner:](
                &OBJC_CLASS___JSManagedValue,
                "managedValueWithValue:andOwner:",
                v11,
                self));
      v13 = self->headersValue;
      self->headersValue = v12;
      objc_release(v13);
      headersObject = self->headersObject;
      self->headersObject = 0;
      objc_release(headersObject);
      objc_release(v11);
      headersValue = self->headersValue;
    }
    v8 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](headersValue, "value"));
  }
  else
  {
    if ( self->headersObject )
      v7 = self->headersObject;
    else
      v7 = (NSDictionary *)__NSDictionary0__;
    v8 = objc_retain(v7);
  }
  return objc_autoreleaseReturnValue(v8);
}
