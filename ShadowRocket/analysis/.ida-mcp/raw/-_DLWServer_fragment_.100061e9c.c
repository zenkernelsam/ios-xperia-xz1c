// -[DLWServer fragment] @ 0x100061e9c
id __cdecl -[DLWServer fragment](DLWServer *self, SEL a2)
{
  NSDictionary *v3; // x20
  NSDictionary *fragment; // x0

  if ( -[NSString length](self->_reserved, "length") && (*((_BYTE *)&self->support + 4) & 0xC0) != 0x40 )
  {
    fragment = self->_fragment;
    if ( fragment )
    {
      v3 = objc_retain(fragment);
    }
    else
    {
      os_unfair_lock_lock(&self->_lock);
      v3 = (NSDictionary *)objc_retainAutoreleasedReturnValue(-[DLWServer parseFragment](self, "parseFragment"));
      os_unfair_lock_unlock(&self->_lock);
    }
  }
  else
  {
    v3 = 0;
  }
  return objc_autoreleaseReturnValue(v3);
}
