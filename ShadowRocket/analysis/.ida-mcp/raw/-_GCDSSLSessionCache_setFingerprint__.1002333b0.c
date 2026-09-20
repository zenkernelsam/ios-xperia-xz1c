// -[GCDSSLSessionCache setFingerprint:] @ 0x1002333b0 size=0x88
void __cdecl -[GCDSSLSessionCache setFingerprint:](GCDSSLSessionCache *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21

  v4 = objc_retain(a3);
  if ( v4 )
  {
    os_unfair_lock_lock(&self->_lock);
    if ( objc_msgSend(v4, "length") )
    {
      v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
      self->defaultTLSProfileOpts = (const tls_impersonate_opts *)sub_100232428((char *)objc_msgSend(
                                                                                          objc_retainAutorelease(v5),
                                                                                          "UTF8String"));
      objc_release(v5);
    }
    else
    {
      self->defaultTLSProfileOpts = 0;
    }
    os_unfair_lock_unlock(&self->_lock);
  }
  objc_release(v4);
}