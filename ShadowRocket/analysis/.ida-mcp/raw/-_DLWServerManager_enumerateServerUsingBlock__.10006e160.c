// -[DLWServerManager enumerateServerUsingBlock:] @ 0x10006e160
void __cdecl -[DLWServerManager enumerateServerUsingBlock:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableArray *v5; // x21

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  -[NSMutableArray enumerateObjectsUsingBlock:](v5, "enumerateObjectsUsingBlock:", v4);
  objc_release(v4);
  objc_release(v5);
  os_unfair_lock_unlock(&self->_lock);
}
