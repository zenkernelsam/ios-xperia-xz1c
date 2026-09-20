// -[DLWCert subject] @ 0x10018fe9c
NSString *__cdecl -[DLWCert subject](DLWCert *self, SEL a2)
{
  NSString *subject; // x0
  id v4; // x20
  void *v5; // x21
  __CFString *v6; // x0

  subject = self->_subject;
  if ( !subject )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWCert certs](self, "certs"));
    v5 = objc_msgSend(v4, "count");
    objc_release(v4);
    if ( !v5 )
    {
      v6 = &stru_100735290;
      return (NSString *)objc_autoreleaseReturnValue(v6);
    }
    subject = self->_subject;
  }
  v6 = objc_retain(subject);
  return (NSString *)objc_autoreleaseReturnValue(v6);
}
