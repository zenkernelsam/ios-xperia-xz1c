// -[DLWConfigReader name] @ 0x100107a24
id __cdecl -[DLWConfigReader name](DLWConfigReader *self, SEL a2)
{
  NSString *v2; // x19
  NSString *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader path](self, "path"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSString lastPathComponent](v2, "lastPathComponent"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
