// -[GCDSSLSessionCache setSession:forKey:] @ 0x100233330 size=0x80
void __cdecl -[GCDSSLSessionCache setSession:forKey:](GCDSSLSessionCache *self, SEL a2, ssl_session_st *a3, id a4)
{
  id v6; // x21
  GCDSSLSession *v7; // x20

  if ( a4 )
  {
    v6 = objc_retain(a4);
    os_unfair_lock_lock(&self->_lock);
    v7 = -[GCDSSLSession initWithSession:](objc_alloc(&OBJC_CLASS___GCDSSLSession), "initWithSession:", a3);
    -[GCDLinkedMap setObject:forKey:](self->lru, "setObject:forKey:", v7, v6);
    objc_release(v6);
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v7);
  }
}