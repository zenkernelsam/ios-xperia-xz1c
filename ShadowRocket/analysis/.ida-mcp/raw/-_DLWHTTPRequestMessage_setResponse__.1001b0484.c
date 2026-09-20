// -[DLWHTTPRequestMessage setResponse:] @ 0x1001b0484
void __cdecl -[DLWHTTPRequestMessage setResponse:](DLWHTTPRequestMessage *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  __int64 v6; // x0
  void *v7; // x21
  void *v8; // x22
  void *v9; // x21
  JSManagedValue *v10; // x21
  JSManagedValue *v11; // x0
  JSManagedValue *bodyObject; // x8
  JSManagedValue *v13; // x0

  v4 = objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 )
    {
      -[DLWHTTPRequestMessage setWebResponse:](self, "setWebResponse:", v4);
    }
    else
    {
      v6 = objc_opt_class(&OBJC_CLASS___JSValue);
      if ( (objc_opt_isKindOfClass(v4, v6) & 1) != 0 && (unsigned int)objc_msgSend(v4, "isNull") )
      {
        -[DLWScriptHTTPMessage setHasEarlyResponse:](self, "setHasEarlyResponse:", 1);
        -[DLWScriptHTTPMessage setStatus:](self, "setStatus:", 200);
        if ( (unsigned int)objc_msgSend(v4, "hasProperty:", CFSTR("status")) )
        {
          v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "valueForProperty:", CFSTR("status")));
          if ( (unsigned int)objc_msgSend(v7, "isNumber") )
          {
            -[DLWScriptHTTPMessage setStatus:](self, "setStatus:", (unsigned __int16)objc_msgSend(v7, "toUInt32"));
          }
          else if ( (unsigned int)objc_msgSend(v7, "isString") )
          {
            v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "toString"));
            -[DLWScriptHTTPMessage setStatus:](self, "setStatus:", (unsigned __int16)objc_msgSend(v8, "intValue"));
            objc_release(v8);
          }
          objc_release(v7);
        }
        if ( (unsigned int)objc_msgSend(v4, "hasProperty:", CFSTR("headers")) )
        {
          v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "valueForProperty:", CFSTR("headers")));
          -[DLWScriptHTTPMessage setHeaders:](self, "setHeaders:", v9);
          objc_release(v9);
        }
        else
        {
          -[DLWScriptHTTPMessage setHeaders:](self, "setHeaders:", __NSDictionary0__);
        }
        -[DLWScriptHTTPMessage setData:](self, "setData:", 0);
        if ( (unsigned int)objc_msgSend(v4, "hasProperty:", CFSTR("body")) )
        {
          v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "valueForProperty:", CFSTR("body")));
          v11 = objc_retainAutoreleasedReturnValue(
                  +[JSManagedValue managedValueWithValue:andOwner:](
                    &OBJC_CLASS___JSManagedValue,
                    "managedValueWithValue:andOwner:",
                    v10,
                    self));
          bodyObject = self->super.bodyObject;
          self->super.bodyObject = v11;
          objc_release(bodyObject);
          v13 = v10;
        }
        else
        {
          v13 = self->super.bodyObject;
          self->super.bodyObject = 0;
        }
        objc_release(v13);
      }
    }
  }
  objc_release(v4);
}
