// -[NSString escapedURLPath] @ 0x100124ff8
id __cdecl -[NSString escapedURLPath](NSString *self, SEL a2)
{
  NSCharacterSet *v3; // x20
  NSString *v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet URLPathAllowedCharacterSet](&OBJC_CLASS___NSCharacterSet, "URLPathAllowedCharacterSet"));
  v4 = objc_retainAutoreleasedReturnValue(
         -[NSString stringByAddingPercentEncodingWithAllowedCharacters:](
           self,
           "stringByAddingPercentEncodingWithAllowedCharacters:",
           v3));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
