// -[DLWScriptHTTPMessage bodyData] @ 0x1001aefe4
id __cdecl -[DLWScriptHTTPMessage bodyData](DLWScriptHTTPMessage *self, SEL a2)
{
  JSManagedValue *bodyObject; // x0
  JSValue *v4; // x20
  JSValue *v5; // x20
  unsigned __int8 v6; // w21
  NSData *v7; // x19
  JSValue *v8; // x20
  unsigned int v9; // w21
  JSValue *v10; // x0
  DLWScriptEngine *v11; // x20
  JSValue *v12; // x21
  NSData *v13; // x0
  unsigned int v14; // w21
  JSValue *v15; // x0
  JSValue *v16; // x20
  NSArray *v17; // x21
  DLWScriptEngine *v18; // x0
  unsigned int v19; // w21
  DLWScriptEngine *v20; // x20
  JSValue *v21; // x21
  unsigned int v22; // w22
  JSValue *v23; // x19
  NSData *v24; // x0
  JSValue *v25; // x20
  unsigned int v26; // w21
  JSValue *v27; // x0
  JSValue *v28; // x19
  NSDate *v29; // x21

  bodyObject = self->bodyObject;
  if ( !bodyObject
    || (v4 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](bodyObject, "value")), objc_release(v4), !v4) )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptHTTPMessage data](self, "data"));
    return objc_autoreleaseReturnValue(v7);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
  v6 = -[JSValue isUndefined](v5, "isUndefined");
  objc_release(v5);
  if ( (v6 & 1) == 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
    v9 = -[JSValue isString](v8, "isString");
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
    v11 = (DLWScriptEngine *)v10;
    if ( v9 )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[JSValue toString](v10, "toString"));
      v13 = objc_retainAutoreleasedReturnValue(-[JSValue dataUsingEncoding:](v12, "dataUsingEncoding:", 4));
LABEL_8:
      v7 = v13;
      objc_release(v12);
LABEL_20:
      v18 = v11;
      goto LABEL_21;
    }
    v14 = -[JSValue isArray](v10, "isArray");
    objc_release(v11);
    v15 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
    v16 = v15;
    if ( v14 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[JSValue toArray](v15, "toArray"));
      objc_release(v16);
      v7 = objc_retainAutoreleasedReturnValue(
             +[NSJSONSerialization dataWithJSONObject:options:error:](
               &OBJC_CLASS___NSJSONSerialization,
               "dataWithJSONObject:options:error:",
               v17,
               0,
               0));
      v18 = (DLWScriptEngine *)v17;
LABEL_21:
      objc_release(v18);
      return objc_autoreleaseReturnValue(v7);
    }
    v19 = -[JSValue isObject](v15, "isObject");
    objc_release(v16);
    if ( v19 )
    {
      v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
      v21 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
      v22 = (unsigned int)-[DLWScriptEngine typedArrayTypeWithObject:](v20, "typedArrayTypeWithObject:", v21);
      objc_release(v21);
      objc_release(v20);
      if ( v22 != 10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage engine](self, "engine"));
        v12 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine dataWithTypedArray:](v11, "dataWithTypedArray:", v12));
        goto LABEL_8;
      }
      v23 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
      v11 = objc_retainAutoreleasedReturnValue(-[JSValue toDictionary](v23, "toDictionary"));
      objc_release(v23);
      v24 = objc_retainAutoreleasedReturnValue(
              +[NSJSONSerialization dataWithJSONObject:options:error:](
                &OBJC_CLASS___NSJSONSerialization,
                "dataWithJSONObject:options:error:",
                v11,
                0,
                0));
    }
    else
    {
      v25 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
      v26 = -[JSValue isDate](v25, "isDate");
      objc_release(v25);
      v27 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->bodyObject, "value"));
      v28 = v27;
      if ( v26 )
      {
        v29 = objc_retainAutoreleasedReturnValue(-[JSValue toDate](v27, "toDate"));
        v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@"), v29));
        objc_release(v29);
      }
      else
      {
        v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@"), v27));
      }
      objc_release(v28);
      v24 = objc_retainAutoreleasedReturnValue(-[DLWScriptEngine dataUsingEncoding:](v11, "dataUsingEncoding:", 4));
    }
    v7 = v24;
    goto LABEL_20;
  }
  v7 = 0;
  return objc_autoreleaseReturnValue(v7);
}
