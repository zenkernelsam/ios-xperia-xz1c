// -[NSString objectWithJSONUTF8String] @ 0x100126474
id __cdecl -[NSString objectWithJSONUTF8String](NSString *self, SEL a2)
{
  NSData *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[NSString dataUsingEncoding:](self, "dataUsingEncoding:", 4));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSJSONSerialization JSONObjectWithData:options:error:](
           &OBJC_CLASS___NSJSONSerialization,
           "JSONObjectWithData:options:error:",
           v2,
           0,
           0));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
