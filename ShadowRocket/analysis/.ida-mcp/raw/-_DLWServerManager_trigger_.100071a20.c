// -[DLWServerManager trigger] @ 0x100071a20
void __cdecl -[DLWServerManager trigger](DLWServerManager *self, SEL a2)
{
  id v3; // x20
  id v4; // x21

  os_unfair_lock_lock(&self->_lock);
  -[DLWServerManager _readAllServers](self, "_readAllServers");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _currentServer](self, "_currentServer"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServerManager block](self, "block"));
  -[DLWServerManager _notifyResourcePath](self, "_notifyResourcePath");
  os_unfair_lock_unlock(&self->_lock);
  -[DLWServerManager _performServerChangeWithServer:block:](self, "_performServerChangeWithServer:block:", v3, v4);
  objc_release(v4);
  objc_release(v3);
}
