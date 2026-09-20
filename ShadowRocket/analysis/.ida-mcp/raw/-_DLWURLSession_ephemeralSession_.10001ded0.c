// -[DLWURLSession ephemeralSession] @ 0x10001ded0 size=0x40
NSURLSession *__cdecl -[DLWURLSession ephemeralSession](DLWURLSession *self, SEL a2)
{
  NSURLSession *v3; // x20

  dispatch_semaphore_wait((dispatch_semaphore_t)self->_lock, 0xFFFFFFFFFFFFFFFFLL);
  v3 = objc_retain(self->_ephemeralSession);
  dispatch_semaphore_signal((dispatch_semaphore_t)self->_lock);
  return objc_autoreleaseReturnValue(v3);
}