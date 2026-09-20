// -[DLWCert initWithName:] @ 0x10018f310
DLWCert *__cdecl -[DLWCert initWithName:](DLWCert *self, SEL a2, id a3)
{
  id v4; // x19
  DLWCert *v5; // x0
  DLWCert *v6; // x20
  id v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___DLWCert;
  v5 = -[DLWCert init](&v9, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWCert setSubject:](v5, "setSubject:", &stru_100735290);
    -[DLWCert setName:](v6, "setName:", v4);
    if ( objc_msgSend(v4, "length") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWCert certs](v6, "certs"));
      objc_msgSend(v7, "count");
      objc_release(v7);
    }
  }
  objc_release(v4);
  return v6;
}
