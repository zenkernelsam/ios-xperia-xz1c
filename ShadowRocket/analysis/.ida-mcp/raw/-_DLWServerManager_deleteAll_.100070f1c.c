// -[DLWServerManager deleteAll] @ 0x100070f1c
void __cdecl -[DLWServerManager deleteAll](DLWServerManager *self, SEL a2)
{
  DLWSentinel *v3; // x20
  NSMutableSet *v4; // x20
  NSMutableArray *v5; // x20
  NSMutableDictionary *v6; // x20
  DLWServerIndexManager *v7; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v3, "increase");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServerManager deletedServerIds](self, "deletedServerIds"));
  -[NSMutableSet removeAllObjects](v4, "removeAllObjects");
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  -[NSMutableArray removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
  -[NSMutableDictionary removeAllObjects](v6, "removeAllObjects");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
  -[DLWServerIndexManager removeAllObjects](v7, "removeAllObjects");
  objc_release(v7);
  os_unfair_lock_unlock(&self->_lock);
}
