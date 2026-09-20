// -[DLWServerManager reload] @ 0x10006d834
void __cdecl -[DLWServerManager reload](DLWServerManager *self, SEL a2)
{
  os_unfair_lock_lock(&self->_lock);
  -[DLWServerManager _readAllServers](self, "_readAllServers");
  os_unfair_lock_unlock(&self->_lock);
}
