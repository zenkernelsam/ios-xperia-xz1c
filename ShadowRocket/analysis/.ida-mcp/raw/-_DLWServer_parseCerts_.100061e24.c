// -[DLWServer parseCerts] @ 0x100061e24
id __cdecl -[DLWServer parseCerts](DLWServer *self, SEL a2)
{
  DLWCert *certParser; // x0
  NSString *v4; // x21
  DLWCert *v5; // x0
  DLWCert *v6; // x8

  certParser = self->_certParser;
  if ( !certParser )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWServer cert](self, "cert"));
    v5 = (DLWCert *)objc_retainAutoreleasedReturnValue(+[DLWCert fromString:](&OBJC_CLASS___DLWCert, "fromString:", v4));
    v6 = self->_certParser;
    self->_certParser = v5;
    objc_release(v6);
    objc_release(v4);
    certParser = self->_certParser;
  }
  return -[DLWCert certs](certParser, "certs");
}
