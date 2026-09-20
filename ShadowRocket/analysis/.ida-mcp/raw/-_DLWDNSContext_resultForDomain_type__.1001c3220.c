// -[DLWDNSContext resultForDomain:type:] @ 0x1001c3220
id __cdecl -[DLWDNSContext resultForDomain:type:](DLWDNSContext *self, SEL a2, id a3, unsigned __int16 a4)
{
  int v4; // w21
  id v6; // x22
  id v7; // x20
  void *v8; // x0
  void *v9; // x21
  void *v11; // x22
  id v12; // x0

  if ( a3 )
  {
    v4 = a4;
    v6 = objc_retain(a3);
    os_unfair_lock_lock(&self->_lock);
    v7 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKey:](self->_cacheMap, "objectForKey:", v6));
    objc_release(v6);
    if ( !v7 )
    {
LABEL_11:
      os_unfair_lock_unlock(&self->_lock);
      return objc_autoreleaseReturnValue(v7);
    }
    if ( v4 == 28 )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip6"));
LABEL_8:
      v9 = v8;
      if ( v8 )
      {
LABEL_10:
        objc_release(v9);
        goto LABEL_11;
      }
LABEL_9:
      objc_release(v7);
      v7 = 0;
      goto LABEL_10;
    }
    if ( v4 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip4"));
      goto LABEL_8;
    }
    if ( self->_preferIPv6 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip6"));
      if ( !v11 )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip4"));
        goto LABEL_19;
      }
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip4"));
      if ( !v11 )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "ip6"));
LABEL_19:
        v9 = v12;
        objc_release(v11);
        if ( v9 )
          goto LABEL_10;
        goto LABEL_9;
      }
    }
    v12 = objc_retain(v11);
    goto LABEL_19;
  }
  v7 = 0;
  return objc_autoreleaseReturnValue(v7);
}
