// -[GCDSSLSessionCache sessionForKey:] @ 0x100233290 size=0xa0
ssl_session_st *__cdecl -[GCDSSLSessionCache sessionForKey:](GCDSSLSessionCache *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x0
  void *v6; // x21
  ssl_session_st *v7; // x22

  v4 = objc_retain(a3);
  if ( v4 )
  {
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKey:](self->lru, "objectForKey:", v4));
    v6 = v5;
    if ( v5 )
    {
      v7 = (ssl_session_st *)objc_msgSend(v5, "session");
      if ( !v7 )
        -[GCDLinkedMap removeObjectForKey:](self->lru, "removeObjectForKey:", v4);
    }
    else
    {
      v7 = 0;
    }
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  return v7;
}