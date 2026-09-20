// -[DLWGroup selectedServerId] @ 0x10010b4c0
id __cdecl -[DLWGroup selectedServerId](DLWGroup *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x20
  NSArray *v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroup selected](self, "selected"));
  if ( -[NSString length](v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWGroup selected](self, "selected"));
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGroup items](self, "items"));
    v4 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v5, "firstObject"));
    objc_release(v5);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
