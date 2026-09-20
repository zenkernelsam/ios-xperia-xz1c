// -[DLWServerManager count] @ 0x10006ddd0
unsigned __int64 __cdecl -[DLWServerManager count](DLWServerManager *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x21

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v4 = -[NSMutableArray count](v3, "count");
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  return (unsigned __int64)v4;
}
