// -[DLWHostRecord ptr] @ 0x100018e2c
id __cdecl -[DLWHostRecord ptr](DLWHostRecord *self, SEL a2)
{
  NSString *ptr; // x0
  NSString *v4; // x20
  NSArray *items; // x0
  NSArray *v6; // x19
  NSString *v7; // x0

  ptr = self->_ptr;
  if ( ptr )
    goto LABEL_2;
  items = self->_items;
  if ( items )
  {
    v6 = objc_retain(items);
  }
  else
  {
    v6 = objc_retain(self->_items6);
    if ( !v6 )
    {
      ptr = self->_value;
LABEL_2:
      v4 = objc_retain(ptr);
      return objc_autoreleaseReturnValue(v4);
    }
  }
  if ( (void *)-[NSArray count](v6, "count") == (void *)1 )
    v7 = (NSString *)objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v6, "firstObject"));
  else
    v7 = (NSString *)objc_retainAutoreleasedReturnValue(
                       -[NSArray objectAtIndexedSubscript:](
                         v6,
                         "objectAtIndexedSubscript:",
                         arc4random_uniform((uint32_t)-[NSArray count](v6, "count"))));
  v4 = v7;
  objc_release(v6);
  return objc_autoreleaseReturnValue(v4);
}
