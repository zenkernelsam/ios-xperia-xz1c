// -[DLWDNSHTTPSRecord description] @ 0x10014dd24
id __cdecl -[DLWDNSHTTPSRecord description](DLWDNSHTTPSRecord *self, SEL a2)
{
  objc_class *v3; // x0
  NSString *v4; // x21
  id v5; // x19
  NSString *v6; // x20

  v3 = (objc_class *)objc_opt_class(self);
  v4 = objc_retainAutoreleasedReturnValue(NSStringFromClass(v3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSHTTPSRecord logDescription](self, "logDescription"));
  v6 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("<%@: %@>"), v4, v5));
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}
