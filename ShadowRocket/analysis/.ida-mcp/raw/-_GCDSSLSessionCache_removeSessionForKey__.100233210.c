// -[GCDSSLSessionCache removeSessionForKey:] @ 0x100233210 size=0x80
void __cdecl -[GCDSSLSessionCache removeSessionForKey:](GCDSSLSessionCache *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x21

  v4 = objc_retain(a3);
  if ( v4 )
  {
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKey:](self->lru, "objectForKey:", v4));
    v6 = v5;
    if ( v5 )
    {
      objc_msgSend(v5, "invalidate");
      -[GCDLinkedMap removeObjectForKey:](self->lru, "removeObjectForKey:", v4);
    }
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v6);
  }
  objc_release(v4);
}