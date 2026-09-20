// -[DLWCert initWithPkcs12:password:] @ 0x10018edb4
DLWCert *__cdecl -[DLWCert initWithPkcs12:password:](DLWCert *self, SEL a2, id a3, id a4)
{
  NSString *v5; // x20
  DLWCert *v6; // x19

  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), a4, a3));
  v6 = -[DLWCert initWithContent:](self, "initWithContent:", v5);
  objc_release(v5);
  return v6;
}
