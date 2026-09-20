// -[DLWGroupManager URL] @ 0x10010be04
id __cdecl -[DLWGroupManager URL](DLWGroupManager *self, SEL a2)
{
  NSString *v2; // x19
  NSURL *v3; // x20
  NSString *v4; // x21
  NSURL *v5; // x21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWGroupManager url](self, "url"));
  v3 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v2));
  v4 = objc_retainAutoreleasedReturnValue(-[NSURL host](v3, "host"));
  objc_release(v4);
  if ( !v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", CFSTR("http://www.gstatic.com/generate_204")));
    objc_release(v3);
    v3 = v5;
  }
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
