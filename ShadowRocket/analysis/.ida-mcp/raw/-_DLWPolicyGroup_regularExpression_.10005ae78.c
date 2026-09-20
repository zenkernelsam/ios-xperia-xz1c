// -[DLWPolicyGroup regularExpression] @ 0x10005ae78
id __cdecl -[DLWPolicyGroup regularExpression](DLWPolicyGroup *self, SEL a2)
{
  NSString *v2; // x19
  NSRegularExpression *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup regex](self, "regex"));
  if ( -[NSString length](v2, "length") )
    v3 = objc_retainAutoreleasedReturnValue(
           +[NSRegularExpression regularExpressionWithPattern:options:error:](
             &OBJC_CLASS___NSRegularExpression,
             "regularExpressionWithPattern:options:error:",
             v2,
             0,
             0));
  else
    v3 = 0;
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
