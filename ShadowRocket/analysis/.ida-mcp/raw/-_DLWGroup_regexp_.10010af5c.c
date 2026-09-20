// -[DLWGroup regexp] @ 0x10010af5c
id __cdecl -[DLWGroup regexp](DLWGroup *self, SEL a2)
{
  NSString *v3; // x20
  NSUInteger v4; // x21
  NSString *v5; // x21
  NSRegularExpression *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroup regex](self, "regex"));
  v4 = -[NSString length](v3, "length");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGroup regex](self, "regex"));
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSRegularExpression regularExpressionWithPattern:options:error:](
             &OBJC_CLASS___NSRegularExpression,
             "regularExpressionWithPattern:options:error:",
             v5,
             0,
             0));
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  return objc_autoreleaseReturnValue(v6);
}
