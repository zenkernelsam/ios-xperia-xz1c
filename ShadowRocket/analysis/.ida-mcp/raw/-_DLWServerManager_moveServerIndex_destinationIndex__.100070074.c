// -[DLWServerManager moveServerIndex:destinationIndex:] @ 0x100070074
void __cdecl -[DLWServerManager moveServerIndex:destinationIndex:](
        DLWServerManager *self,
        SEL a2,
        signed __int64 a3,
        signed __int64 a4)
{
  NSMutableArray *v7; // x22
  void *v8; // x23
  NSMutableArray *v9; // x22
  void *v10; // x23
  NSMutableArray *v11; // x22
  NSMutableArray *v12; // x21

  os_unfair_lock_lock(&self->_lock);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v8 = -[NSMutableArray count](v7, "count");
  objc_release(v7);
  if ( (unsigned __int64)v8 > a4 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v9, "objectAtIndexedSubscript:", a3));
    objc_release(v9);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    -[NSMutableArray removeObjectAtIndex:](v11, "removeObjectAtIndex:", a3);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
    -[NSMutableArray insertObject:atIndex:](v12, "insertObject:atIndex:", v10, a4);
    objc_release(v12);
    objc_release(v10);
  }
  os_unfair_lock_unlock(&self->_lock);
}
