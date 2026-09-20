// -[DLWScriptHTTPMessage headersMap] @ 0x1001aea1c
id __cdecl -[DLWScriptHTTPMessage headersMap](DLWScriptHTTPMessage *self, SEL a2)
{
  JSManagedValue *headersValue; // x0
  JSValue *v4; // x20
  JSValue *v5; // x19
  NSDictionary *v6; // x20
  NSDictionary *v7; // x0
  NSDictionary *v8; // x19
  NSDictionary *headersObject; // x0

  headersValue = self->headersValue;
  if ( headersValue
    && (v4 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](headersValue, "value")), objc_release(v4), v4) )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](self->headersValue, "value"));
    v6 = objc_retainAutoreleasedReturnValue(-[JSValue toDictionary](v5, "toDictionary"));
    objc_release(v5);
    if ( v6 )
      v7 = v6;
    else
      v7 = (NSDictionary *)__NSDictionary0__;
    v8 = objc_retain(v7);
    objc_release(v6);
  }
  else
  {
    if ( self->headersObject )
      headersObject = self->headersObject;
    else
      headersObject = (NSDictionary *)__NSDictionary0__;
    v8 = objc_retain(headersObject);
  }
  return objc_autoreleaseReturnValue(v8);
}
