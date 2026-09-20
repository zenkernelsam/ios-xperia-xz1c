// -[GCDSSLSessionCache resolvedTLSProfileOpts:] @ 0x100232380 size=0xa8
const tls_impersonate_opts *__cdecl -[GCDSSLSessionCache resolvedTLSProfileOpts:](
        GCDSSLSessionCache *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  void *v5; // x21
  const tls_impersonate_opts *defaultTLSProfileOpts; // x20

  v4 = objc_retain(a3);
  if ( (unsigned int)objc_msgSend(v4, "isKindOfClass:", +[NSString class](&OBJC_CLASS___NSString, "class"))
    && objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
    defaultTLSProfileOpts = (const tls_impersonate_opts *)sub_100232428((char *)objc_msgSend(
                                                                                  objc_retainAutorelease(v5),
                                                                                  "UTF8String"));
    objc_release(v5);
  }
  else if ( self->defaultTLSProfileOpts )
  {
    defaultTLSProfileOpts = self->defaultTLSProfileOpts;
  }
  else
  {
    defaultTLSProfileOpts = (const tls_impersonate_opts *)&tls_impersonations;
  }
  objc_release(v4);
  return defaultTLSProfileOpts;
}