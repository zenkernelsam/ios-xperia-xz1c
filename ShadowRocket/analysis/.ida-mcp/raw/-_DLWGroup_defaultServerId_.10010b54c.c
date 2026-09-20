// -[DLWGroup defaultServerId] @ 0x10010b54c
id __cdecl -[DLWGroup defaultServerId](DLWGroup *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x21
  NSString *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroup selected](self, "selected"));
  if ( -[NSString length](v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroup selected](self, "selected"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v4, "uppercaseString"));
    objc_release(v4);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
