// -[DLWScriptHTTPMessage body] @ 0x1001aebd0
JSValue *__cdecl -[DLWScriptHTTPMessage body](DLWScriptHTTPMessage *self, SEL a2)
{
  unsigned __int8 v3; // w20
  DLWScriptEngine *v4; // x0
  DLWScriptEngine *v5; // x21
  DLWScriptEngine *v6; // x20
  unsigned int v7; // w22
  NSData *v8; // x20
  NSData *v9; // x21
  NSUInteger v10; // x22
  DLWScriptEngine *v11; // x19
  NSData *v12; // x0
  DLWScriptEngine *v13; // x0
  JSManagedValue *bodyObject; // x0
  id v15; // x20
  NSData *v16; // x0
  NSData *v17; // x20
  NSData *v18; // x21
  NSUInteger v19; // x22
  DLWScriptEngine *v20; // x21
  NSData *v21; // x22
  NSData *v22; // x0
  id v24; // x20
  NSData *v25; // x22
  JSManagedValue *v26; // x0
  JSManagedValue *v27; // x8

  v3 = -[DLWScriptHTTPMessage requiresBody](self, "requiresBody");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
  v5 = v4;
  if ( (v3 & 1) == 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine undefinedValue](v4, "undefinedValue"));
    v13 = v5;
LABEL_19:
    objc_release(v13);
    return (JSValue *)objc_autoreleaseReturnValue(v8);
  }
  if ( v4
    && (v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine")),
        v7 = -[DLWScriptEngine isWebView](v6, "isWebView"),
        objc_release(v6),
        objc_release(v5),
        !v7) )
  {
    bodyObject = self->bodyObject;
    if ( bodyObject )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](bodyObject, "value"));
    }
    else
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
      if ( !v16
        || (v17 = v16,
            v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data")),
            v19 = -[NSData length](v18, "length"),
            objc_release(v18),
            objc_release(v17),
            !v19) )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine undefinedValue](v11, "undefinedValue"));
LABEL_18:
        v8 = v12;
        v13 = v11;
        goto LABEL_19;
      }
      if ( -[DLWScriptHTTPMessage binaryBodyMode](self, "binaryBodyMode") )
      {
        v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
        v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine uint8ArrayWithData:](v20, "uint8ArrayWithData:", v21));
      }
      else
      {
        v24 = objc_alloc((Class)&OBJC_CLASS___NSString);
        v25 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
        v20 = (DLWScriptEngine *)objc_msgSend(v24, "initWithData:encoding:", v25, 4);
        objc_release(v25);
        if ( v20 && -[DLWScriptEngine length](v20, "length") )
        {
          v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
          v22 = objc_retainAutoreleasedReturnValue(-[NSData valueWithObject:](v21, "valueWithObject:", v20));
        }
        else
        {
          v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
          v22 = objc_retainAutoreleasedReturnValue(-[NSData undefinedValue](v21, "undefinedValue"));
        }
      }
      v8 = v22;
      objc_release(v21);
      objc_release(v20);
      v26 = objc_retainAutoreleasedReturnValue(
              +[JSManagedValue managedValueWithValue:andOwner:](
                &OBJC_CLASS___JSManagedValue,
                "managedValueWithValue:andOwner:",
                v8,
                self));
      v27 = self->bodyObject;
      self->bodyObject = v26;
      objc_release(v27);
      -[DLWScriptHTTPMessage setData:](self, "setData:", 0);
    }
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
      v10 = -[NSData length](v9, "length");
      objc_release(v9);
      objc_release(v8);
      if ( v10 )
      {
        if ( -[DLWScriptHTTPMessage binaryBodyMode](self, "binaryBodyMode") )
        {
          v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine base64EncodedStringWithOptions:](v11, "base64EncodedStringWithOptions:", 0));
        }
        else
        {
          v15 = objc_alloc((Class)&OBJC_CLASS___NSString);
          v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
          v12 = (NSData *)objc_msgSend(v15, "initWithData:encoding:", v11, 4);
        }
        goto LABEL_18;
      }
      v8 = 0;
    }
  }
  return (JSValue *)objc_autoreleaseReturnValue(v8);
}
