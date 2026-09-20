// -[DLWServer linkURL] @ 0x100069190
id __cdecl -[DLWServer linkURL](DLWServer *self, SEL a2)
{
  NSString *v2; // x20
  id v3; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer link](self, "link"));
  v3 = objc_retainAutoreleasedReturnValue(+[NSURL dlw_URLWithString:](&OBJC_CLASS___NSURL, "dlw_URLWithString:", v2));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
