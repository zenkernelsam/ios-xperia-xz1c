// -[DLWServerManager listen] @ 0x1000719d4
void __cdecl -[DLWServerManager listen](DLWServerManager *self, SEL a2)
{
  OS_dispatch_source *v3; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager source](self, "source"));
  objc_release(v3);
  if ( !v3 )
    -[DLWServerManager _notifyResourcePath](self, "_notifyResourcePath");
  os_unfair_lock_unlock(&self->_lock);
}
