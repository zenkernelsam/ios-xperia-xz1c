// -[DLWDNSContext resultForDomain:expired:stale:] @ 0x1001c336c
id __cdecl -[DLWDNSContext resultForDomain:expired:stale:](DLWDNSContext *self, SEL a2, id a3, bool *a4, bool *a5)
{
  id v8; // x19
  id v9; // x0
  void *v10; // x21
  void *v11; // x25
  id v12; // x0
  void *v13; // x24
  double Current; // d8
  double v15; // d0
  double v16; // d0
  double v17; // d0
  double v18; // d9
  double v19; // d0

  v8 = objc_retain(a3);
  if ( v8 )
  {
    if ( a5 )
      *a5 = 0;
    os_unfair_lock_lock(&self->_lock);
    v9 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKey:](self->_cacheMap, "objectForKey:", v8));
    v10 = v9;
    if ( !v9 )
      goto LABEL_24;
    if ( self->_preferIPv6 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "ip6"));
      if ( !v11 )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "ip4"));
        goto LABEL_12;
      }
    }
    else
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "ip4"));
      if ( !v11 )
      {
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "ip6"));
LABEL_12:
        v13 = v12;
        objc_release(v11);
        if ( v13 )
        {
          Current = CFAbsoluteTimeGetCurrent();
          objc_msgSend(v10, "expire");
          if ( Current <= v15 )
          {
LABEL_23:
            objc_release(v13);
LABEL_24:
            os_unfair_lock_unlock(&self->_lock);
            goto LABEL_25;
          }
          if ( a4 && a5 )
          {
            objc_msgSend(v10, "staleTTL");
            if ( v16 > 0.0 )
            {
              objc_msgSend(v10, "expire");
              v18 = v17;
              objc_msgSend(v10, "staleTTL");
              if ( Current <= v18 + v19 )
              {
                *a4 = 1;
                *a5 = 1;
                goto LABEL_23;
              }
            }
LABEL_20:
            objc_msgSend(v10, "setExpire:", Current + 2.0);
            *a4 = 1;
            goto LABEL_23;
          }
          if ( a4 )
            goto LABEL_20;
          -[GCDLinkedMap removeObjectForKey:](self->_cacheMap, "removeObjectForKey:", v8);
        }
        objc_release(v10);
        v10 = 0;
        goto LABEL_23;
      }
    }
    v12 = objc_retain(v11);
    v11 = v12;
    goto LABEL_12;
  }
  v10 = 0;
LABEL_25:
  objc_release(v8);
  return objc_autoreleaseReturnValue(v10);
}
