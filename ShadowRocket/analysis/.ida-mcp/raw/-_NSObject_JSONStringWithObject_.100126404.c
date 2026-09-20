// -[NSObject JSONStringWithObject] @ 0x100126404
id __cdecl -[NSObject JSONStringWithObject](NSObject *self, SEL a2)
{
  NSData *v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(
         +[NSJSONSerialization dataWithJSONObject:options:error:](
           &OBJC_CLASS___NSJSONSerialization,
           "dataWithJSONObject:options:error:",
           self,
           0,
           0));
  if ( v2 )
    v3 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v2, 4);
  else
    v3 = 0;
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
