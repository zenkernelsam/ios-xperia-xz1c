// -[DLWHostRecord queryValue] @ 0x100018cc4
NSString *__cdecl -[DLWHostRecord queryValue](DLWHostRecord *self, SEL a2)
{
  NSString *ptr; // x0
  NSString *v5; // x0

  ptr = self->_ptr;
  if ( ptr )
    return objc_autoreleaseReturnValue(objc_retain(ptr));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHostRecord value](self, "value"));
  return objc_autoreleaseReturnValue(v5);
}
