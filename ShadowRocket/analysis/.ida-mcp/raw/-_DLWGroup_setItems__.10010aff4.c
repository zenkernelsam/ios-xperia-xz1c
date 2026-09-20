// -[DLWGroup setItems:] @ 0x10010aff4
void __cdecl -[DLWGroup setItems:](DLWGroup *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableArray *v5; // x21
  NSMutableArray *arr; // x0

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = (NSMutableArray *)objc_msgSend(v4, "mutableCopy");
  objc_release(v4);
  arr = self->_arr;
  self->_arr = v5;
  objc_release(arr);
  os_unfair_lock_unlock(&self->_lock);
}
