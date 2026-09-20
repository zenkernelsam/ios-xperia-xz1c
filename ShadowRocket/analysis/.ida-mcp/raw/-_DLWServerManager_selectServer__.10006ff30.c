// -[DLWServerManager selectServer:] @ 0x10006ff30
void __cdecl -[DLWServerManager selectServer:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  -[DLWServerManager _selectServer:](self, "_selectServer:", v4);
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
}
