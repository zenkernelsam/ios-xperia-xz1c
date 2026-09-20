// -[DLWGroup addItems:] @ 0x10010b0f8
void __cdecl -[DLWGroup addItems:](DLWGroup *self, SEL a2, id a3)
{
  id v4; // x20
  __int64 v5; // x1
  NSMutableArray *arr; // x0
  NSMutableArray *v7; // x0
  NSMutableArray *v8; // x8

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  arr = self->_arr;
  if ( !arr )
  {
    v7 = (NSMutableArray *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v5);
    v8 = self->_arr;
    self->_arr = v7;
    objc_release(v8);
    arr = self->_arr;
  }
  -[NSMutableArray addObjectsFromArray:](arr, "addObjectsFromArray:", v4);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v4);
}
