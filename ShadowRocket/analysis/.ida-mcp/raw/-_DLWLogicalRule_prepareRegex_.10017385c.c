// -[DLWLogicalRule prepareRegex] @ 0x10017385c
void __cdecl -[DLWLogicalRule prepareRegex](DLWLogicalRule *self, SEL a2)
{
  id v3; // x20
  NSRegularExpression *v4; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule first](self, "first"));
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSRegularExpression regularExpressionWithPattern:options:error:](
           &OBJC_CLASS___NSRegularExpression,
           "regularExpressionWithPattern:options:error:",
           v3,
           0,
           0));
  -[DLWLogicalRule setRegex:](self, "setRegex:", v4);
  objc_release(v4);
  objc_release(v3);
}
