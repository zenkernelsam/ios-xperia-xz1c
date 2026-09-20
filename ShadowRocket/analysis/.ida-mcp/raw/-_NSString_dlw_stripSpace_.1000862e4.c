// -[NSString dlw_stripSpace] @ 0x1000862e4
id __cdecl -[NSString dlw_stripSpace](NSString *self, SEL a2)
{
  NSCharacterSet *v3; // x20
  NSString *v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[NSCharacterSet whitespaceCharacterSet](&OBJC_CLASS___NSCharacterSet, "whitespaceCharacterSet"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSString stringByTrimmingCharactersInSet:](self, "stringByTrimmingCharactersInSet:", v3));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
