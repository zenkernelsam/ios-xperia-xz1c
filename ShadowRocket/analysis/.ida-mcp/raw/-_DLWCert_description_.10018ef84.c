// -[DLWCert description] @ 0x10018ef84
id __cdecl -[DLWCert description](DLWCert *self, SEL a2)
{
  NSString *v3; // x21
  NSDate *v4; // x19
  NSString *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWCert issuerName](self, "issuerName"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWCert expiryDate](self, "expiryDate"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@ # %@"), v3, v4));
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
