// -[DLWGroup items] @ 0x10010b050
NSArray *__cdecl -[DLWGroup items](DLWGroup *self, SEL a2)
{
  void *v3; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = -[NSMutableArray copy](self->_arr, "copy");
  os_unfair_lock_unlock(&self->_lock);
  return (NSArray *)objc_autoreleaseReturnValue(v3);
}
