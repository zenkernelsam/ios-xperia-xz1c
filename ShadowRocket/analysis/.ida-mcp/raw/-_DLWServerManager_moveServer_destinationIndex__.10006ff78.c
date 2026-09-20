// -[DLWServerManager moveServer:destinationIndex:] @ 0x10006ff78
void __cdecl -[DLWServerManager moveServer:destinationIndex:](DLWServerManager *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x20
  NSMutableArray *v7; // x22
  void *v8; // x23
  NSMutableArray *v9; // x23
  void *v10; // x22
  NSMutableArray *v11; // x23
  NSMutableArray *v12; // x22

  v6 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v8 = -[NSMutableArray count](v7, "count");
  objc_release(v7);
  if ( (unsigned __int64)v8 > a4 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    v10 = -[NSMutableArray indexOfObject:](v9, "indexOfObject:", v6);
    objc_release(v9);
    if ( v10 != (void *)0x7FFFFFFFFFFFFFFFLL )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
      -[NSMutableArray removeObjectAtIndex:](v11, "removeObjectAtIndex:", v10);
      objc_release(v11);
      v12 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
      -[NSMutableArray insertObject:atIndex:](v12, "insertObject:atIndex:", v6, a4);
      objc_release(v12);
    }
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v6);
}
