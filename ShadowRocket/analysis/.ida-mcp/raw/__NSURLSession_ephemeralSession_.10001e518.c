// +[NSURLSession ephemeralSession] @ 0x10001e518 size=0x4c
id __cdecl +[NSURLSession ephemeralSession](id a1, SEL a2)
{
  DLWURLSession *v2; // x19
  NSURLSession *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(+[DLWURLSession sharedInstance](&OBJC_CLASS___DLWURLSession, "sharedInstance"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWURLSession ephemeralSession](v2, "ephemeralSession"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}