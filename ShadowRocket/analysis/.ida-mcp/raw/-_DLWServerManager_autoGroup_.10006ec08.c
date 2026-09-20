// -[DLWServerManager autoGroup] @ 0x10006ec08
id __cdecl -[DLWServerManager autoGroup](DLWServerManager *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("auto")));
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v4);
}
