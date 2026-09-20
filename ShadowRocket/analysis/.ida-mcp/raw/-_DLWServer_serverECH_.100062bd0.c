// -[DLWServer serverECH] @ 0x100062bd0
id __cdecl -[DLWServer serverECH](DLWServer *self, SEL a2)
{
  DLWServerECH *serverECH; // x0
  DLWServerECH *v4; // x20

  serverECH = self->_serverECH;
  if ( serverECH )
  {
    v4 = objc_retain(serverECH);
  }
  else
  {
    os_unfair_lock_lock(&self->_lock);
    v4 = (DLWServerECH *)objc_retainAutoreleasedReturnValue(-[DLWServer parseServerECH](self, "parseServerECH"));
    os_unfair_lock_unlock(&self->_lock);
  }
  return objc_autoreleaseReturnValue(v4);
}
