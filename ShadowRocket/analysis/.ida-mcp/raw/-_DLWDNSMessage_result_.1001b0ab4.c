// -[DLWDNSMessage result] @ 0x1001b0ab4
id __cdecl -[DLWDNSMessage result](DLWDNSMessage *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x20
  NSArray *v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSMessage address](self, "address"));
  if ( -[NSString length](v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSMessage address](self, "address"));
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSMessage addresses](self, "addresses"));
    v4 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v5, "firstObject"));
    objc_release(v5);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
