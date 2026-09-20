// -[DLWServer alpns] @ 0x100061fe4
id __cdecl -[DLWServer alpns](DLWServer *self, SEL a2)
{
  NSArray *alpns; // x0
  NSArray *v4; // x0
  NSArray *v5; // x8
  NSArray *v6; // x0
  NSArray *v7; // x20
  _QWORD v9[2]; // [xsp+0h] [xbp-30h] BYREF
  const __CFString *v10; // [xsp+10h] [xbp-20h] BYREF

  alpns = self->_alpns;
  if ( !alpns )
  {
    if ( -[NSString isEqualToString:](self->_obfs, "isEqualToString:", CFSTR("websocket"))
      && (-[NSString isEqualToString:](self->_type, "isEqualToString:", CFSTR("VLESS"))
       || -[NSString isEqualToString:](self->_type, "isEqualToString:", CFSTR("Vmess"))
       || -[NSString isEqualToString:](self->_type, "isEqualToString:", CFSTR("Trojan"))) )
    {
      v10 = CFSTR("http/1.1");
      v4 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v10, 1));
      v5 = self->_alpns;
      self->_alpns = v4;
      objc_release(v5);
      alpns = self->_alpns;
    }
    else
    {
      if ( -[NSString length](self->_alpn, "length") )
      {
        os_unfair_lock_lock(&self->_lock);
        v7 = (NSArray *)objc_retainAutoreleasedReturnValue(-[DLWServer parseAlpns](self, "parseAlpns"));
        os_unfair_lock_unlock(&self->_lock);
        return objc_autoreleaseReturnValue(v7);
      }
      if ( -[NSString isEqualToString:](self->_type, "isEqualToString:", CFSTR("TrustTunnel"))
        || -[NSString isEqualToString:](self->_obfs, "isEqualToString:", CFSTR("xhttp")) )
      {
        v9[0] = CFSTR("h2");
        v9[1] = CFSTR("http/1.1");
        v6 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v9, 2));
        goto LABEL_8;
      }
      alpns = (NSArray *)__NSArray0__;
    }
  }
  v6 = objc_retain(alpns);
LABEL_8:
  v7 = v6;
  return objc_autoreleaseReturnValue(v7);
}
