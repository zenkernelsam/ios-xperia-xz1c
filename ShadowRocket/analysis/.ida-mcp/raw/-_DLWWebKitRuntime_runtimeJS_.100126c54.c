// -[DLWWebKitRuntime runtimeJS] @ 0x100126c54
id __cdecl -[DLWWebKitRuntime runtimeJS](DLWWebKitRuntime *self, SEL a2)
{
  NSBundle *v2; // x19
  NSString *v3; // x20
  NSString *v4; // x19

  v2 = objc_retainAutoreleasedReturnValue(+[NSBundle mainBundle](&OBJC_CLASS___NSBundle, "mainBundle"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSBundle pathForResource:ofType:](v2, "pathForResource:ofType:", CFSTR("runtime"), CFSTR("js")));
  objc_release(v2);
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithContentsOfFile:encoding:error:](
           &OBJC_CLASS___NSString,
           "stringWithContentsOfFile:encoding:error:",
           v3,
           4,
           0));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
