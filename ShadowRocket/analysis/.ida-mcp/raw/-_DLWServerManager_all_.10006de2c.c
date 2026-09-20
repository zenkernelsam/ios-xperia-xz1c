// -[DLWServerManager all] @ 0x10006de2c
id __cdecl -[DLWServerManager all](DLWServerManager *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x21

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v4 = -[NSMutableArray copy](v3, "copy");
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v4);
}
