// -[DLWHTTPRequestMessage policy] @ 0x1001b06a0
NSString *__cdecl -[DLWHTTPRequestMessage policy](DLWHTTPRequestMessage *self, SEL a2)
{
  NSString *policy; // x0
  NSString *v4; // x0
  JSManagedValue *headersValue; // x0
  JSValue *v6; // x21
  JSValue *v7; // x20
  NSString *v8; // x19
  NSDictionary *headersObject; // x0

  policy = self->_policy;
  if ( policy )
  {
    v4 = objc_retain(policy);
LABEL_9:
    v8 = v4;
    return objc_autoreleaseReturnValue(v8);
  }
  headersValue = self->super.headersValue;
  if ( !headersValue )
  {
LABEL_7:
    headersObject = self->super.headersObject;
    if ( !headersObject )
    {
      v8 = 0;
      return objc_autoreleaseReturnValue(v8);
    }
    v4 = (NSString *)objc_retainAutoreleasedReturnValue(
                       -[NSDictionary objectForKeyedSubscript:](
                         headersObject,
                         "objectForKeyedSubscript:",
                         CFSTR("X-Surge-Policy")));
    goto LABEL_9;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[JSManagedValue value](headersValue, "value"));
  v7 = objc_retainAutoreleasedReturnValue(-[JSValue valueForProperty:](v6, "valueForProperty:", CFSTR("X-Surge-Policy")));
  objc_release(v6);
  if ( !-[JSValue isString](v7, "isString") )
  {
    objc_release(v7);
    goto LABEL_7;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[JSValue toString](v7, "toString"));
  objc_release(v7);
  return objc_autoreleaseReturnValue(v8);
}
