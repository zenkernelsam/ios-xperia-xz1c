// -[DLWServerManager close] @ 0x1000715a4
void __cdecl -[DLWServerManager close](DLWServerManager *self, SEL a2)
{
  os_unfair_lock_lock(&self->_lock);
  -[DLWServerManager _sourceCancelHandler](self, "_sourceCancelHandler");
  -[DLWServerManager _synchronizeFileSilent:](self, "_synchronizeFileSilent:", 0);
  os_unfair_lock_unlock(&self->_lock);
}
