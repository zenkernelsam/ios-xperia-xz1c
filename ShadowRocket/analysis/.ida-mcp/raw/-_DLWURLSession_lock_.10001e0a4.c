// -[DLWURLSession lock] @ 0x10001e0a4 size=0x8
OS_dispatch_semaphore *__cdecl -[DLWURLSession lock](DLWURLSession *self, SEL a2)
{
  return self->_lock;
}