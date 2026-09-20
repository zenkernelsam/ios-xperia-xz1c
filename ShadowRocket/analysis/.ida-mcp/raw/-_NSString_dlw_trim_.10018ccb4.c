// -[NSString dlw_trim] @ 0x10018ccb4
id __cdecl -[NSString dlw_trim](NSString *self, SEL a2)
{
  NSCharacterSet *v3; // x20
  NSString *v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(
         +[NSCharacterSet whitespaceAndNewlineCharacterSet](
           &OBJC_CLASS___NSCharacterSet,
           "whitespaceAndNewlineCharacterSet"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](self, "stringByTrimmingCharactersInSet:", v3));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
