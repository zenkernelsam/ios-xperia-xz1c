// -[DLWServerManager sort] @ 0x10007155c
void __cdecl -[DLWServerManager sort](DLWServerManager *self, SEL a2)
{
  NSMutableArray *v3; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  -[NSMutableArray serversSortByWeight](v3, "serversSortByWeight");
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
}
