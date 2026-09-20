// -[DLWServer certs] @ 0x100061d70
id __cdecl -[DLWServer certs](DLWServer *self, SEL a2)
{
  NSString *v3; // x20
  unsigned __int8 v4; // w21
  DLWCert *certParser; // x0
  id v6; // x0
  id v7; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer cert](self, "cert"));
  if ( !-[NSString length](v3, "length") )
  {
    objc_release(v3);
    goto LABEL_6;
  }
  v4 = -[DLWServer supportsCert](self, "supportsCert");
  objc_release(v3);
  if ( (v4 & 1) == 0 )
  {
LABEL_6:
    v6 = objc_retain(__NSArray0__);
    goto LABEL_7;
  }
  certParser = self->_certParser;
  if ( !certParser )
  {
    os_unfair_lock_lock(&self->_lock);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServer parseCerts](self, "parseCerts"));
    os_unfair_lock_unlock(&self->_lock);
    return objc_autoreleaseReturnValue(v7);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWCert certs](certParser, "certs"));
LABEL_7:
  v7 = v6;
  return objc_autoreleaseReturnValue(v7);
}
