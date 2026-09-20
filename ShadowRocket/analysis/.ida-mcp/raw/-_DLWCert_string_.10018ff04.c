// -[DLWCert string] @ 0x10018ff04
id __cdecl -[DLWCert string](DLWCert *self, SEL a2)
{
  id v2; // x20
  NSString *v3; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWCert file](self, "file"));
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
