// -[DLWScriptFile content] @ 0x1000227fc
id __cdecl -[DLWScriptFile content](DLWScriptFile *self, SEL a2)
{
  NSString *v2; // x20
  NSString *v3; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWScriptFile path](self, "path"));
  v3 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithContentsOfFile:encoding:error:](
           &OBJC_CLASS___NSString,
           "stringWithContentsOfFile:encoding:error:",
           v2,
           4,
           0));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
