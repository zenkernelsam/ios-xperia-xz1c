// -[DLWServerManager notifyWithBlock:] @ 0x10007191c
void __cdecl -[DLWServerManager notifyWithBlock:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  OS_dispatch_source *v6; // x0
  id v7; // x21

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  if ( v4 )
  {
    v5 = objc_msgSend(v4, "copy");
    -[DLWServerManager setBlock:](self, "setBlock:", v5);
    objc_release(v5);
  }
  else
  {
    -[DLWServerManager setBlock:](self, "setBlock:", 0);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager source](self, "source"));
  if ( v6 )
  {
    objc_release(v6);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager block](self, "block"));
    objc_release(v7);
    if ( v7 )
      -[DLWServerManager _notifyResourcePath](self, "_notifyResourcePath");
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v4);
}
